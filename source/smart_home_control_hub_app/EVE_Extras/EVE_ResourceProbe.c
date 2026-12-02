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
 * @file EVE_ResourceProbe.c
 * @brief Implementation of the resource header probe.
 *
 * One probe per file. Each public call consumes some bytes, advances an
 * internal state machine, and returns 0 (need more), 1 (done, info filled),
 * or -1 (malformed / unrecognized).
 *
 * Format-specific behavior:
 *  - JPEG: scan markers from SOI; skip APP/COM/DHT/DQT/DRI segments by length
 *    and parse the first SOFn (n in {0..3, 5..7, 9..11, 13..15}) for height,
 *    width, Nf. SOS (FF DA) reached before any SOF is an error.
 *  - PNG: skip the remainder of the 8-byte signature + IHDR length + "IHDR"
 *    type (12 bytes after detection), then read width, height, bit_depth,
 *    color_type. Indexed PNGs continue into the chunk stream for PLTE/tRNS.
 *  - AVI: validate "AVI ", "LIST", "hdrl", "avih" at their fixed offsets,
 *    skip the avih body up to offset 64, read width and height (LE).
 *  - RELOC: after the 4-byte signature, read the 32-bit inflated asset_size
 *    (LE) and round it up to a 32-byte boundary (CMD_LOADASSET pad rule).
 */

#include "EVE_ResourceProbe.h"

#include <string.h>

/* Internal phases. Ordering is not significant. */
enum
{
	PHASE_INIT = 0,         /* No bytes consumed yet */
	PHASE_DETECT_2,         /* Got 0xFF, need 1 more byte for JPEG SOI confirmation */
	PHASE_DETECT_4,         /* Accumulating up to 4 bytes for PNG/AVI/RELOC magic */

	/* JPEG marker scan */
	PHASE_JPEG_FIND_FF,     /* Scanning for next 0xFF */
	PHASE_JPEG_MARKER,      /* Expecting marker byte after 0xFF */
	PHASE_JPEG_LEN_HI,      /* Expecting segment length high byte (BE) */
	PHASE_JPEG_LEN_LO,      /* Expecting segment length low byte (BE) */
	PHASE_JPEG_SKIP,        /* Skipping Pending bytes of a non-SOF segment */
	PHASE_JPEG_SOF,         /* Accumulating 6 bytes of SOF body */

	/* PNG */
	PHASE_PNG_SKIP,         /* Skipping Pending bytes to reach the IHDR width offset */
	PHASE_PNG_IHDR,         /* Accumulating 10 bytes: width(4) + height(4) + bd(1) + ct(1) */
	/* Below: indexed-PNG-only PLTE scan, entered when IHDR's color_type == 3.
	 * Walks chunks after IHDR until PLTE is found (then reports its byte
	 * length as PaletteSize) or IDAT/IEND is reached without one (malformed
	 * indexed PNG → FAIL). Non-indexed PNGs skip directly from IHDR to DONE. */
	PHASE_PNG_POST_IHDR,    /* Skip remaining IHDR body + CRC (7 bytes) */
	PHASE_PNG_CHUNK_LEN,    /* Accumulate 4-byte chunk length into Buf[10..13] */
	PHASE_PNG_CHUNK_TYPE,   /* Accumulate 4-byte chunk type into Buf[10..13] */
	PHASE_PNG_CHUNK_BODY,   /* Skip non-PLTE chunk body + CRC (Pending bytes) */

	/* AVI */
	PHASE_AVI_LEAD,         /* Validating tags and skipping to width offset (offset 4..63) */
	PHASE_AVI_DIMS,         /* Accumulating 8 bytes: width(4 LE) + height(4 LE) */

	/* RELOC */
	PHASE_RELOC_SIZE,       /* Accumulating 4 bytes: asset_size (LE) */

	PHASE_DONE,             /* Sticky terminal state */
	PHASE_FAIL              /* Sticky terminal state */
};

/* JPEG marker-byte categorization. Markers without a length: SOI/EOI/RST/TEM.
   SOFn markers with dimensions: 0xC0..0xCF except DHT (C4), JPG (C8), DAC (CC). */
#define JPEG_IS_STANDALONE(m) ((m) == 0xD8 || (m) == 0xD9 || ((m) >= 0xD0 && (m) <= 0xD7) || (m) == 0x01)
#define JPEG_IS_SOF(m) (((m) >= 0xC0 && (m) <= 0xCF) && (m) != 0xC4 && (m) != 0xC8 && (m) != 0xCC)
#define JPEG_IS_SOS(m) ((m) == 0xDA)

/* SOF-pending flag, stashed in Buf[0] between PHASE_JPEG_LEN_* and PHASE_JPEG_SKIP/SOF. */
#define JPEG_FLAG_SOF 1

static uint32_t rd32be(const uint8_t *p)
{
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
	    | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint32_t rd32le(const uint8_t *p)
{
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
	    | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* AVI lead-in: bytes at these file offsets must match the corresponding tag
 * character. Bytes at other offsets are not validated (size fields, list
 * payload bytes ahead of avih dwWidth). Returns 0 when no validation applies. */
static uint8_t avi_expected(uint32_t fileOffset)
{
	if (fileOffset >= 8 && fileOffset < 12) return (uint8_t)"AVI "[fileOffset - 8];
	if (fileOffset >= 12 && fileOffset < 16) return (uint8_t)"LIST"[fileOffset - 12];
	if (fileOffset >= 20 && fileOffset < 24) return (uint8_t)"hdrl"[fileOffset - 20];
	if (fileOffset >= 24 && fileOffset < 28) return (uint8_t)"avih"[fileOffset - 24];
	return 0;
}

/* @p hvY packs the Y component's H_1 (high nibble) / V_1 (low nibble)
 * sampling factors from the SOF first-component triplet. 0 when the SOF
 * body parse did not read past the basic header. */
static void fillJpeg(EVE_ResourceInfo *info, EVE_CHIPID_T chipId, uint32_t w, uint32_t h,
    uint8_t nf, uint8_t precision, uint8_t sofMarker, uint8_t hvY, uint32_t options)
{
	/* Zero first so fields a JPEG fill doesn't touch (PaletteSize, _Padding)
	 * are defined: JPEG has no palette, and PaletteSize must be 0 or callers
	 * that derive image_offset = PaletteSize read uninitialized stack memory. */
	memset(info, 0, sizeof(*info));
	info->Type = EVE_RESOURCE_JPEG;
	info->Channels = nf;
	info->BitDepth = precision;
	info->Width = w;
	info->Height = h;

	/* CMD_LOADIMAGE / JPEG default output is RGB565; the JPEG-specific options
	 * override that:
	 *   OPT_MONO      -> L8     (1 bpp)
	 *   OPT_YCBCR     -> YCBCR  (1 bpp avg; 4 bytes per 2x2 macroblock,
	 *                            baseline 4:2:0 + w%16==0 + h%2==0)
	 *   OPT_TRUECOLOR -> ARGB8  (4 bpp; BT820+ only, alpha forced 0xFF and
	 *                            applied to grayscale JPEGs as well)
	 * Options precedence here mirrors the chip's: TRUECOLOR > YCBCR > MONO.
	 * On pre-BT820 chips OPT_TRUECOLOR is ignored even if the bit is set.
	 * ARGB8 / YCBCR outputs are BT820+ only; on hardcoded pre-BT820 targets
	 * these branches (and the format macros) do not exist, and the
	 * prediction falls through to the L8 / RGB565 arms (hw-loadable is
	 * cleared for OPT_YCBCR below either way). */
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	bool truecolor = (options & OPT_TRUECOLOR) && (chipId >= EVE_BT820);
	if (truecolor)
	{
		info->Format = ARGB8;
		info->Stride = w * 4;
	}
	else if (options & OPT_YCBCR)
	{
		/* YCBCR packs a 2x2 source-pixel macroblock into 4 bytes — 1 byte
		 * per pixel on average. The per-row byte stride is w (the 2-row
		 * band fills 2*w bytes); BITMAP_LAYOUT linestride is set to w. */
		info->Format = YCBCR;
		info->Stride = w;
	}
	else
#endif
	    if (options & OPT_MONO)
	{
		info->Format = L8;
		info->Stride = w;
	}
	else
	{
		info->Format = RGB565;
		info->Stride = w * 2;
	}
	info->Size = info->Stride * h;

	/* HARDWARE_LOADABLE: every EVE generation has a JPEG decoder, but the
	 * supported inputs are baseline DCT only, 8-bit sample precision, and
	 * grayscale (Nf=1) or YCbCr (Nf=3). Progressive (SOF2), arithmetic
	 * (SOFn for n in {9..11, 13..15}), 12-bit precision, and CMYK (Nf=4)
	 * fault the coprocessor. Other SOF types (lossless, hierarchical) are
	 * not produced by typical encoders and are not singled out — they all
	 * fall through this gate. */
	bool sof_supported = (sofMarker == 0xC0);
	bool prec_supported = (precision == 8);
	bool nf_supported = (nf == 1 || nf == 3);
	bool hw_loadable = (chipId >= EVE_FT800 && sof_supported && prec_supported && nf_supported);

	/* OPT_YCBCR (observed behavior):
	 *   EVE1/EVE2 (chipId < EVE_BT815): CMD_LOADIMAGE returns without
	 *     faulting. Not flagged loadable.
	 *   EVE3/EVE4 (EVE_BT815..< EVE_BT820): faults with
	 *     "illegal option in cmd_loadimage()".
	 *   EVE5 (>= EVE_BT820): requires Nf=3 with 4:2:0 chroma subsampling
	 *     (Y H=2, V=2), w%16==0, h%2==0. Other inputs fault with
	 *     "unsupported JPEG chroma in cmd_loadimage()".
	 * Format / Size remain the OPT_YCBCR values regardless; both are
	 * defined as meaningful only when hw-loadable=1. */
	if (hw_loadable && (options & OPT_YCBCR))
	{
		if (chipId < EVE_BT820)
		{
			hw_loadable = false;
		}
		else
		{
			uint8_t hY = (uint8_t)((hvY >> 4) & 0xF);
			uint8_t vY = (uint8_t)(hvY & 0xF);
			bool is_420 = (nf == 3 && hY == 2 && vY == 2);
			bool dim_ok = ((w & 15u) == 0u) && ((h & 1u) == 0u);
			if (!is_420 || !dim_ok)
				hw_loadable = false;
		}
	}

	if (hw_loadable)
		info->Flags |= EVE_RESOURCE_FLAG_HARDWARE_LOADABLE;
}

static void fillPng(EVE_ResourceInfo *info, EVE_CHIPID_T chipId, uint32_t w, uint32_t h,
    uint8_t bd, uint8_t ct, uint32_t options)
{
	/* PNG color_type: 0=gray, 2=rgb, 3=indexed, 4=gray+alpha, 6=rgba.
	 * Bit 2 set means rgb (channels per pixel includes color), bit 1 set means
	 * indexed (palette), bit 0 set means alpha. */
	bool hasAlpha = (ct & 0x04) != 0;
	bool isIndexed = (ct == 3);
	uint8_t channels;
	switch (ct)
	{
	case 0: channels = 1; break;        /* gray */
	case 2: channels = 3; break;        /* rgb */
	case 3: channels = 1; break;        /* indexed (1 index per pixel) */
	case 4: channels = 2; break;        /* gray+alpha */
	case 6: channels = 4; break;        /* rgba */
	default: channels = 0; break;
	}

	/* Indexed-PNG palette layout: palette-FRONT on every supported chip.
	 *   BT820+ PALETTEDARGB8 (fmt=21, 4-byte entries)
	 *   EVE3/EVE4 PALETTED565 / PALETTED4444 (fmt=14/15, 2-byte entries),
	 *     palette tightly sized to the actual PLTE entry count (not padded
	 *     to 256 entries).
	 * EVE_RESOURCE_FLAG_PALETTE_AFTER_DATA stays defined for future hardware
	 * that uses a palette-after layout, but no current chip sets it. */
	uint32_t paletteEntryBytes = (chipId >= EVE_BT820) ? 4u : 2u;
	/* Clean baseline so any field not touched below (e.g., _Padding) is
	 * predictable; PaletteSize is set explicitly below for both indexed
	 * and non-indexed PNGs. */
	memset(info, 0, sizeof(*info));
	info->Type = EVE_RESOURCE_PNG;
	info->Channels = channels;
	info->BitDepth = bd;
	info->Flags = (uint8_t)((hasAlpha ? EVE_RESOURCE_FLAG_HASALPHA : 0)
	    | (isIndexed ? EVE_RESOURCE_FLAG_INDEXED : 0));
	info->Width = w;
	info->Height = h;
	/* Conservative default: worst-case palette is N=256 entries times the
	 * chip-specific entry byte count. The PHASE_PNG_CHUNK_* scan refines
	 * this to the actual PLTE length once it locates the chunk. */
	info->PaletteSize = isIndexed ? 256u * paletteEntryBytes : 0u;

	/* Format mapping with OPT_TRUECOLOR (BT820+):
	 *   ct=0 (gray)       -> L8            (1 bpp)
	 *   ct=2 (rgb)        -> RGB8          (3 bpp)
	 *   ct=3 (indexed)    -> PALETTEDARGB8 (1 bpp + 256*4 palette)
	 *   ct=4 (gray+alpha) -> LA8           (2 bpp)
	 *   ct=6 (rgba)       -> ARGB8         (4 bpp)
	 * Without OPT_TRUECOLOR (or pre-BT820): RGB565 / ARGB4 per docs.
	 * The truecolor mapping exists on BT820+ only; on hardcoded pre-BT820
	 * targets the branch (and its format macros) does not exist. */
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	bool truecolor = (options & OPT_TRUECOLOR) && (chipId >= EVE_BT820);
	if (truecolor)
	{
		if (isIndexed)
		{
			/* BT820+ only branch (truecolor gate above already enforces
			 * chipId >= EVE_BT820). PALETTEDARGB8: palette BEFORE indices. */
			info->Format = PALETTEDARGB8;
			info->Stride = w;
			info->Size = info->Stride * h + 256u * 4u; /* indices + 256-entry ARGB8 palette */
		}
		else if (ct == 4)        /* grayscale + alpha */
		{
			info->Format = LA8;
			info->Stride = w * 2;
			info->Size = info->Stride * h;
		}
		else if (ct == 6)        /* RGBA */
		{
			info->Format = ARGB8;
			info->Stride = w * 4;
			info->Size = info->Stride * h;
		}
		else if (ct == 0)        /* grayscale */
		{
			info->Format = L8;
			info->Stride = w;
			info->Size = info->Stride * h;
		}
		else                     /* ct == 2: RGB no alpha */
		{
			info->Format = RGB8;
			info->Stride = w * 3;
			info->Size = info->Stride * h;
		}
	}
	else
#endif
	{
		/* Default-decode mapping:
		 *   BT820+:  ct=0 -> L8, ct=2 -> RGB565, ct=3 -> PALETTEDARGB8,
		 *            ct=4 -> LA8, ct=6 -> ARGB4. Chip preserves the source's
		 *            color model (grayscale stays gray, indexed stays paletted).
		 *   FT810..BT817: ct=3 -> PALETTED565 (fmt=14, 2-byte palette entries).
		 *            ct=4 is unsupported on this generation (HW-loadable gate
		 *            clears the flag).
		 *
		 * ct=3 default-decode predicts PALETTED565 here; the chunk scan
		 * (PHASE_PNG_CHUNK_TYPE) may revise it to PALETTED4444 (fmt=15) if a
		 * tRNS chunk is present — the EVE3/EVE4 loader uses the alpha-bearing
		 * paletted format when tRNS adds per-entry alpha. HASALPHA is set
		 * there too. */
		if (isIndexed)
		{
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
			if (chipId >= EVE_BT820)
			{
				info->Format = PALETTEDARGB8;
				info->Stride = w;
				info->Size = info->Stride * h + 256u * 4u; /* worst-case 256-entry ARGB8 palette */
			}
			else
#endif
#if EVE_SUPPORT_CHIPID_FROM(EVE_FT810)
			{
				info->Format = PALETTED565;
				info->Stride = w;
				info->Size = info->Stride * h + 256u * 2u; /* worst-case 256-entry RGB565 palette */
			}
#else
			{
				/* FT800: no PNG decoder and no paletted-565 formats; the
				 * zeroed prediction stands and hw-loadable stays clear. */
			}
#endif
		}
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
		else if (ct == 4)        /* grayscale + alpha (LA8 decode is BT820+ only) */
		{
			info->Format = LA8;
			info->Stride = w * 2;
			info->Size = info->Stride * h;
		}
#endif
		else if (ct == 0)        /* grayscale */
		{
			info->Format = L8;
			info->Stride = w;
			info->Size = info->Stride * h;
		}
		else if (ct == 6)        /* RGBA */
		{
			info->Format = ARGB4;
			info->Stride = w * 2;
			info->Size = info->Stride * h;
		}
		else                     /* ct == 2: RGB no alpha */
		{
			info->Format = RGB565;
			info->Stride = w * 2;
			info->Size = info->Stride * h;
		}
	}

	/* HARDWARE_LOADABLE: the EVE PNG decoder (FT81x+) accepts only 8-bit
	 * sample depth. Sub-byte depths (1/2/4) and 16-bit depths fault the
	 * coprocessor ("unsupported PNG in cmd_loadimage()"). This applies to
	 * every color_type — ct=3 indexed and gray/RGB/alpha variants all need
	 * bd=8.
	 *
	 * Additional constraint: PNG ct=4 (grayscale + alpha) decode is BT820+
	 * only. EVE3/EVE4 firmware faults on ct=4 even with bd=8 — it has L8 and
	 * RGB565/ARGB4 paths but no native LA8 pipeline. */
	if (chipId >= EVE_FT810 && bd == 8 && (ct != 4 || chipId >= EVE_BT820))
		info->Flags |= EVE_RESOURCE_FLAG_HARDWARE_LOADABLE;
}

static void fillAvi(EVE_ResourceInfo *info, EVE_CHIPID_T chipId, uint32_t w, uint32_t h)
{
	/* AVI playback in ESD decodes the first frame to RGB565 (see
	 * Esd_LoadVideoFrameFrom* in esd_core/Esd_BitmapInfo.c). */
	memset(info, 0, sizeof(*info));
	info->Type = EVE_RESOURCE_AVI;
	info->Channels = 3;
	info->Width = w;
	info->Height = h;
	info->Format = RGB565;
	info->Stride = w * 2;
	info->Size = info->Stride * h;
	/* CMD_VIDEOFRAME / CMD_PLAYVIDEO are FT81x+. */
	if (chipId >= EVE_FT810)
		info->Flags |= EVE_RESOURCE_FLAG_HARDWARE_LOADABLE;
}

static void fillReloc(EVE_ResourceInfo *info, EVE_CHIPID_T chipId, uint32_t assetSize)
{
	memset(info, 0, sizeof(*info));
	info->Type = EVE_RESOURCE_RELOC;
	/* CMD_LOADASSET advances the allocation pointer to the next 32-byte
	 * boundary after the inflated payload. */
	info->Size = (assetSize + 31u) & ~31u;
	/* CMD_LOADASSET is BT820+. */
	if (chipId >= EVE_BT820)
		info->Flags |= EVE_RESOURCE_FLAG_HARDWARE_LOADABLE;
}

EVE_EXTRAS_EXPORT void EVE_initProbe(EVE_ResourceProbe *probe)
{
	if (!probe)
		return;
	probe->Type = EVE_RESOURCE_UNKNOWN;
	probe->Phase = PHASE_INIT;
	probe->Pending = 0;
	probe->Position = 0;
	probe->BufLen = 0;
	probe->SubState = 0;
}

/* PNG sub-state bits stashed in probe->SubState during the chunk scan. */
#define PNG_SUB_PLTE_SEEN  (1u << 0)

EVE_EXTRAS_EXPORT int EVE_probeResource(EVE_ResourceProbe *probe,
    EVE_CHIPID_T chipId, const uint8_t *data, uint32_t size,
    uint32_t options, EVE_ResourceInfo *info)
{
	uint32_t i = 0;

	if (!probe || !info)
		return -1;
	if (probe->Phase == PHASE_FAIL)
		return -1;
	if (probe->Phase == PHASE_DONE)
		return 1;
	if (size == 0)
		return 0;

	for (;;)
	{
		switch (probe->Phase)
		{

		case PHASE_INIT: {
			uint8_t b = data[i++];
			++probe->Position;
			probe->Buf[0] = b;
			probe->BufLen = 1;
			if (b == 0xFF)
			{
				probe->Phase = PHASE_DETECT_2;
			}
			else if (b == 0x89 || b == 'R' || b == 0x44)
			{
				probe->Phase = PHASE_DETECT_4;
			}
			else
			{
				probe->Phase = PHASE_FAIL;
				return -1;
			}
			break;
		}

		case PHASE_DETECT_2: {
			/* Second byte after a leading 0xFF. JPEG SOI is FF D8. */
			uint8_t b = data[i++];
			++probe->Position;
			if (b != 0xD8)
			{
				probe->Phase = PHASE_FAIL;
				return -1;
			}
			probe->Type = EVE_RESOURCE_JPEG;
			probe->Phase = PHASE_JPEG_FIND_FF;
			probe->BufLen = 0;
			break;
		}

		case PHASE_DETECT_4: {
			while (i < size && probe->BufLen < 4)
			{
				probe->Buf[probe->BufLen++] = data[i++];
				++probe->Position;
			}
			if (probe->BufLen < 4)
				return 0;

			if (probe->Buf[0] == 0x89 && probe->Buf[1] == 0x50
			    && probe->Buf[2] == 0x4E && probe->Buf[3] == 0x47)
			{
				/* PNG. Skip the remaining 4 bytes of the 8-byte signature plus
				 * the 4-byte IHDR length and the 4-byte "IHDR" type. Don't
				 * validate "IHDR" — the 8-byte PNG signature is uniquely
				 * identifying and IHDR-as-first-chunk is mandated by the spec. */
				probe->Type = EVE_RESOURCE_PNG;
				probe->Phase = PHASE_PNG_SKIP;
				probe->Pending = 12;
				probe->BufLen = 0;
			}
			else if (probe->Buf[0] == 'R' && probe->Buf[1] == 'I'
			    && probe->Buf[2] == 'F' && probe->Buf[3] == 'F')
			{
				probe->Type = EVE_RESOURCE_AVI;
				probe->Phase = PHASE_AVI_LEAD;
				probe->Pending = 60; /* 64 - 4: stream from file offset 4 to 63 inclusive */
				probe->BufLen = 0;
			}
			else if (probe->Buf[0] == 0x44 && probe->Buf[1] == 0xAA
			    && probe->Buf[2] == 0x00 && probe->Buf[3] == 0x01)
			{
				probe->Type = EVE_RESOURCE_RELOC;
				probe->Phase = PHASE_RELOC_SIZE;
				probe->BufLen = 0;
			}
			else
			{
				probe->Phase = PHASE_FAIL;
				return -1;
			}
			break;
		}

		case PHASE_JPEG_FIND_FF: {
			while (i < size && data[i] != 0xFF)
			{
				++i;
				++probe->Position;
			}
			if (i >= size)
				return 0;
			++i; /* consume the 0xFF */
			++probe->Position;
			probe->Phase = PHASE_JPEG_MARKER;
			break;
		}

		case PHASE_JPEG_MARKER: {
			uint8_t m = data[i++];
			++probe->Position;
			if (m == 0xFF)
			{
				/* Fill byte; stay in marker phase. */
				break;
			}
			if (m == 0x00)
			{
				/* Stuffed byte in entropy data, unexpected at marker scan; restart scan. */
				probe->Phase = PHASE_JPEG_FIND_FF;
				break;
			}
			if (JPEG_IS_SOS(m) || m == 0xD9)
			{
				/* SOS reached before SOF, or EOI: dimensions never appeared. */
				probe->Phase = PHASE_FAIL;
				return -1;
			}
			if (JPEG_IS_STANDALONE(m))
			{
				/* RST or TEM: no length, no body. */
				probe->Phase = PHASE_JPEG_FIND_FF;
				break;
			}
			if (JPEG_IS_SOF(m))
			{
				probe->Buf[0] = JPEG_FLAG_SOF;
				/* SOF marker byte (0xC0..0xCF excluding C4/C8/CC) stashed
				 * in SubState; the SOF body parse below writes Buf[0..8]. */
				probe->SubState = m;
			}
			else
			{
				probe->Buf[0] = 0;
			}
			probe->Phase = PHASE_JPEG_LEN_HI;
			break;
		}

		case PHASE_JPEG_LEN_HI: {
			probe->Pending = (uint16_t)data[i++] << 8;
			++probe->Position;
			probe->Phase = PHASE_JPEG_LEN_LO;
			break;
		}

		case PHASE_JPEG_LEN_LO: {
			probe->Pending = (uint16_t)(probe->Pending | data[i++]);
			++probe->Position;
			if (probe->Pending < 2)
			{
				/* Length field includes its own 2 bytes; less than 2 is invalid. */
				probe->Phase = PHASE_FAIL;
				return -1;
			}
			probe->Pending = (uint16_t)(probe->Pending - 2);

			if (probe->Buf[0] == JPEG_FLAG_SOF)
			{
				if (probe->Pending < 6)
				{
					probe->Phase = PHASE_FAIL;
					return -1;
				}
				probe->BufLen = 0;
				probe->Phase = PHASE_JPEG_SOF;
			}
			else
			{
				probe->Phase = PHASE_JPEG_SKIP;
			}
			break;
		}

		case PHASE_JPEG_SKIP: {
			uint32_t avail = size - i;
			uint32_t skip = avail < probe->Pending ? avail : probe->Pending;
			i += skip;
			probe->Position += skip;
			probe->Pending = (uint16_t)(probe->Pending - skip);
			if (probe->Pending == 0)
				probe->Phase = PHASE_JPEG_FIND_FF;
			else
				return 0;
			break;
		}

		case PHASE_JPEG_SOF: {
			/* SOF body: precision(1) + height(2 BE) + width(2 BE) + Nf(1)
			 * + per-component triplets [C_i(1) + H_i/V_i(1) + Tq_i(1)].
			 * Two-stage read: basic 6 bytes for precision/dimensions/Nf,
			 * then 3 more bytes for the Y component when Nf in {1,2,3}
			 * (H_1/V_1 at Buf[7]). SOF marker is in probe->SubState. */
			while (i < size && probe->BufLen < 6)
			{
				probe->Buf[probe->BufLen++] = data[i++];
				++probe->Position;
			}
			if (probe->BufLen < 6)
				return 0;
			{
				uint8_t nf = probe->Buf[5];
				uint8_t target = (nf >= 1 && nf <= 3) ? 9u : 6u;
				while (i < size && probe->BufLen < target)
				{
					probe->Buf[probe->BufLen++] = data[i++];
					++probe->Position;
				}
				if (probe->BufLen < target)
					return 0;
				uint8_t precision = probe->Buf[0];
				uint32_t h = ((uint32_t)probe->Buf[1] << 8) | probe->Buf[2];
				uint32_t w = ((uint32_t)probe->Buf[3] << 8) | probe->Buf[4];
				uint8_t sofMarker = probe->SubState;
				uint8_t hvY = (target >= 9u) ? probe->Buf[7] : 0u;
				if (w == 0 || h == 0)
				{
					probe->Phase = PHASE_FAIL;
					return -1;
				}
				fillJpeg(info, chipId, w, h, nf, precision, sofMarker, hvY, options);
				probe->Phase = PHASE_DONE;
				return 1;
			}
		}

		case PHASE_PNG_SKIP: {
			uint32_t avail = size - i;
			uint32_t skip = avail < probe->Pending ? avail : probe->Pending;
			i += skip;
			probe->Position += skip;
			probe->Pending = (uint16_t)(probe->Pending - skip);
			if (probe->Pending == 0)
			{
				probe->Phase = PHASE_PNG_IHDR;
				probe->BufLen = 0;
			}
			else
			{
				return 0;
			}
			break;
		}

		case PHASE_PNG_IHDR: {
			while (i < size && probe->BufLen < 10)
			{
				probe->Buf[probe->BufLen++] = data[i++];
				++probe->Position;
			}
			if (probe->BufLen < 10)
				return 0;
			{
				uint32_t w = rd32be(&probe->Buf[0]);
				uint32_t h = rd32be(&probe->Buf[4]);
				uint8_t bd = probe->Buf[8];
				uint8_t ct = probe->Buf[9];
				if (w == 0 || h == 0)
				{
					probe->Phase = PHASE_FAIL;
					return -1;
				}
				fillPng(info, chipId, w, h, bd, ct, options);
				/* Non-indexed PNGs: done. Indexed (ct=3) PNGs need the
				 * PLTE chunk's length to report PaletteSize accurately;
				 * proceed to the chunk scan instead of returning.
				 * w, h, bd, ct stay parked in Buf[0..9] for the post-PLTE
				 * Size update. */
				if (ct != 3)
				{
					probe->Phase = PHASE_DONE;
					return 1;
				}
				/* Skip the remaining 3 bytes of IHDR body
				 * (compression/filter/interlace) + 4-byte CRC = 7 bytes. */
				probe->Pending = 7;
				probe->Phase = PHASE_PNG_POST_IHDR;
				break;
			}
		}

		case PHASE_PNG_POST_IHDR: {
			uint32_t avail = size - i;
			uint32_t skip = avail < probe->Pending ? avail : probe->Pending;
			i += skip;
			probe->Position += skip;
			probe->Pending = (uint16_t)(probe->Pending - skip);
			if (probe->Pending == 0)
			{
				probe->Phase = PHASE_PNG_CHUNK_LEN;
				probe->BufLen = 0;
			}
			else
			{
				return 0;
			}
			break;
		}

		case PHASE_PNG_CHUNK_LEN: {
			/* Accumulate 4 length bytes into Buf[10..13] (Buf[0..9] still
			 * holds the parsed IHDR fields). */
			while (i < size && probe->BufLen < 4)
			{
				probe->Buf[10 + probe->BufLen++] = data[i++];
				++probe->Position;
			}
			if (probe->BufLen < 4)
				return 0;
			{
				uint32_t len32 = ((uint32_t)probe->Buf[10] << 24)
				    | ((uint32_t)probe->Buf[11] << 16)
				    | ((uint32_t)probe->Buf[12] << 8)
				    | probe->Buf[13];
				/* PNG chunk length is uint32_t per spec. Pending is uint32_t
				 * so any spec-conforming chunk fits; the +4 CRC add later can't
				 * overflow because PNG lengths are bounded at 2^31-1. */
				probe->Pending = len32;
				probe->Phase = PHASE_PNG_CHUNK_TYPE;
				probe->BufLen = 0;
			}
			break;
		}

		case PHASE_PNG_CHUNK_TYPE: {
			while (i < size && probe->BufLen < 4)
			{
				probe->Buf[10 + probe->BufLen++] = data[i++];
				++probe->Position;
			}
			if (probe->BufLen < 4)
				return 0;
			{
				bool isPLTE = probe->Buf[10] == 'P' && probe->Buf[11] == 'L'
				    && probe->Buf[12] == 'T' && probe->Buf[13] == 'E';
				bool isTRNS = probe->Buf[10] == 't' && probe->Buf[11] == 'R'
				    && probe->Buf[12] == 'N' && probe->Buf[13] == 'S';
				bool isIDAT = probe->Buf[10] == 'I' && probe->Buf[11] == 'D'
				    && probe->Buf[12] == 'A' && probe->Buf[13] == 'T';
				bool isIEND = probe->Buf[10] == 'I' && probe->Buf[11] == 'E'
				    && probe->Buf[12] == 'N' && probe->Buf[13] == 'D';
				bool plteSeen = (probe->SubState & PNG_SUB_PLTE_SEEN) != 0;
				if (isPLTE)
				{
					if (plteSeen)
					{
						/* PNG spec: PLTE may appear at most once. */
						probe->Phase = PHASE_FAIL;
						return -1;
					}
					/* PNG PLTE entries are 3 bytes (RGB). The chip rewrites
					 * each entry into its on-chip palette format:
					 *   BT820+ PALETTEDARGB8: 4 bytes per entry (ARGB8)
					 *   FT810..BT817 PALETTED565 / PALETTED4444: 2 bytes per entry
					 * Palette is front on current chips (see fillPng). */
					uint32_t pngPaletteBytes = probe->Pending;
					uint32_t entries = pngPaletteBytes / 3u;
					uint32_t entryBytes = (chipId >= EVE_BT820) ? 4u : 2u;
					uint32_t evePaletteBytes = entries * entryBytes;
					/* BT820 CMD_LOADIMAGE rounds the palette region up to a
					 * 32-byte boundary (= 8 ARGB entries) before placing the
					 * bitmap, so PaletteSize includes that padding: consumers
					 * add PaletteSize to the load base to find the bitmap, and
					 * without the rounding they land in the padding gap (host
					 * RAM_G planning and the EVE5 canvas direct-image bypass
					 * both depend on this). CMD_QUERYIMAGE reports the
					 * un-rounded PLTE x entryBytes value, so it can't be
					 * cross-checked against this directly. Applied for BT820+
					 * only; the pre-BT820 PALETTED565/PALETTED4444 path has
					 * 2-byte entries and unconfirmed alignment behavior, so it
					 * is left un-rounded. */
					if (chipId >= EVE_BT820)
						evePaletteBytes = (evePaletteBytes + 31u) & ~31u;
					uint32_t h = rd32be(&probe->Buf[4]);
					info->PaletteSize = evePaletteBytes;
					info->Size = info->Stride * h + evePaletteBytes;
					probe->SubState |= PNG_SUB_PLTE_SEEN;
					/* Keep scanning past PLTE to look for a tRNS chunk. tRNS in
					 * an indexed PNG switches the EVE3/EVE4 loader from
					 * PALETTED565 (no alpha) to PALETTED4444 (per-entry alpha),
					 * and on every chip sets the decoded output's alpha flag.
					 * tRNS must appear after PLTE and before IDAT per PNG spec
					 * (11.3), so it is the next meaningful chunk if present. */
					probe->Pending += 4u; /* PLTE body + CRC */
					probe->Phase = PHASE_PNG_CHUNK_BODY;
					break;
				}
				if (isTRNS && plteSeen)
				{
					/* tRNS for an indexed PNG = per-palette-entry alpha. The
					 * EVE3/EVE4 loader switches from PALETTED565 (fmt=14, RGB-
					 * only palette) to PALETTED4444 (fmt=15, ARGB palette).
					 * BT820 always decodes indexed to PALETTEDARGB8 (fmt=21),
					 * so the format itself does not change there — only the
					 * HASALPHA flag does. */
#if EVE_SUPPORT_CHIPID_RANGE(EVE_FT810, EVE_BT820)
					if (chipId >= EVE_FT810 && chipId < EVE_BT820)
						info->Format = PALETTED4444;
#endif
					info->Flags |= EVE_RESOURCE_FLAG_HASALPHA;
					probe->Phase = PHASE_DONE;
					return 1;
				}
				if (isIDAT || isIEND)
				{
					if (!plteSeen)
					{
						/* Indexed PNG without a PLTE chunk before IDAT —
						 * malformed per the PNG spec. */
						probe->Phase = PHASE_FAIL;
						return -1;
					}
					/* PLTE seen, no tRNS encountered before IDAT/IEND —
					 * format stays as initialized (PALETTED565 / PALETTEDARGB8). */
					probe->Phase = PHASE_DONE;
					return 1;
				}
				/* Other chunk: skip its body + 4-byte CRC. */
				probe->Pending += 4u;
				probe->Phase = PHASE_PNG_CHUNK_BODY;
			}
			break;
		}

		case PHASE_PNG_CHUNK_BODY: {
			uint32_t avail = size - i;
			uint32_t skip = avail < probe->Pending ? avail : probe->Pending;
			i += skip;
			probe->Position += skip;
			probe->Pending -= skip;
			if (probe->Pending == 0)
			{
				probe->Phase = PHASE_PNG_CHUNK_LEN;
				probe->BufLen = 0;
			}
			else
			{
				return 0;
			}
			break;
		}

		case PHASE_AVI_LEAD: {
			while (i < size && probe->Pending > 0)
			{
				uint32_t fileOff = (uint32_t)(64u - probe->Pending);
				uint8_t exp = avi_expected(fileOff);
				if (exp != 0 && data[i] != exp)
				{
					probe->Phase = PHASE_FAIL;
					return -1;
				}
				++i;
				++probe->Position;
				probe->Pending = (uint16_t)(probe->Pending - 1);
			}
			if (probe->Pending > 0)
				return 0;
			probe->Phase = PHASE_AVI_DIMS;
			probe->BufLen = 0;
			break;
		}

		case PHASE_AVI_DIMS: {
			while (i < size && probe->BufLen < 8)
			{
				probe->Buf[probe->BufLen++] = data[i++];
				++probe->Position;
			}
			if (probe->BufLen < 8)
				return 0;
			{
				uint32_t w = rd32le(&probe->Buf[0]);
				uint32_t h = rd32le(&probe->Buf[4]);
				if (w == 0 || h == 0)
				{
					probe->Phase = PHASE_FAIL;
					return -1;
				}
				fillAvi(info, chipId, w, h);
				probe->Phase = PHASE_DONE;
				return 1;
			}
		}

		case PHASE_RELOC_SIZE: {
			while (i < size && probe->BufLen < 4)
			{
				probe->Buf[probe->BufLen++] = data[i++];
				++probe->Position;
			}
			if (probe->BufLen < 4)
				return 0;
			fillReloc(info, chipId, rd32le(probe->Buf));
			probe->Phase = PHASE_DONE;
			return 1;
		}

		default:
			/* Unreachable; treat as failure. */
			probe->Phase = PHASE_FAIL;
			return -1;
		}

		if (i >= size)
			return 0;
	}
}

/* end of file */
