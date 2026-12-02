/**
 * MIT License
 *
 * Copyright (c) 2019-2026 Bridgetek Pte Ltd (BRTChip)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

/*
ESD Framework
Copyright (C) 2022  Bridgetek Pte Lte
Author: Jan Boon <jan.boon@kaetemi.be>
*/

/*
TODO:
- Double buffered update buffer. Needs careful flushing, error handling, and read sync.
*/

#include "EVE_LittleFS.h"

#ifdef EVE_LITTLEFS_FLASH

#include <string.h>

//#define EVE_LITTLEFS_DIAGNOSTIC
#ifdef EVE_LITTLEFS_DIAGNOSTIC
#define eve_printf_diagnostic(fmt, ...) printf("[DIAGNOSTIC] " fmt, ##__VA_ARGS__)
#else
#define eve_printf_diagnostic(fmt, ...)
#endif

#define LFS_BLOCK_NULL ((lfs_block_t)-1)
#define EVE_FLASH_BLOCK_SIZE EVE_FLASH_UPDATE_ALIGN

/* Return codes used by EVE_LittleFs_LoadFlashAddress. */
#define FA_NOTFOUND (-(LFS_ERR_NOENT))
#define FA_NOTRESERVED (-(LFS_ERR_INVAL))

#ifdef EVE_LITTLEFS_TESTS
extern const char *lfs_testbd_path;
extern uint32_t lfs_testbd_cycles;
uint32_t power_cycles;
#define EVE_TEST_POWER_CYCLES()                           \
	do                                                    \
	{                                                     \
		if (power_cycles > 0)                             \
		{                                                 \
			power_cycles -= 1;                            \
			if (power_cycles == 0)                        \
			{                                             \
				LFS_ASSERT(EVE_LittleFS_Sync(c) == 0);    \
				if (!lfs_testbd_path)                     \
				{                                         \
					EVE_CoCmd_memSet(phost, 0, 0xFF,      \
					    EVE_FLASH_BLOCK_SIZE * 2);        \
					EVE_CoCmd_flashUpdate(phost,          \
					    EVE_FLASH_FIRMWARE_SIZE,          \
					    0, EVE_FLASH_BLOCK_SIZE * 2);     \
					LFS_ASSERT(EVE_Cmd_waitFlush(phost)); \
				}                                         \
				exit(33);                                 \
			}                                             \
		}                                                 \
	} while (false)
#else
#define EVE_TEST_POWER_CYCLES() \
	do                          \
	{                           \
	} while (false)
#endif

/** When the coprocessor gets reset, or when any of the flushing functions here
fail and there is unflushed data, all open lfs files which have the DIRTY flag
set should be flagged as ERRED. */
static void EVE_LittleFs_Erred(EVE_LittleFs *fs)
{
	eve_printf_diagnostic("Marking all dirty files as erred\n");
	lfs_t *lfs = &fs->Lfs;
	for (lfs_file_t *f = (lfs_file_t *)lfs->mlist; f; f = f->next)
	{
		if (f->type != LFS_TYPE_REG)
			continue;
		if (f->flags & LFS_F_DIRTY)
			f->flags |= LFS_F_ERRED;
	}
	fs->CmdFault = false;
	fs->Unflushed = false;
#ifdef EVE_LITTLEFS_READPENDING
	fs->EraseFlushed = true;
#endif
}

// Sync the state of the underlying block device. Negative error codes are propagated to the user.
static int EVE_LittleFS_SyncImpl(const struct lfs_config *c, bool flush)
{
	EVE_LittleFs *fs = c->context;
	EVE_HalContext *phost = fs->HalContext;
	EVE_GpuAlloc *ga = fs->GpuAlloc;

	if (fs->CmdFault)
	{
		eve_printf_debug("Coprocessor fault occured while writing to flash\n");
		EVE_LittleFs_Erred(fs);
		return LFS_ERR_IO;
	}

	if (fs->EraseBlock != LFS_BLOCK_NULL)
	{
		uint32_t addr = EVE_GpuAlloc_Get(ga, fs->EraseHandle);
		if (addr == GA_INVALID)
		{
			eve_printf_debug("Erase and update buffer was lost while syncing\n");
			return LFS_ERR_IO;
		}

		int32_t flashAddr = EVE_FLASH_FIRMWARE_SIZE + (fs->EraseBlock * EVE_FLASH_BLOCK_SIZE);
		eve_printf_diagnostic("Flush an erase buffer, flashAddr %i, addr %i, sz %i\n", flashAddr, (int)addr, (int)EVE_FLASH_BLOCK_SIZE);
		EVE_CoCmd_flashUpdate(phost, flashAddr, addr, EVE_FLASH_UPDATE_ALIGN);
		fs->Unflushed = true;

		fs->EraseBlock = LFS_BLOCK_NULL;
		EVE_GpuAlloc_Free(ga, fs->EraseHandle);
	}

	if (fs->Unflushed && flush)
	{
		eve_printf_diagnostic("Flushing the coprocessor buffer\n");
		if (!EVE_Cmd_waitFlush(phost))
		{
			EVE_LittleFs_Erred(fs);
			return LFS_ERR_IO;
		}
		fs->Unflushed = false;
	}

	return LFS_ERR_OK;
}

// Sync the state of the underlying block device. Negative error codes are propagated to the user.
static int EVE_LittleFS_Sync(const struct lfs_config *c)
{
	eve_printf_diagnostic("LittleFS called Sync\n");
	return EVE_LittleFS_SyncImpl(c, true);
}

// Read a region in a block. Negative error codes are propagated to the user.
static int EVE_LittleFS_Read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer, lfs_size_t size)
{
	EVE_LittleFs *fs = c->context;
	EVE_HalContext *phost = fs->HalContext;
	EVE_GpuAlloc *ga = fs->GpuAlloc;

#ifdef EVE_LITTLEFS_READPENDING
	// Read directly from a pending block
	if (fs->EraseBlock == block)
	{
		uint32_t addr = EVE_GpuAlloc_Get(ga, fs->EraseHandle);
		if (addr == GA_INVALID)
		{
			eve_printf_debug("Erase and update buffer was lost while reading\n");
			return LFS_ERR_IO;
		}

		if (!fs->EraseFlushed && fs->Unflushed)
		{
			// Wait for any pending writes, since we write through the coprocessor
			if (!EVE_Cmd_waitFlush(phost))
			{
				EVE_LittleFs_Erred(fs);
				return LFS_ERR_IO;
			}
			fs->EraseFlushed = true;
			fs->Unflushed = false;
		}

		EVE_Hal_rdMem(phost, buffer, addr + off, size);
		if (phost->Status == EVE_STATUS_ERROR)
			return LFS_ERR_IO;
		return LFS_ERR_OK;
	}
#else
	// Sync any pending erase and writes
	if (fs->EraseBlock == block)
	{
		int err = EVE_LittleFS_SyncImpl(c, false);
		if (err)
			return err;
	}
#endif

#ifdef EVE_LITTLEFS_READCACHE
	uint32_t lastProg = fs->LastProg;
	bool matchesLastProg = false;
	if (lastProg != FA_INVALID)
	{
		fs->LastProg = FA_INVALID;
		matchesLastProg = (lastProg == (EVE_FLASH_FIRMWARE_SIZE + (block * EVE_FLASH_BLOCK_SIZE) + off));
	}
	if (((off || size > 64) && !matchesLastProg && (off + size < EVE_FLASH_BLOCK_SIZE)) || block == fs->ReadBlock)
	{
		// Find existing cached block, or allocate space
		uint32_t addr = EVE_GpuAlloc_Get(ga, fs->ReadHandle);
		if (addr == GA_INVALID)
		{
			eve_printf_diagnostic("Allocating a reading block, %i\n", (int)block);
			fs->ReadBlock = LFS_BLOCK_NULL;
			fs->ReadHandle = EVE_GpuAlloc_Alloc(ga, EVE_FLASH_BLOCK_SIZE, GA_GC_FLAG);
			addr = EVE_GpuAlloc_Get(ga, fs->ReadHandle);
		}

		// We have a whole block
		if (addr != GA_INVALID)
		{
			if (fs->ReadBlock != block)
			{
				// Read a whole block
				int32_t flashAddr = EVE_FLASH_FIRMWARE_SIZE + (block * EVE_FLASH_BLOCK_SIZE);
				eve_printf_diagnostic("Read a whole block, %i, flashAddr %i, addr %i, sz %i\n", (int)block, (int)flashAddr, (int)addr, (int)EVE_FLASH_BLOCK_SIZE);
				if (!EVE_CoCmd_flashRead_flush(phost, addr, flashAddr, EVE_FLASH_BLOCK_SIZE))
				{
					eve_printf_debug("Reading failed, block %i\n", (int)block);
					fs->CmdFault = true;
					fs->ReadBlock = LFS_BLOCK_NULL;
					EVE_GpuAlloc_Free(ga, fs->ReadHandle);
					return LFS_ERR_IO;
				}
				fs->Unflushed = false;
				fs->ReadBlock = block;
			}

			// Read from RAM_G to memory
			eve_printf_diagnostic("Read from RAM_G cache, addr %i, size %i (flashAddr %i)\n", (int)(addr + off),
			    (int)size, (int)(EVE_FLASH_FIRMWARE_SIZE + (block * EVE_FLASH_BLOCK_SIZE) + off));
			EVE_Hal_rdMem(phost, buffer, addr + off, size);
			if (phost->Status == EVE_STATUS_ERROR)
				return LFS_ERR_IO;
			return LFS_ERR_OK;
		}
	}
#endif

	// Allocate buffer in RAM_G
	EVE_GpuHandle handle = EVE_GpuAlloc_Alloc(ga, size, GA_FIXED_FLAG);
	uint32_t addr = EVE_GpuAlloc_Get(ga, handle);
	if (addr == GA_INVALID)
		return LFS_ERR_NOMEM;

	// Read to RAM_G
	int res = LFS_ERR_IO;
	int32_t flashAddr = EVE_FLASH_FIRMWARE_SIZE + (block * EVE_FLASH_BLOCK_SIZE) + off;
	eve_printf_diagnostic("Read directly from flash through temporary RAM_G allocation, flashAddr %i, addr %i, sz %i\n", (int)flashAddr, (int)addr, (int)size);
	if (EVE_CoCmd_flashRead_flush(phost, addr, flashAddr, size))
	{
		// Read from RAM_G to memory
		fs->Unflushed = false;
		EVE_Hal_rdMem(phost, buffer, addr, size);
		if (phost->Status != EVE_STATUS_ERROR)
			res = LFS_ERR_OK;
	}
	else
	{
		eve_printf_debug("Reading failed, block %i off %i\n", (int)block, (int)off);
		fs->CmdFault = true;
	}

	// Release RAM_G buffer
	EVE_GpuAlloc_Free(ga, handle);
	return res;
}

// Program a region in a block. The block must have previously been erased. Negative error codes are propagated to the user.
// May return LFS_ERR_CORRUPT if the block should be considered bad.
static int EVE_LittleFS_Prog(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, const void *buffer, lfs_size_t size)
{
	EVE_LittleFs *fs = c->context;
	EVE_HalContext *phost = fs->HalContext;
	EVE_GpuAlloc *ga = fs->GpuAlloc;

	if (fs->CmdFault)
	{
		eve_printf_debug("Coprocessor fault occured while writing to flash\n");
		EVE_LittleFs_Erred(fs);
		return LFS_ERR_IO;
	}

#ifdef EVE_LITTLEFS_READCACHE
	// Drop cached block being read
	if (fs->ReadBlock == block)
	{
		eve_printf_diagnostic("Drop read cache, block %i\n", (int)block);
		fs->ReadBlock = LFS_BLOCK_NULL;
		EVE_GpuAlloc_Free(ga, fs->ReadHandle);
	}
#endif

#ifdef EVE_LITTLEFS_READCACHE
	int32_t flashAddr = EVE_FLASH_FIRMWARE_SIZE + (block * EVE_FLASH_BLOCK_SIZE) + off;
	fs->LastProg = flashAddr;
#endif

	// Write to erase and update buffer
	if (block == fs->EraseBlock)
	{
		uint32_t addr = EVE_GpuAlloc_Get(ga, fs->EraseHandle);
		if (addr == GA_INVALID)
		{
			eve_printf_debug("Erase and update buffer was lost while programming\n");
			return LFS_ERR_IO;
		}
		eve_printf_diagnostic("Prog to erase buffer, addr %i, size %i\n", (int)(addr + off), (int)size);
#ifdef EVE_LITTLEFS_READPENDING
		fs->EraseFlushed = false;
#endif
		fs->Unflushed = true;
		EVE_CoCmd_memWrite(phost, addr + off, size);
		if (!EVE_Cmd_wrMem(phost, buffer, size))
			return LFS_ERR_IO;
		EVE_TEST_POWER_CYCLES();
		return LFS_ERR_OK;
	}

	// Write to flash
#ifndef EVE_LITTLEFS_READCACHE
	int32_t flashAddr = EVE_FLASH_FIRMWARE_SIZE + (block * EVE_FLASH_BLOCK_SIZE) + off;
#endif
	eve_printf_diagnostic("Prog directly to flash, block %i, flashAddr %i, sz %i\n", (int)block, (int)flashAddr, (int)size);
	fs->Unflushed = true;
	if (!EVE_CoCmd_flashWrite(phost, flashAddr, size))
		return LFS_ERR_IO; /* Flash not in full mode; don't stream the payload into a command-less FIFO */
	if (!EVE_Cmd_wrMem(phost, buffer, size))
		return LFS_ERR_IO;

	EVE_TEST_POWER_CYCLES();
	return LFS_ERR_OK;
}

// Erase a block. A block must be erased before being programmed.
// The state of an erased block is undefined. Negative error codes are propagated to the user.
// May return LFS_ERR_CORRUPT if the block should be considered bad.
static int EVE_LittleFS_Erase(const struct lfs_config *c, lfs_block_t block)
{
	EVE_LittleFs *fs = c->context;
	EVE_HalContext *phost = fs->HalContext;
	EVE_GpuAlloc *ga = fs->GpuAlloc;

	if (fs->CmdFault)
	{
		eve_printf_debug("Coprocessor fault occured while writing to flash\n");
		EVE_LittleFs_Erred(fs);
		return LFS_ERR_IO;
	}

#ifdef EVE_LITTLEFS_READCACHE
	// Drop cached block being read
	if (fs->ReadBlock == block)
	{
		eve_printf_diagnostic("Drop read cache, block %i\n", (int)block);
		fs->ReadBlock = LFS_BLOCK_NULL;
		EVE_GpuAlloc_Free(ga, fs->ReadHandle);
	}
#endif

	// Erase in RAM_G if it's the same block again
	if (fs->EraseBlock == block)
	{
		uint32_t addr = EVE_GpuAlloc_Get(ga, fs->EraseHandle);
		if (addr == GA_INVALID)
			return LFS_ERR_IO;
		eve_printf_diagnostic("Erase existing buffer, block %i, addr %i\n", (int)block, (int)addr);
#ifdef EVE_LITTLEFS_READPENDING
		fs->EraseFlushed = false;
#endif
		fs->Unflushed = true;
		EVE_CoCmd_memSet(phost, addr, 0xFF, EVE_FLASH_UPDATE_ALIGN);
		EVE_TEST_POWER_CYCLES();
		return LFS_ERR_OK;
	}

	// Flush any pending erase and writes
	if (fs->EraseBlock != LFS_BLOCK_NULL)
	{
		int err = EVE_LittleFS_SyncImpl(c, false);
		if (err)
			return err;
	}

	// Allocate an erase buffer in RAM_G
	fs->EraseHandle = EVE_GpuAlloc_Alloc(ga, EVE_FLASH_UPDATE_ALIGN, GA_FIXED_FLAG);
	uint32_t addr = EVE_GpuAlloc_Get(ga, fs->EraseHandle);
	if (addr == GA_INVALID)
	{
		eve_printf_diagnostic("No memory for creating erase buffer, block %i, addr %i\n", (int)block, (int)addr);
		return LFS_ERR_NOMEM;
	}
	eve_printf_diagnostic("Create an erase buffer, block %i, addr %i\n", (int)block, (int)addr);
#ifdef EVE_LITTLEFS_READPENDING
	fs->EraseFlushed = false;
#endif
	fs->Unflushed = true;
	EVE_CoCmd_memSet(phost, addr, 0xFF, EVE_FLASH_UPDATE_ALIGN);
	fs->EraseBlock = block;

	EVE_TEST_POWER_CYCLES();
	return LFS_ERR_OK;
}

static bool EVE_LittleFS_Configure(EVE_LittleFs *fs)
{
	EVE_HalContext *phost = fs->HalContext;
	struct lfs_config *config = &fs->Config;
	config->context = fs;

	int32_t flashSize = EVE_Hal_rd32(phost, REG_FLASH_SIZE);
	if (!flashSize)
		return false;

	// block device operations
	config->read = EVE_LittleFS_Read;
	config->prog = EVE_LittleFS_Prog;
	config->erase = EVE_LittleFS_Erase;
	config->sync = EVE_LittleFS_Sync;

	// block device configuration
	config->read_size = EVE_FLASH_READ_ALIGN; // read alignment, smallest possible read
	config->prog_size = EVE_FLASH_WRITE_ALIGN; // write alignment, smallest possible write
	config->block_size = EVE_FLASH_BLOCK_SIZE;
	config->block_count = flashSize * (1024 * 1024 / EVE_FLASH_BLOCK_SIZE) - 1;
	config->cache_size = EVE_FLASH_WRITE_ALIGN; // write burst cache for small writes
	config->lookahead_size = sizeof(fs->LookaheadBuffer); // size of in-RAM free blocks lookahead bitmap (cache)
	config->block_cycles = 100;

	// buffers
	config->read_buffer = fs->ReadBuffer;
	config->prog_buffer = fs->ProgBuffer;
	config->lookahead_buffer = fs->LookaheadBuffer;

#ifdef ESD_LITTLEFS_FLASH /* BRTSG fork extension; absent in stock littlefs */
	config->flags = LFS_M_GROW;
#endif

	// reset
	fs->Unflushed = false;
	fs->CmdFault = false;

#ifdef EVE_LITTLEFS_TESTS
	// tests
	power_cycles = lfs_testbd_cycles;
#endif

	return true;
}

bool EVE_LittleFS_Mount(EVE_LittleFs *fs, EVE_HalContext *phost, EVE_GpuAlloc *ga)
{
	int err;

	if (fs->Mounted)
		return true; // Already mounted

	fs->HalContext = phost;
	fs->GpuAlloc = ga;

	// Configure
	fs->EraseBlock = LFS_BLOCK_NULL;
#ifdef EVE_LITTLEFS_READCACHE
	fs->ReadBlock = LFS_BLOCK_NULL;
#endif
	if (!EVE_LittleFS_Configure(fs))
		return false;

	// Mount
#ifdef EVE_LITTLEFS_TESTS
	(void)err;
	return false;
#else
	err = lfs_mount(&fs->Lfs, &fs->Config);
	fs->Mounted = !err;
	return !err;
#endif
}

void EVE_LittleFS_Unmount(EVE_LittleFs *fs)
{
	if (!fs->Mounted)
		return; // Not mounted

	EVE_LittleFS_SyncImpl(&fs->Config, true);
	lfs_unmount(&fs->Lfs);
	fs->Mounted = false;
}

bool EVE_LittleFs_ReadMetadataFile(EVE_LittleFs *fs, uint8_t *metadata, const char *resourceFile)
{
	int err;

	if (!metadata)
		return false;

	if (!fs->Mounted)
		return false; /* Caller must Mount first */

	// Generate metafile name
	size_t nameLen = strlen(resourceFile);
	if (nameLen + EVE_METADATA_FILE_EXT_LEN + 1 > 128)
		return false;
	char metaFile[128];
	strcpy_s(metaFile, sizeof(metaFile), resourceFile);
	strcpy_s(&metaFile[nameLen], sizeof(metaFile) - nameLen, EVE_METADATA_FILE_EXT);

	// Read file
	lfs_file_t lfsFile;
	uint8_t buf[EVE_FLASH_WRITE_ALIGN];
	struct lfs_file_config fileConfig = { 0 };
	fileConfig.buffer = buf;
	if ((err = lfs_file_opencfg(&fs->Lfs, &lfsFile, metaFile, LFS_O_RDONLY, &fileConfig)))
	{
		eve_printf_diagnostic("Metadata can't be opened %s (%i, %i) with error %i\n", metaFile, (int)strlen(resourceFile), (int)strlen(metaFile), err);
		return false; // File doesn't exist
	}
	lfs_block_t head;
	bool res = false;
	if ((err = lfs_file_reserved(&fs->Lfs, &lfsFile, &head)))
	{
		(void)err;

		// Regular file
		res = lfs_file_read(&fs->Lfs, &lfsFile, metadata, min(EVE_METADATA_MAX, lfs_file_size(&fs->Lfs, &lfsFile))) >= 0;
	}
	else
	{
		// Reserved
		res = EVE_LittleFS_Read(&fs->Config, head, 0, metadata, min(EVE_METADATA_MAX, lfs_file_size(&fs->Lfs, &lfsFile))) >= 0;
	}
	lfs_file_close(&fs->Lfs, &lfsFile);
	return res;
}

int32_t EVE_LittleFs_LoadFlashAddress(EVE_LittleFs *fs, int32_t *addr, const char *file, uint8_t *metadata)
{
	int err;
	lfs_file_t lfsFile;
	uint8_t buf[EVE_FLASH_WRITE_ALIGN];
	struct lfs_file_config fileConfig = { 0 };
	if (!file)
		return FA_INVALID; // No file name specified
	if (*addr >= EVE_FLASH_FIRMWARE_SIZE)
		return *addr; // Flash address already cached
	if (*addr != FA_INVALID)
		return FA_INVALID; // Flash file not found or not reserved
	if (!fs->Mounted)
		return FA_INVALID; // LittleFS cannot be mounted (caller must Mount first)
	fileConfig.buffer = buf;
	if ((err = lfs_file_opencfg(&fs->Lfs, &lfsFile, file, LFS_O_RDONLY, &fileConfig)))
	{
		if (err == LFS_ERR_NOENT)
		{
			*addr = FA_NOTFOUND;
			eve_printf_debug("Flash file doesn't exist '%s'\n", file);
		}
		else
			*addr = FA_INVALID;
		return FA_INVALID; // File doesn't exist
	}
	lfs_block_t head;
	if ((err = lfs_file_reserved(&fs->Lfs, &lfsFile, &head)))
	{
		if (err == LFS_ERR_INVAL)
		{
			eve_printf_debug("Flash file is not reserved, load as a normal file '%s'\n", file);
			*addr = FA_NOTRESERVED; // This is a regular file, cannot access directly
		}
		else
			*addr = FA_INVALID;
	}
	else
	{
		*addr = EVE_FLASH_FIRMWARE_SIZE + (head * fs->Lfs.cfg->block_size);
	}
	lfs_file_close(&fs->Lfs, &lfsFile);
	if (metadata)
		EVE_LittleFs_ReadMetadataFile(fs, metadata, file);
	return (*addr >= EVE_FLASH_FIRMWARE_SIZE) ? *addr : FA_INVALID; // Return address in flash
}

#endif /* EVE_LITTLEFS_FLASH */

/* end of file */
