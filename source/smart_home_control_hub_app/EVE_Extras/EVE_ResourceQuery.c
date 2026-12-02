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

/**
 * @file EVE_ResourceQuery.c
 * @brief Implementation of the source-specific resource query wrappers.
 *
 * Each public wrapper either:
 *   - dispatches to the on-chip CMD_QUERYIMAGE / CMD_QUERYASSET path (preferCmd
 *     on EVE SD / flash, when the firmware patch and chip support it), or
 *   - drives EVE_probeResource with bytes streamed from the source.
 *
 * For the CMD path, the queried dimensions / size / format are written
 * directly into EVE_ResourceInfo (see fillFromCmdImage / fillFromCmdAsset);
 * the chip has already parsed the file honoring the caller's options, so no
 * host-side probe round-trip is needed.
 */

#include "EVE_ResourceQuery.h"
#include "EVE_Util.h" /* EVE_Util_resetCoprocessor: default fault-recovery hook. */

#include <string.h>

#ifdef EVE_LITTLEFS_FLASH
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4146)
#endif
#include <lfs.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#endif

/* ============================================================
 * Tunable buffer sizes
 * ============================================================ */

/* Per-call read chunk for hostFs / littleFs / fs-software / flash-software /
 * ramG paths. Lives on the stack (host side) and in a RAM_G staging buffer
 * for the on-device sources. 1 KB amortizes coprocessor round-trips on
 * CMD_FLASHREAD chunked reads while staying within typical embedded stack
 * budgets. Tunable per project. Must be a multiple of 64 to satisfy the
 * CMD_FLASHREAD alignment requirements (src 64-aligned, num %4 == 0). */
#ifndef EVE_QUERY_CHUNK_SIZE
#define EVE_QUERY_CHUNK_SIZE 1024u
#endif

/* ============================================================
 * Common helpers
 * ============================================================ */

/* Case-insensitive suffix match (ext is lowercase, includes the leading dot). */
static bool endsWithCI(const char *path, const char *ext)
{
	if (!path || !ext)
		return false;
	size_t pl = strlen(path);
	size_t el = strlen(ext);
	if (pl < el)
		return false;
	const char *p = path + (pl - el);
	for (size_t i = 0; i < el; ++i)
	{
		char a = p[i];
		if (a >= 'A' && a <= 'Z')
			a = (char)(a + ('a' - 'A'));
		if (a != ext[i])
			return false;
	}
	return true;
}

/* Prep / cleanup pair around every CMD-query attempt: pre-flush + suppress
 * the debug overlay so chip rejections are quiet, recover on fault via the
 * caller's hook (default EVE_Util_resetCoprocessor) so the next call sees a
 * clean coprocessor. */
static bool prepareCmdQuery(EVE_HalContext *phost)
{
	/* CMD_QUERYIMAGE / CMD_QUERYASSET (and their _fs / _flash variants) are
	 * added by the patch_queryassets firmware patch ("qa-*"). The base
	 * BT820 firmware does NOT recognize these opcodes; calling them without
	 * the patch loaded faults the coprocessor on every call.
	 *
	 * Two gates needed:
	 *   - Compile-time (EVE_COCMD_PATCH_QUERY): the queryImage_* symbols
	 *     don't exist in builds without the patch headers. tryXxxQueryCmd's
	 *     bodies are already #if-guarded on it and compile to no-ops; this
	 *     gate avoids running callers through prepareCmdQuery /
	 *     recoverCmdQuery / a coprocessor reset when nothing could run.
	 *   - Runtime (EVE_Hal_hasPatch): when the symbols are present but the
	 *     chip doesn't have the patch loaded, every call faults.
	 *
	 * Bailing here makes callers fall through to the SW path. */
	(void)phost;
	return false;
}

static void recoverCmdQuery(EVE_HalContext *phost,
    EVE_QueryResetFn resetFn, void *resetUserData)
{
	phost->SuppressErrorOverlay = false;
	if (phost->CmdFault)
	{
		if (resetFn)
			resetFn(phost, resetUserData);
		else
			EVE_Util_resetCoprocessor(phost);
	}
}

/* Classify a filename by extension. Returns EVE_RESOURCE_UNKNOWN for
 * extensions with no CMD path (e.g. AVI, which has no
 * CMD_QUERYIMAGE/CMD_QUERYASSET support). */
static EVE_ResourceType typeFromExtension(const char *filename)
{
	if (endsWithCI(filename, ".jpg") || endsWithCI(filename, ".jpeg"))
		return EVE_RESOURCE_JPEG;
	if (endsWithCI(filename, ".png"))
		return EVE_RESOURCE_PNG;
	if (endsWithCI(filename, ".reloc"))
		return EVE_RESOURCE_RELOC;
	return EVE_RESOURCE_UNKNOWN;
}


/* ============================================================
 * progMem
 * ============================================================ */

EVE_EXTRAS_EXPORT bool EVE_queryResource_progMem(EVE_HalContext *phost,
    eve_progmem_const uint8_t *data, uint32_t size, uint32_t options,
    EVE_ResourceInfo *info)
{
	if (!phost || !data || !info)
		return false;
	EVE_CHIPID_T chipId = EVE_CHIPID;

	EVE_ResourceProbe probe;
	EVE_initProbe(&probe);

	/* Unified memory: feed the whole region in one call. The probe consumes
	 * only the prefix it needs and returns. */
	return EVE_probeResource(&probe, chipId, data, size, options, info) == 1;
}

/* ============================================================
 * ramG
 * ============================================================ */

/* CMD path for raw RAM_G: temporarily re-publish the asset's RAM_G region as
 * a media fifo so CMD_QUERYIMAGE / CMD_QUERYASSET (with OPT_MEDIAFIFO) reads
 * the bytes directly on-chip.
 *
 * Fifo size is the asset size rounded DOWN to a multiple of 4, so the fifo
 * region is contained entirely within the caller's RAM_G buffer (no extra
 * headroom needed). The media fifo's empty/full marker gap consumes the
 * trailing 4 bytes of the fifo, so the coprocessor sees `fifoSize - 4` bytes
 * of asset data. That covers any header probe: PNG IHDR sits at byte 16,
 * RELOC's asset_size at byte 4, and JPEG's SOF is reached before the
 * entropy-coded image data that makes up the bulk of the file. The query
 * never needs the asset's final bytes.
 *
 * Caller is responsible for ensuring nothing else uses the media fifo
 * concurrently (it's a global hardware resource); typical use is to clear
 * any background-video fifo before calling. */

EVE_EXTRAS_EXPORT bool EVE_queryResource_ramG(EVE_HalContext *phost,
    uint32_t ramAddr, uint32_t size, EVE_ResourceType hint, uint32_t options,
    bool preferCmd, EVE_QueryResetFn resetFn, void *resetUserData,
    EVE_ResourceInfo *info)
{
	if (!phost || !info)
		return false;
	EVE_CHIPID_T chipId = EVE_CHIPID;

	if (preferCmd)
	{
		(void)hint; (void)resetFn; (void)resetUserData;
	}
	(void)hint; (void)resetFn; (void)resetUserData;

	EVE_ResourceProbe probe;
	EVE_initProbe(&probe);

	uint8_t buf[EVE_QUERY_CHUNK_SIZE];
	uint32_t offset = 0;
	while (offset < size)
	{
		uint32_t chunk = size - offset;
		if (chunk > sizeof(buf)) chunk = sizeof(buf);
		EVE_Hal_rdMem(phost, buf, ramAddr + offset, chunk);
		int r = EVE_probeResource(&probe, chipId, buf, chunk, options, info);
		if (r == 1) return true;
		if (r == -1) return false;
		offset += chunk;
	}
	return false;
}

/* ============================================================
 * hostFs (STDIO and FATFS variants)
 * ============================================================ */

/* Platform gating mirrors EVE_LoadFile_STDIO.c / EVE_LoadFile_FATFS.c so the
 * choice tracks the rest of the HAL. STDIO covers Win32/Linux desktop;
 * FATFS covers FT9XX / RP2040 / STM32 when EVE_ENABLE_FATFS is on. */


EVE_EXTRAS_EXPORT bool EVE_queryResource_hostFs(EVE_HalContext *phost,
    const char *filename, uint32_t options, EVE_ResourceInfo *info)
{
	(void)phost; (void)filename; (void)options; (void)info;
	/* No host filesystem available on this platform. */
	return false;
}


/* ============================================================
 * littleFs
 * ============================================================ */

#ifdef EVE_LITTLEFS_FLASH

EVE_EXTRAS_EXPORT bool EVE_queryResource_littleFs(EVE_LittleFs *fs,
    const char *filename, uint32_t options, EVE_ResourceInfo *info)
{
	if (!fs || !filename || !info)
		return false;
	if (!fs->Mounted)
		return false;
	if (!fs->HalContext)
		return false;
	EVE_HalContext *phost = fs->HalContext; /* EVE_CHIPID reads phost on multi-target builds */
	EVE_CHIPID_T chipId = EVE_CHIPID;
	(void)phost;

	lfs_file_t file;
	uint8_t fileBuf[EVE_FLASH_WRITE_ALIGN];
	struct lfs_file_config fileConfig = { 0 };
	fileConfig.buffer = fileBuf;
	if (lfs_file_opencfg(&fs->Lfs, &file, filename, LFS_O_RDONLY, &fileConfig) != 0)
		return false;

	EVE_ResourceProbe probe;
	EVE_initProbe(&probe);

	uint8_t buf[EVE_QUERY_CHUNK_SIZE];
	bool ok = false;
	for (;;)
	{
		lfs_ssize_t n = lfs_file_read(&fs->Lfs, &file, buf, sizeof(buf));
		if (n <= 0) break; /* EOF (0) or error (<0) */
		int r = EVE_probeResource(&probe, chipId, buf, (uint32_t)n, options, info);
		if (r == 1) { ok = true; break; }
		if (r == -1) break;
	}

	lfs_file_close(&fs->Lfs, &file);
	return ok;
}

#endif /* EVE_LITTLEFS_FLASH */

/* ============================================================
 * fs (EVE SD card, BT820+)
 * ============================================================ */

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)

/* CMD path for EVE SD: pick CMD_QUERYIMAGE_fs / CMD_QUERYASSET_fs by
 * extension. Returns true if the CMD path was used AND succeeded; false
 * means "fall through to software" (the extension didn't match a
 * CMD-supported type, or the patch isn't compiled in). A coprocessor fault
 * during the CMD path also returns false; the caller handles recovery and
 * re-calls with preferCmd=false if a software fallback is wanted. */
static bool tryFsQueryCmd(EVE_HalContext *phost, EVE_CHIPID_T chipId,
    const char *filename, uint32_t options, EVE_ResourceInfo *info, bool *outFault)
{
	*outFault = false;
	EVE_ResourceType type = typeFromExtension(filename);

	(void)phost; (void)chipId; (void)options; (void)info;

	/* Extension is AVI / unknown, or the patch isn't compiled in: caller's
	 * software fallback runs. */
	return false;
}

/* Software path for EVE SD: CMD_FSSIZE + CMD_FSREAD copies the whole file
 * into a RAM_G staging buffer (allocated via @p ga), then the probe is driven
 * with chunked EVE_Hal_rdMem reads. CMD_FSREAD has no partial-read option, so
 * the full file is staged and there is no length cap.
 *
 * If @p outStagingHandle and @p outStagingSize are both non-NULL and the
 * probe succeeds, the staging handle is handed back to the caller for reuse
 * (e.g. CMD_LOADIMAGE via OPT_MEDIAFIFO against this buffer instead of
 * re-reading from the SD card). Otherwise the staging is freed before return. */
static bool fsQuerySoftware(EVE_HalContext *phost, EVE_CHIPID_T chipId, EVE_GpuAlloc *ga,
    const char *filename, uint32_t options,
    EVE_GpuHandle *outStagingHandle, uint32_t *outStagingSize,
    EVE_ResourceInfo *info)
{
	uint32_t fileSize = EVE_CoCmd_fsSize(phost, filename);
	if (fileSize == 0 || fileSize == 0xFFFFFFFFu)
		return false;

	/* CMD_FSREAD requires a 32-byte aligned destination; pad up so a
	 * granular write past the asset can't overrun the allocation. */
	uint32_t allocSize = (fileSize + 31u) & ~31u;
	EVE_GpuHandle handle = EVE_GpuAlloc_AlignedAlloc(ga, allocSize, GA_GC_FLAG, 32);
	uint32_t stagingAddr = EVE_GpuAlloc_Get(ga, handle);
	if (stagingAddr == GA_INVALID)
		return false;

	bool ok = false;
	if (EVE_CoCmd_fsRead(phost, stagingAddr, filename) == 0)
	{
		EVE_ResourceProbe probe;
		EVE_initProbe(&probe);

		uint8_t buf[EVE_QUERY_CHUNK_SIZE];
		uint32_t offset = 0;
		while (offset < fileSize)
		{
			uint32_t chunk = fileSize - offset;
			if (chunk > sizeof(buf)) chunk = sizeof(buf);
			EVE_Hal_rdMem(phost, buf, stagingAddr + offset, chunk);
			int r = EVE_probeResource(&probe, chipId, buf, chunk, options, info);
			if (r == 1) { ok = true; break; }
			if (r == -1) break;
			offset += chunk;
		}
	}

	if (ok && outStagingHandle && outStagingSize)
	{
		/* Hand ownership of the staging buffer back to the caller so a
		 * subsequent CMD_LOADIMAGE can reuse the bytes already in RAM_G. */
		*outStagingHandle = handle;
		*outStagingSize = fileSize;
	}
	else
	{
		EVE_GpuAlloc_Free(ga, handle);
	}
	return ok;
}

EVE_EXTRAS_EXPORT bool EVE_queryResource_fs(EVE_HalContext *phost, EVE_GpuAlloc *ga,
    const char *filename, uint32_t options, bool preferCmd,
    EVE_QueryResetFn resetFn, void *resetUserData,
    EVE_GpuHandle *outStagingHandle, uint32_t *outStagingSize,
    EVE_ResourceInfo *info)
{
	/* Default the staging out-params to "nothing to reuse" so the caller can
	 * always inspect them after the call without first checking the return
	 * value or the path taken. */
	if (outStagingHandle) *outStagingHandle = GA_HANDLE_INVALID;
	if (outStagingSize)   *outStagingSize = 0;

	if (!phost || !filename || !info)
		return false;
	if (EVE_CHIPID < EVE_BT820)
		return false; /* No EVE SD support pre-BT820. */
	EVE_CHIPID_T chipId = EVE_CHIPID;

	if (preferCmd)
	{
		if (prepareCmdQuery(phost))
		{
			bool fault = false;
			bool ok = tryFsQueryCmd(phost, chipId, filename, options, info, &fault);
			recoverCmdQuery(phost, resetFn, resetUserData);
			if (ok)
				return true; /* CMD path: no staging, out-params stay empty. */
			if (fault)
				return false;
			/* CMD path didn't apply (extension was AVI/unknown or patch
			 * absent) — fall through to the software path. */
		}
	}

	if (!ga)
		return false; /* Software fallback requires a GpuAlloc for staging. */
	return fsQuerySoftware(phost, chipId, ga, filename, options,
	    outStagingHandle, outStagingSize, info);
}

#else /* !BT820: no EVE SD support */

EVE_EXTRAS_EXPORT bool EVE_queryResource_fs(EVE_HalContext *phost, EVE_GpuAlloc *ga,
    const char *filename, uint32_t options, bool preferCmd,
    EVE_QueryResetFn resetFn, void *resetUserData,
    EVE_GpuHandle *outStagingHandle, uint32_t *outStagingSize,
    EVE_ResourceInfo *info)
{
	(void)phost; (void)ga; (void)filename; (void)options; (void)preferCmd;
	(void)resetFn; (void)resetUserData; (void)info;
	if (outStagingHandle) *outStagingHandle = GA_HANDLE_INVALID;
	if (outStagingSize)   *outStagingSize = 0;
	return false;
}

#endif /* BT820 fs */

/* ============================================================
 * flash
 * ============================================================ */


EVE_EXTRAS_EXPORT bool EVE_queryResource_flash(EVE_HalContext *phost, EVE_GpuAlloc *ga,
    int32_t flashAddr, uint32_t size, EVE_ResourceType hint, uint32_t options,
    bool preferCmd, EVE_QueryResetFn resetFn, void *resetUserData,
    EVE_ResourceInfo *info)
{
	(void)phost; (void)ga; (void)flashAddr; (void)size; (void)hint;
	(void)options; (void)preferCmd; (void)resetFn; (void)resetUserData;
	(void)info;
	return false;
}


/* end of file */
