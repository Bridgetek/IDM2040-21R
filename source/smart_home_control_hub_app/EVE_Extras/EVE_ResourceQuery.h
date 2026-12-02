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
 * @file EVE_ResourceQuery.h
 * @brief Source-specific wrappers around EVE_ResourceProbe.
 *
 * Fills an EVE_ResourceInfo with dimensions, EVE bitmap format,
 * and the RAM_G allocation size the caller will need.
 *
 * For sources backed by an on-device coprocessor query path (EVE SD fs, raw
 * flash; BT820+ with the patch_queryassets firmware), a @p preferCmd flag
 * routes through CMD_QUERYIMAGE / CMD_QUERYASSET instead of running the
 * software probe. The selection between image and asset is driven by the
 * filename extension (EVE SD fs) or an explicit type hint (flash). When no
 * CMD path can be used (chip too old, hint UNKNOWN, AVI under preferCmd, or
 * a software-only source), the wrapper streams bytes from the source and
 * drives EVE_probeResource to completion.
 *
 * Fault handling: wrappers that take a @c preferCmd path internally flush the
 * coprocessor before the CMD query, set SuppressErrorOverlay around it, and
 * on coprocessor fault invoke the caller-supplied reset callback (or
 * EVE_Util_resetCoprocessor when none is provided) so the coprocessor is back
 * to a usable state by the time the wrapper returns. The wrapper does NOT
 * auto-fall-back from a CMD-path fault to the software path; preferCmd=true
 * returns false on chip rejection so callers can distinguish "chip refused"
 * from "neither path worked". Callers that want cmd-then-sw call once with
 * preferCmd=true and (if false) once with preferCmd=false — the internal
 * recovery means the second call sees a clean coprocessor. Callers that need
 * to re-issue post-reset setup (e.g. CMD_SDATTACH on the SD path, flash
 * re-attach) pass that work in via @c resetFn.
 */

#ifndef EVE_RESOURCEQUERY_H
#define EVE_RESOURCEQUERY_H

#include "EVE_ResourceProbe.h"
#include "EVE_GpuAlloc.h"
#include "EVE_LittleFS.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Caller-supplied reset hook for the CMD-query path.
 *
 * Invoked by EVE_queryResource_fs / _flash / _ramG when the on-chip
 * CMD_QUERYIMAGE / CMD_QUERYASSET attempt faults the coprocessor. The hook
 * must bring the coprocessor back to a usable state before the wrapper
 * proceeds to the software-path fallback — at minimum a
 * EVE_Util_resetCoprocessor, plus whatever the caller needs to re-establish
 * after the reset (e.g. CMD_SDATTACH on the SD path, flash re-attach, etc.).
 *
 * Pass NULL to use the default behaviour (EVE_Util_resetCoprocessor only).
 *
 * @p userdata is passed verbatim from the wrapper call, typically the
 * caller's own context handle.
 */
typedef void (*EVE_QueryResetFn)(EVE_HalContext *phost, void *userdata);

/**
 * Query a resource from the host filesystem.
 *
 * STDIO platforms (Windows, Linux): uses fopen / fseek / fread.
 * FATFS platforms (FT9XX, RP2040, STM32 when EVE_ENABLE_FATFS): uses
 * f_open / f_lseek / f_read.
 * Other platforms: returns false (no host filesystem available).
 *
 * @param phost    HAL context.
 * @param filename File path on the host filesystem.
 * @param options  Bitfield (currently honors OPT_TRUECOLOR; see EVE_ResourceProbe.h).
 * @param info     Output, filled on success.
 *
 * @return true on success; false on open / read failure, or if the source
 *         is not a recognized resource type.
 */
EVE_EXTRAS_EXPORT bool EVE_queryResource_hostFs(EVE_HalContext *phost,
    const char *filename, uint32_t options, EVE_ResourceInfo *info);

#ifdef EVE_LITTLEFS_FLASH
/**
 * Query a resource from a mounted LittleFS volume.
 *
 * Uses lfs_file_read for incremental reads with implicit position advance;
 * no length cap on long JPEGs.
 *
 * @param fs       Mounted LittleFs instance.
 * @param filename Path within the volume.
 * @param options  Bitfield (currently honors OPT_TRUECOLOR).
 * @param info     Output, filled on success.
 */
EVE_EXTRAS_EXPORT bool EVE_queryResource_littleFs(EVE_LittleFs *fs,
    const char *filename, uint32_t options, EVE_ResourceInfo *info);
#endif /* EVE_LITTLEFS_FLASH */

/**
 * Query a resource from the EVE SD card filesystem (BT820+).
 *
 * preferCmd=true:
 *   Filename extension picks the CMD path: .jpg/.jpeg/.png -> CMD_QUERYIMAGE_fs,
 *   .reloc -> CMD_QUERYASSET_fs. .avi and unknown extensions fall back to
 *   software. CMD path requires EVE_COCMD_PATCH_QUERY and BT820+ firmware
 *   with the patch_queryassets feature; otherwise it falls back to software.
 *
 * preferCmd=false (software path):
 *   CMD_FSSIZE + CMD_FSREAD copies the whole file into a RAM_G staging buffer
 *   allocated via @p ga, then chunks are read back with EVE_Hal_rdMem to drive
 *   the probe. No length cap.
 *
 * @param phost     HAL context.
 * @param ga        GpuAlloc instance for the software-path staging buffer.
 *                  May be NULL when preferCmd=true AND the call is guaranteed
 *                  to take the CMD path (filename extension is .jpg/.jpeg/.png
 *                  /.reloc, BT820+, patch_queryassets present); otherwise
 *                  required.
 * @param filename  EVE-filesystem path (e.g. "/images/logo.png").
 * @param options   Bitfield (currently honors OPT_TRUECOLOR).
 * @param preferCmd Prefer the on-chip CMD_QUERYIMAGE/CMD_QUERYASSET path.
 * @param info      Output, filled on success.
 *
 * @return true on success; false on any failure. With preferCmd=true a
 *         coprocessor fault leaves @c phost->CmdFault set; the caller is
 *         responsible for recovery.
 */
/**
 * Optional staging-buffer reuse on @p outStagingHandle / @p outStagingSize:
 * the software path of the SD-card query allocates a RAM_G buffer via @p ga,
 * CMD_FSREAD's the whole file into it, and drives the probe by reading bytes
 * back to host with EVE_Hal_rdMem. When both out-pointers are non-NULL, the
 * wrapper hands ownership of that buffer back to the caller on a successful
 * software-path probe: @p *outStagingHandle holds the still-resident file
 * bytes (the caller frees it later) and @p *outStagingSize is the file's
 * actual length in bytes (padding to the 32-byte alignment required by
 * CMD_FSREAD lives at the tail). The caller can then route a subsequent
 * CMD_LOADIMAGE through OPT_MEDIAFIFO against this buffer instead of paying
 * a second SD read. CMD-path success and any failure path leave
 * @p *outStagingHandle = GA_HANDLE_INVALID and @p *outStagingSize = 0. Pass
 * either as NULL to opt out (default frees the staging buffer before return).
 */
EVE_EXTRAS_EXPORT bool EVE_queryResource_fs(EVE_HalContext *phost, EVE_GpuAlloc *ga,
    const char *filename, uint32_t options, bool preferCmd,
    EVE_QueryResetFn resetFn, void *resetUserData,
    EVE_GpuHandle *outStagingHandle, uint32_t *outStagingSize,
    EVE_ResourceInfo *info);

/**
 * Query a resource at a raw flash byte address (BT815+ for any access; BT820+
 * for the CMD query path).
 *
 * preferCmd=true:
 *   Dispatches by @p hint to the on-chip CMD path: JPEG/PNG ->
 *   CMD_QUERYIMAGE_flash, RELOC -> CMD_QUERYASSET_flash. AVI and UNKNOWN
 *   hints fall back to software (no CMD path for those). CMD path also
 *   requires EVE_COCMD_PATCH_QUERY and BT820+ firmware with the
 *   patch_queryassets feature.
 *
 * preferCmd=false (software path):
 *   Chunked CMD_FLASHREAD into a small RAM_G staging buffer (allocated via
 *   @p ga) feeds the probe; supports arbitrary offsets, so JPEG marker scan
 *   has no length cap.
 *
 * @param phost     HAL context.
 * @param ga        GpuAlloc instance for the staging buffer. May be NULL when
 *                  preferCmd=true AND the hint guarantees the CMD path
 *                  (JPEG/PNG/RELOC, BT820+, patch_queryassets present);
 *                  otherwise required.
 * @param flashAddr Flash byte address (64-byte aligned, per CMD_FLASHREAD).
 * @param size      Maximum number of bytes the software path may read,
 *                  typically the size of the flash region the caller
 *                  reserved for this asset. Bounds the JPEG marker scan so
 *                  it can't run off into neighboring assets or erased pages.
 *                  Ignored under preferCmd=true.
 * @param hint      Caller's expectation of the resource type. JPEG/PNG/RELOC
 *                  enable the corresponding CMD path under preferCmd=true.
 *                  UNKNOWN (or AVI) under preferCmd=true falls back to software.
 *                  Ignored under preferCmd=false.
 * @param options   Bitfield (currently honors OPT_TRUECOLOR).
 * @param preferCmd Prefer the on-chip CMD path.
 * @param info      Output, filled on success.
 *
 * @return true on success; false otherwise.
 */
EVE_EXTRAS_EXPORT bool EVE_queryResource_flash(EVE_HalContext *phost, EVE_GpuAlloc *ga,
    int32_t flashAddr, uint32_t size, EVE_ResourceType hint, uint32_t options,
    bool preferCmd, EVE_QueryResetFn resetFn, void *resetUserData,
    EVE_ResourceInfo *info);

/**
 * Query a resource embedded in program memory.
 *
 * All bytes are immediately addressable; a single probe call consumes the
 * minimum prefix needed and returns.
 *
 * @param phost   HAL context.
 * @param data    Pointer to embedded resource bytes (eve_progmem_const for
 *                Harvard architectures).
 * @param size    Number of bytes available.
 * @param options Bitfield (currently honors OPT_TRUECOLOR).
 * @param info    Output, filled on success.
 */
EVE_EXTRAS_EXPORT bool EVE_queryResource_progMem(EVE_HalContext *phost,
    eve_progmem_const uint8_t *data, uint32_t size, uint32_t options,
    EVE_ResourceInfo *info);

/**
 * Query a resource already loaded into RAM_G.
 *

 * preferCmd=true:
 *   Uses the asset's RAM_G region as the media fifo and dispatches
 *   CMD_QUERYIMAGE / CMD_QUERYASSET with OPT_MEDIAFIFO by @p hint.
 *   Requires BT820+ with patch_queryassets and a media-fifo-capable
 *   platform; falls back to software if any prerequisite is missing or
 *   the hint is AVI/UNKNOWN.
 *
 *   Important: the media fifo is a single shared hardware resource. The
 *   caller must ensure no background-video media-fifo state is active
 *   across this call.
 *
 * preferCmd=false (software path):
 *   Streams the source back to host memory in chunks via EVE_Hal_rdMem and
 *   drives the software probe.
 *
 * @param phost     HAL context.
 * @param ramAddr   RAM_G byte address. Must be 4-byte aligned for the CMD
 *                  path; software path tolerates any alignment.
 * @param size      Bytes of asset data at @p ramAddr.
 * @param hint      Caller's expectation of the resource type. JPEG/PNG/RELOC
 *                  enable the corresponding CMD path under preferCmd=true.
 *                  UNKNOWN (or AVI) under preferCmd=true falls back to
 *                  software. Ignored under preferCmd=false.
 * @param options   Bitfield (currently honors OPT_TRUECOLOR).
 * @param preferCmd Prefer the media-fifo-routed CMD path.
 * @param info      Output, filled on success.
 */
EVE_EXTRAS_EXPORT bool EVE_queryResource_ramG(EVE_HalContext *phost,
    uint32_t ramAddr, uint32_t size, EVE_ResourceType hint, uint32_t options,
    bool preferCmd, EVE_QueryResetFn resetFn, void *resetUserData,
    EVE_ResourceInfo *info);

#ifdef __cplusplus
}
#endif

#endif /* EVE_RESOURCEQUERY_H */

/* end of file */
