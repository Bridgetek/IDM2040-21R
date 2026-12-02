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

#ifndef EVE_LITTLEFS__H
#define EVE_LITTLEFS__H

#include "EVE_Base.h"

/* Honor the legacy ESD build flag. */
#ifdef ESD_LITTLEFS_FLASH
#ifndef EVE_LITTLEFS_FLASH
#define EVE_LITTLEFS_FLASH
#endif
#endif

#include "EVE_GpuAlloc.h"

#ifdef EVE_LITTLEFS_FLASH
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4146) /* lfs.h: unary minus on unsigned */
#endif
#include <lfs.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#endif

/* No flash, no filesystem. */
#ifdef EVE_LITTLEFS_FLASH
#undef EVE_LITTLEFS_FLASH
#endif
#ifdef ESD_LITTLEFS_FLASH
#undef ESD_LITTLEFS_FLASH
#endif

#ifdef EVE_LITTLEFS_FLASH
#define EVE_LITTLEFS_READCACHE
#define EVE_LITTLEFS_READPENDING
#endif

#ifndef EVE_METADATA_MAX
#define EVE_METADATA_MAX 64
#endif

/* Filename extension for metadata sidecar files (".esdm"). */
#ifndef EVE_METADATA_FILE_EXT
#define EVE_METADATA_FILE_EXT ".esdm"
#endif
#ifndef EVE_METADATA_FILE_EXT_LEN
#define EVE_METADATA_FILE_EXT_LEN 5 /* strlen(".esdm"), not counting NUL */
#endif

#ifndef FA_INVALID
#define FA_INVALID 0
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef EVE_LITTLEFS_FLASH

/**
 * LittleFS state. HalContext / GpuAlloc are captured
 * by Mount() and used by the lfs read/prog/erase/sync callbacks.
 */
typedef struct EVE_LittleFs
{
	bool Mounted;
	bool CmdFault;
	bool Unflushed;
#ifdef EVE_LITTLEFS_READPENDING
	bool EraseFlushed;
#endif

	struct lfs_config Config;
	lfs_t Lfs;

	lfs_block_t EraseBlock;
	EVE_GpuHandle EraseHandle; /* 4kB RAM_G buffer for erase/program */

#ifdef EVE_LITTLEFS_READCACHE
	lfs_block_t ReadBlock;
	EVE_GpuHandle ReadHandle; /* 4kB RAM_G read cache, may be GC'd */
	uint32_t LastProg;
#endif

	uint8_t ReadBuffer[EVE_FLASH_WRITE_ALIGN];
	uint8_t ProgBuffer[EVE_FLASH_WRITE_ALIGN];
	uint8_t LookaheadBuffer[32];

	/* Set by Mount, used by lfs callbacks. Lifetime owned externally. */
	EVE_HalContext *HalContext;
	EVE_GpuAlloc *GpuAlloc;
} EVE_LittleFs;

/** Mount the filesystem. Captures phost/ga into the state for later use. */
EVE_EXTRAS_EXPORT bool EVE_LittleFS_Mount(EVE_LittleFs *fs, EVE_HalContext *phost, EVE_GpuAlloc *ga);

/** Unmount the filesystem. */
EVE_EXTRAS_EXPORT void EVE_LittleFS_Unmount(EVE_LittleFs *fs);

/** Read the .esdm metadata sidecar file for the given resource. */
EVE_EXTRAS_EXPORT bool EVE_LittleFs_ReadMetadataFile(EVE_LittleFs *fs, uint8_t *metadata, const char *resourceFile);

#endif /* EVE_LITTLEFS_FLASH */

#define EVE_LittleFs_LoadFlashAddress(fs, addr, file, metadata) (FA_INVALID)

#ifdef __cplusplus
}
#endif

#endif /* EVE_LITTLEFS__H */

/* end of file */
