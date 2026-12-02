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
 * @file EVE_ResourceProbe.h
 * @brief Host-side resource header probe: identify a file's format and
 *        predict the EVE bitmap format, dimensions, and RAM_G allocation
 *        size from its leading bytes.
 *
 * Software analog of CMD_QUERYIMAGE for the cases where it isn't available
 * (pre-BT820, or any context where the resource hasn't been decoded yet).
 * Used by callers that load arbitrary files without .esdm metadata to
 * size the destination buffer correctly instead of allocating worst-case.
 *
 * Stateful: feed bytes incrementally. AVI, RELOC, and non-indexed PNG
 * complete after a short fixed lead-in; indexed PNG continues into the
 * chunk stream to locate PLTE/tRNS, and JPEG can scan past large APP
 * segments (EXIF thumbnails, embedded ICC profiles, COM text). The state
 * machine consumes bytes until it has what it needs or hits a definitive
 * failure.
 *
 * The probe is chip-agnostic. Format mapping is driven by the caller's
 * @p options argument (currently OPT_TRUECOLOR). The caller is responsible
 * for passing only options that the target chip honors at decode.
 */

#ifndef EVE_RESOURCEPROBE_H
#define EVE_RESOURCEPROBE_H

#include "EVE_Base.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Recognized resource container types. */
typedef enum
{
	EVE_RESOURCE_UNKNOWN = 0,
	EVE_RESOURCE_JPEG,  /**< JFIF / Exif JPEG (SOI: FF D8) */
	EVE_RESOURCE_PNG,   /**< PNG (signature: 89 50 4E 47 0D 0A 1A 0A) */
	EVE_RESOURCE_AVI,   /**< RIFF AVI ("RIFF" ... "AVI ") */
	EVE_RESOURCE_RELOC, /**< EVE relocatable asset (signature: 44 AA 00 01) */
} EVE_ResourceType;

/** EVE_ResourceInfo::Flags bits. */
#define EVE_RESOURCE_FLAG_HASALPHA           (1u << 0) /**< Decoded output carries an alpha channel */
#define EVE_RESOURCE_FLAG_INDEXED            (1u << 1) /**< Source uses an indexed/palette color model (PNG color_type 3). See EVE_RESOURCE_FLAG_PALETTE_AFTER_DATA for the chip-side palette layout. */
#define EVE_RESOURCE_FLAG_HARDWARE_LOADABLE  (1u << 2) /**< The chipId passed to EVE_probeResource has a hardware decoder for this asset type (CMD_LOADIMAGE for JPEG/PNG, CMD_VIDEOFRAME for AVI, CMD_LOADASSET for RELOC). When clear, the caller handles the asset in software or refuses it. */
#define EVE_RESOURCE_FLAG_PALETTE_AFTER_DATA (1u << 3) /**< Indexed-PNG layout flag, reserved for future hardware. When set: bitmap data at out_addr, palette at out_addr + Stride*Height (palette-after). When clear (default): palette at out_addr (PaletteSize bytes), bitmap data at out_addr + PaletteSize (palette-front). Every chip currently supported is palette-front, so the probe never sets this bit; it stays defined for hardware that uses a palette-after layout. Only meaningful when EVE_RESOURCE_FLAG_INDEXED is also set. */

/**
 * Probe result, filled in when EVE_probeResource returns 1.
 *
 * Width/Height/Format/Stride describe the predicted decoded output for the
 * given @p options. Size is the RAM_G allocation the caller should reserve:
 * stride*height for plain bitmaps, plus a 1024-byte palette for
 * PALETTEDARGB8, or the relocatable's inflated size (32-byte padded) for
 * EVE_RESOURCE_RELOC. RELOC carries no width/height/format/stride — the
 * .reloc container is opaque on its own and only Size is meaningful.
 *
 * Channels/BitDepth/Flags are diagnostic source-side properties (PNG
 * color_type / bit_depth, JPEG component count) preserved for callers that
 * want to second-guess the format mapping. They are zero for RELOC.
 */
typedef struct
{
	EVE_ResourceType Type;
	uint8_t Channels;  /**< JPEG Nf (1=grayscale, 3=YCbCr, 4=CMYK); PNG sample channels per pixel. 0 for non-image. */
	uint8_t BitDepth;  /**< PNG IHDR bit_depth (1/2/4/8/16) or JPEG SOF sample precision (typically 8). 0 for AVI/RELOC. */
	uint8_t Flags;     /**< EVE_RESOURCE_FLAG_* bits */
	uint8_t _Padding;
	uint32_t Width;    /**< 0 for RELOC */
	uint32_t Height;   /**< 0 for RELOC */
	uint32_t Format;   /**< Predicted EVE bitmap format (matches EVE_GpuDefs values); 0 for RELOC */
	uint32_t Stride;   /**< Predicted row stride in bytes (packed: width * bytes-per-pixel); 0 for RELOC */
	uint32_t Size;     /**< RAM_G allocation needed in bytes; for RELOC: inflated asset size rounded up to 32 B */
	uint32_t PaletteSize; /**< Palette block size in bytes (PALETTEDARGB8 only — N*4 where N is
	                           the PNG PLTE entry count; the chip writes a tight palette rather
	                           than padding to 256 entries). 0 for non-indexed formats / RELOC. */
} EVE_ResourceInfo;

/**
 * Incremental probe state. Initialize with EVE_initProbe before the first
 * EVE_probeResource call. The fields are exposed only so callers can stack-
 * or struct-allocate it; all members other than Type and Position are
 * implementation detail.
 */
typedef struct
{
	uint8_t Type;     /**< EVE_ResourceType once detected, EVE_RESOURCE_UNKNOWN before */
	uint8_t Phase;    /**< Internal: parser phase */
	uint8_t BufLen;   /**< Internal: bytes currently buffered in Buf */
	uint8_t SubState; /**< Internal: format-scan sub-state bits (PNG: bit 0 = PLTE seen). */
	uint32_t Pending; /**< Internal: bytes remaining in current segment / chunk body / skip
	                       count. uint32_t because PNG chunk lengths are uint32 in the spec
	                       (IDAT alone can run into hundreds of KB on large indexed PNGs);
	                       JPEG segment lengths fit in 16 bits but use the same field. */
	uint32_t Position; /**< Total bytes consumed across all calls */
	uint8_t Buf[16];  /**< Internal: accumulator for detection / multi-byte fields / JPEG SOF body */
} EVE_ResourceProbe;

/** Initialize / reset a probe state. Always call before the first
 *  EVE_probeResource call on a given EVE_ResourceProbe. */
EVE_EXTRAS_EXPORT void EVE_initProbe(EVE_ResourceProbe *probe);

/**
 * Feed bytes incrementally to the probe.
 *
 * @param probe   State. Must be initialized with EVE_initProbe before the first call.
 *                Subsequent calls resume from where the previous call left off.
 * @param chipId  Target EVE chip identifier (typically @c EVE_CHIPID). Drives
 *                chip-aware format mapping (OPT_TRUECOLOR only honored on
 *                BT820+, so RGB8/ARGB8/PALETTEDARGB8 are predicted only when
 *                available) and the EVE_RESOURCE_FLAG_HARDWARE_LOADABLE
 *                bit in @p info->Flags.
 * @param data    Bytes from the resource file, starting at byte offset
 *                @p probe->Position. May be NULL when @p size is 0.
 * @param size    Number of bytes available at @p data. A size of 0 is a no-op
 *                that returns 0 (caller signaling no progress, not EOF).
 * @param options Bitfield. Currently honors OPT_TRUECOLOR for JPEG/PNG output
 *                format mapping (ignored when @p chipId predates BT820).
 *                Other bits are reserved and should be 0.
 * @param info    Output, filled in when the function returns 1. Untouched on
 *                returns of 0 or -1.
 *
 * @retval  1 Complete; @p info is filled in.
 * @retval  0 More bytes needed; call again with the next chunk.
 * @retval -1 Not a recognized format, or malformed. Sticky: subsequent calls
 *            on the same probe also return -1 without consuming bytes.
 */
EVE_EXTRAS_EXPORT int EVE_probeResource(EVE_ResourceProbe *probe,
    EVE_CHIPID_T chipId, const uint8_t *data, uint32_t size,
    uint32_t options, EVE_ResourceInfo *info);

#ifdef __cplusplus
}
#endif

#endif /* EVE_RESOURCEPROBE_H */

/* end of file */
