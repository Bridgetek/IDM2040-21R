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


#include "Esd_BitmapInfo.h"
#include "Esd_Context.h"

#include "Esd_GpuAlloc.h"

#include <string.h>

/* Sidecar-less PNG/JPEG sizing: the resource query API does a software probe
 * on the file's leading bytes and predicts the decoded Width/Height/Stride/
 * Format/Size that CMD_LOADIMAGE will produce, so we can allocate exactly. */
#include "EVE_ResourceQuery.h"

#ifndef NDEBUG
#define ESD_BITMAPINFO_DEBUG
#endif

/* Dev-only: allow bare PNG/JPEG (no .esdm sidecar) via worst-case allocation +
 * compact relocate. Worst case is hundreds of MB; production must ship sidecars. */
// #define ESD_BITMAPINFO_WORST_CASE_DECODE

extern ESD_CORE_EXPORT EVE_HalContext *Esd_Host;
extern ESD_CORE_EXPORT Esd_GpuAlloc *Esd_GAlloc;


/*

Bitmap metadata format (little-endian):

0 int32_t width; // Width in pixels
4 int32_t height; // Height in pixels
8 int32_t stride; // Stride of the bitmap data
12 uint32_t format; // Format of the bitmap data
16 uint16_t paletteSize; // Uncompressed size of the palette file
18 uint8_t paletteFileExt[10]; // Filename suffix of the palette (Paletted)
28 uint8_t addtlResExt[12]; // Filename suffix of the additional bitmap info resource (DXT1)
40 uint16_t cells; // Number of cells usable by the user
42 uint16_t swizzle; // Swizzle, same format as BITMAP_SWIZZLE, plus one bit to enable the option

esdSignature must match "BMP"
version must be 1
size must match ESD_METADATA_END

*/

/* Offsets moved to Esd_BitmapInfo.h (ESD_METADATA_BITMAP_*) so the dynamic
 * resource loader (Esd_ResourceVariant) can read paletteFileExt / addtlResExt. */
#define ESD_METADATA_WIDTH ESD_METADATA_BITMAP_WIDTH
#define ESD_METADATA_HEIGHT ESD_METADATA_BITMAP_HEIGHT
#define ESD_METADATA_STRIDE ESD_METADATA_BITMAP_STRIDE
#define ESD_METADATA_FORMAT ESD_METADATA_BITMAP_FORMAT
#define ESD_METADATA_PALETTESIZE ESD_METADATA_BITMAP_PALETTESIZE
#define ESD_METADATA_PALETTEFILEEXT ESD_METADATA_BITMAP_PALETTEFILEEXT
#define ESD_METADATA_PALETTEFILEEXT_MAX ESD_METADATA_BITMAP_PALETTEFILEEXT_MAX
#define ESD_METADATA_ADDTLRESEXT ESD_METADATA_BITMAP_ADDTLRESEXT
#define ESD_METADATA_ADDTLRESEXT_MAX ESD_METADATA_BITMAP_ADDTLRESEXT_MAX
#define ESD_METADATA_CELLS ESD_METADATA_BITMAP_CELLS
#define ESD_METADATA_SWIZZLE ESD_METADATA_BITMAP_SWIZZLE
#define ESD_METADATA_END ESD_METADATA_BITMAP_END

/* Format-support gate (see header). Greater-than comparisons against the
 * generation thresholds, plus a handful of special cases for reserved gaps,
 * EVE2's dropped PALETTED, and EVE5's dropped TEXT8X8 / TEXTVGA. Refer to the
 * BridgeTek "Bitmap formats" matrix in the chip programmer's guide.
 *
 * Each generation-specific check is wrapped in the matching compile-time gate
 * (EVE_SUPPORT_CHIPID_FROM/TO/RANGE) so single-target builds compile out
 * unreachable branches and stay clean against format macros that aren't
 * declared at lower generation levels (notably GLFORMAT). */
ESD_CORE_EXPORT bool Esd_BitmapInfo_IsFormatSupported(uint32_t format)
{
	EVE_HalContext *phost = Esd_GetHost();
	(void)phost;

	if (format == DXT1_L1_RGB565 || format == DXT1_L1_PALETTED565)
		format = L1;
#if EVE_SUPPORT_CHIPID_FROM(EVE_FT810)
	/* L2 (and with it the DXT1_L2 variants) arrived with FT810; the L2
	macro is not declared on FT800-only builds, where these formats fall
	through as unsupported. */
	else if (format == DXT1_L2_RGB565 || format == DXT1_L2_PALETTED565)
		format = L2;
#endif
	else if (format == JPEG || format == PNG || format == AVI)
		format = RGB565;

	/* GLFORMAT (31) and the ASTC OpenGL codes (0x93B0..0x93BF, set when an
	 * ASTC bitmap is loaded from RAW data): BT815+. The macro itself may not
	 * be declared on pre-BT815 builds, so the whole check sits inside the
	 * compile-time gate. ESD_IS_FORMAT_ASTC handles the range test on the
	 * COMPRESSED_RGBA_ASTC_*_KHR codes that ESD stores in Format directly. */
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT815)
	if (format == GLFORMAT || ESD_IS_FORMAT_ASTC(format))
		return (EVE_CHIPID >= EVE_BT815);
#endif

	/* Reserved gaps that hold on every chip with the standard format range. */
	if (format == 12 || format == 13)
		return false;

	/* Anything above BARGRAPH (11) is FT810+ (EVE2 added 14..17). */
#if EVE_SUPPORT_CHIPID_TO(EVE_FT810)
	if (format > BARGRAPH && EVE_CHIPID < EVE_FT810)
		return false;
#endif
	/* Anything above L2 (17) is BT820+; pre-BT820 max is L2, so this also
	 * catches the BT820 reserved gap (18) on those chips. Below FT810 the
	 * format > BARGRAPH check above already rejects, and the L2 macro is
	 * not declared on FT800-only builds. */
#if EVE_SUPPORT_CHIPID_RANGE(EVE_FT810, EVE_BT820)
	if (format > L2 && EVE_CHIPID < EVE_BT820)
		return false;
#endif
	/* BT820 upper bound (max is YCBCR = 28) and BT820-only reserved gap (18). */
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if ((format > 28 || format == 18) && EVE_CHIPID >= EVE_BT820)
		return false;
#endif
	/* EVE2 dropped PALETTED (EVE1 used a global palette; EVE3 brought it back). */
#if EVE_SUPPORT_CHIPID_RANGE(EVE_FT810, EVE_BT815)
	if (format == PALETTED && EVE_CHIPID >= EVE_FT810 && EVE_CHIPID < EVE_BT815)
		return false;
#endif
	/* EVE5 dropped TEXT8X8 / TEXTVGA. */
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if ((format == TEXT8X8 || format == TEXTVGA) && EVE_CHIPID >= EVE_BT820)
		return false;
#endif

	return true;
}

static bool Esd_LoadFromFile_ex(uint32_t *imageFormat, bool deflate, uint32_t dst, const char *file, uint32_t options)
{
	/* Route the decoder paths through the loader media fifo (OPT_MEDIAFIFO) so
	 * malformed/malicious assets can't smuggle coprocessor commands past the
	 * decoder's end-of-stream. RAW writes RAM_G directly, no decoder, no need. */
	uint32_t opts = Esd_Loader_setupMediaFifo(options);
	return imageFormat
	    ? EVE_Util_loadImageFile_ex(Esd_Host, dst, file, imageFormat, opts)
	    : (deflate
	            ? EVE_Util_loadInflateFile_ex(Esd_Host, dst, file, opts & ~OPT_NODL) /* OPT_NODL is image-only */
	            : EVE_Util_loadRawFile(Esd_Host, dst, file));
}

static bool Esd_LoadFromFile(uint32_t *imageFormat, bool deflate, uint32_t dst, const char *file)
{
	return Esd_LoadFromFile_ex(imageFormat, deflate, dst, file, OPT_NODL);
}

static bool Esd_LoadFromProgMem(uint32_t *imageFormat, bool deflate, uint32_t dst, eve_progmem_const uint8_t *data, uint32_t size, uint32_t options)
{
	uint32_t opts = Esd_Loader_setupMediaFifo(options);
	if (imageFormat)
		return EVE_CoCmd_loadImage_progMem_ex(Esd_Host, dst, data, size, imageFormat, opts | OPT_NODL);
	if (deflate)
		return EVE_CoCmd_inflate_progMem_ex(Esd_Host, dst, data, size, opts & ~OPT_NODL);
	EVE_Hal_wrProgMem(Esd_Host, dst, data, size);
	return true;
}



ESD_CORE_EXPORT void Esd_UnloadBitmap(Esd_BitmapInfo *bitmapInfo)
{
	// Forces to drop any cached address (LFS)
}

ESD_CORE_EXPORT bool Esd_LoadBitmapMetadata(Esd_BitmapInfo *bitmapInfo, uint8_t *metadata)
{
	if (metadata && metadata[ESD_METADATA_SIGNATURE])
	{
		uint32_t esdSignature = ESD_RD32_LE(metadata, ESD_METADATA_SIGNATURE);
		if (esdSignature != ESD_RESOURCE_BMP)
		{
#ifdef ESD_BITMAPINFO_DEBUG
			eve_printf_debug("Bitmap has an invalid metadata signature (0x%x)\n", (int)esdSignature);
#endif
			return false;
		}

		// Update compression and extracted size from metadata
		uint8_t compression = metadata[ESD_METADATA_COMPRESSION];
		ESD_METADATA_SET(uint8_t, bitmapInfo, Compressed, compression, bitmapInfo->File);
		ESD_METADATA_SET(int32_t, bitmapInfo, Size, ESD_RD32I_LE(metadata, ESD_METADATA_RAWSIZE), bitmapInfo->File);

		// Update bitmap specific options from metadata
		ESD_METADATA_SET(int32_t, bitmapInfo, Width, ESD_RD32I_LE(metadata, ESD_METADATA_WIDTH), bitmapInfo->File);
		ESD_METADATA_SET(int32_t, bitmapInfo, Height, ESD_RD32I_LE(metadata, ESD_METADATA_HEIGHT), bitmapInfo->File);
		ESD_METADATA_SET(int32_t, bitmapInfo, Stride, ESD_RD32I_LE(metadata, ESD_METADATA_STRIDE), bitmapInfo->File);
		ESD_METADATA_SET_EX(uint32_t, bitmapInfo, Format, ESD_RD32_LE(metadata, ESD_METADATA_FORMAT), bitmapInfo->File, bitmapInfo->Video = false);
		ESD_METADATA_SET(int16_t, bitmapInfo, Cells, ESD_RD16_LE(metadata, ESD_METADATA_CELLS), bitmapInfo->File);

#ifdef ESD_BITMAPINFO_DEBUG
		// eve_printf_debug("Bitmap info metadata reloaded\n");
#endif
	}

	// Okay if not loaded or if signature didn't fail
	return true;
}

#ifdef ESD_LITTLEFS_FLASH
ESD_CORE_EXPORT void Esd_BitmapInfo_LoadFlashAddressEx(Esd_BitmapInfo *bitmapInfo, uint8_t *metadata)
{
	Esd_LittleFs_LoadFlashAddress(&bitmapInfo->FlashAddress, bitmapInfo->File, metadata);
	Esd_LoadBitmapMetadata(bitmapInfo, metadata);
	Esd_LittleFs_LoadFlashAddress(&bitmapInfo->PaletteFlashAddress, bitmapInfo->PaletteFile, NULL);
}

ESD_CORE_EXPORT void Esd_BitmapInfo_LoadFlashAddress(Esd_BitmapInfo *bitmapInfo)
{
	uint8_t metadata[ESD_METADATA_MAX];
	metadata[ESD_METADATA_SIGNATURE] = '\0';
	Esd_BitmapInfo_LoadFlashAddressEx(bitmapInfo, metadata);
}
#endif

/* CMD-query reset hook: dispatches to Esd_ResetCoprocessor so ESD bookkeeping
 * (bitmap handles, SD attach) is restored alongside the bare HAL reset. */

/* Predict the decoded RAM_G footprint of a bare PNG/JPEG (no .esdm sidecar).
 * @p options forwards to the underlying probe so Size/Stride/Format reflect
 * the decode the caller intends (e.g. OPT_MONO to predict L8 instead of the
 * RGB565 default for a grayscale JPEG).
 * SD: tries the on-chip CMD path first, falls back to SW staging — if the SW
 * path runs the staging RAM_G buffer is handed back via @p outStagingHandle
 * for the caller to reuse as the load's MEDIAFIFO source. */
static bool queryCompressedBitmap(Esd_BitmapInfo *bitmapInfo, uint32_t options,
    EVE_GpuHandle *outStagingHandle, uint32_t *outStagingSize,
    EVE_ResourceInfo *info)
{
	EVE_HalContext *phost = Esd_GetHost();
	(void)phost;

	if (outStagingHandle) *outStagingHandle = GA_HANDLE_INVALID;
	if (outStagingSize)   *outStagingSize = 0;

	if (bitmapInfo->Type == ESD_RESOURCE_FILE)
		return EVE_queryResource_hostFs(phost, bitmapInfo->File, options, info);


	if (bitmapInfo->Type == ESD_RESOURCE_PROGMEM)
		return EVE_queryResource_progMem(phost, bitmapInfo->ProgMem,
		    bitmapInfo->StorageSize << 2, options, info);

	return false;
}

ESD_CORE_EXPORT uint32_t Esd_LoadBitmapEx(Esd_BitmapInfo *bitmapInfo, uint8_t *metadata)
{
	EVE_HalContext *phost = Esd_GetHost();
	int32_t flashAddr = FA_INVALID;
	uint32_t addr;
	(void)phost;

	if (metadata)
		metadata[ESD_METADATA_SIGNATURE] = '\0';

	if (!bitmapInfo)
	{
#ifdef ESD_BITMAPINFO_DEBUG
		eve_printf_debug("Bitmap info is NULL\n");
#endif
		return GA_INVALID;
	}

	// A previous load attempt for this bitmap faulted; don't retry it every frame
	if (bitmapInfo->CmdFault)
		return GA_INVALID;

	// SD source needs BT820+ coprocessor SD; skip before alloc / CMD_FS*.
	if (ESD_RESOURCE_IS_SD(bitmapInfo->Type) && !EVE_Hal_supportSdCard(phost))
		return GA_INVALID;

#ifdef ESD_COMPATIBILITY_FLASHPREFERRAM
	// Compatibility routine
	if (bitmapInfo->Flash)
	{
		if (bitmapInfo->PreferRam)
		{
			bitmapInfo->Type = ESD_RESOURCE_DIRECTFLASH;
			bitmapInfo->PreferRam = false;
		}
		else
		{
			bitmapInfo->Type = ESD_RESOURCE_FLASH;
		}
		bitmapInfo->Flash = false;
	}
#endif

	// If PreferRam is set, skip this and try to load to RAM_G first
	if (ESD_RESOURCE_IS_FLASH(bitmapInfo->Type))
	{
#ifdef ESD_BITMAPINFO_DEBUG
		eve_printf_debug("Flash storage not supported on this platform\n");
#endif
		return GA_INVALID;
	}

	// Get address of specified handle
	// eve_printf_debug("%i: %i\n", bitmapInfo->GpuHandle.Id, bitmapInfo->GpuHandle.Seq);
	addr = Esd_GpuAlloc_Get(Esd_GAlloc, bitmapInfo->GpuHandle);
	// eve_printf("Esd_LoadBitmapEx bitmapInfo->Type %d\n", bitmapInfo->Type);
	if (addr == GA_INVALID)
	{
		// Load bitmap Flash or RAM_G
		if (ESD_RESOURCE_IS_FLASH(bitmapInfo->Type))
		{
			flashAddr = Esd_LittleFs_LoadFlashAddress(&bitmapInfo->FlashAddress, bitmapInfo->File, metadata);
			if (flashAddr == FA_INVALID)
			{
				/* TODO: This could be a regular LittleFS file, load to RAM_G similar to SD */
			}
		}
		if (ESD_RESOURCE_IS_FLASH(bitmapInfo->Type) ? (flashAddr == FA_INVALID) : !bitmapInfo->File) // File is union with ProgMem
		{
#ifdef ESD_BITMAPINFO_DEBUG
			/*
			if (ESD_RESOURCE_IS_FLASH(bitmapInfo->Type))
			    eve_printf_debug("Bitmap flash address is not found, cannot auto-load\n");
			else if (bitmapInfo->Type == ESD_RESOURCE_PROGMEM)
			    eve_printf_debug("Bitmap info progmem is NULL, cannot auto-load\n");
			else
			    eve_printf_debug("Bitmap info file name is NULL, cannot auto-load\n");
			*/
#endif
			return GA_INVALID;
		}

		// Load metadata sidecar (host file, or EVE SD card via the coprocessor filesystem)
		if (metadata && (bitmapInfo->Type == ESD_RESOURCE_FILE || ESD_RESOURCE_IS_SD(bitmapInfo->Type)) && bitmapInfo->File)
		{
			// Generate metafile name
			size_t nameLen = strlen(bitmapInfo->File);
			if (nameLen + EVE_METADATA_FILE_EXT_LEN + 1 > 128)
				return GA_INVALID;
			char metaFile[128];
			strcpy_s(metaFile, sizeof(metaFile), bitmapInfo->File);
			strcpy_s(&metaFile[nameLen], sizeof(metaFile) - nameLen, EVE_METADATA_FILE_EXT);

			// Try to load (EVE SD via CMD_FSREAD staging, host file via host filesystem)
			if (ESD_RESOURCE_IS_SD(bitmapInfo->Type))
				Esd_Sd_ReadFile(phost, metadata, ESD_METADATA_MAX, metaFile);
			else
				EVE_Util_readFile(phost, metadata, ESD_METADATA_MAX, metaFile);
		}

#ifdef ESD_BITMAPINFO_DEBUG
#ifndef ESD_LITTLEFS_FLASH
		if (ESD_RESOURCE_IS_FLASH(bitmapInfo->Type))
			eve_printf_debug("[DEVELOPER] Loading flash addr %i\n", bitmapInfo->FlashAddress);
		else
#endif
		if (bitmapInfo->Type == ESD_RESOURCE_PROGMEM)
			eve_printf_debug("[DEVELOPER] Loading progmem\n");
		else
			eve_printf_debug("[DEVELOPER] Loading '%s'\n", bitmapInfo->File);
#endif

		// Load bitmap metadata
		Esd_LoadBitmapMetadata(bitmapInfo, metadata);

		if (!Esd_BitmapInfo_IsFormatSupported(bitmapInfo->Format))
		{
			eve_printf_debug("Bitmap format %u not supported on chipid 0x%x, skipping load\n",
			    (unsigned)bitmapInfo->Format, (unsigned)EVE_CHIPID);
			bitmapInfo->CmdFault = true; /* This would fault CMD_SETBITMAP, do not retry loading this bitmap */
			return GA_INVALID;
		}

		// Bare PNG/JPEG with no .esdm leaves Size == 0; the resource query
		// predicts an exact decoded footprint, falling back to worst-case
		// allocation only when the source isn't queryable.
		uint32_t allocSize = bitmapInfo->Size;
		/* Optionally populated by the SD SW-path query: file bytes already in
		 * RAM_G, reusable as the load's MEDIAFIFO source. */
		EVE_GpuHandle querySrcStagingHandle = GA_HANDLE_INVALID;
		uint32_t querySrcStagingSize = 0;
		/* CMD_LOADIMAGE option bits applied to the actual load when set by the
		 * probe stage (currently OPT_MONO for single-channel JPEG). */
		uint32_t imageOpts = 0;
		if (allocSize == 0 && (bitmapInfo->Format == PNG || bitmapInfo->Format == JPEG))
		{
			EVE_ResourceInfo qinfo;
			if (queryCompressedBitmap(bitmapInfo, 0, &querySrcStagingHandle, &querySrcStagingSize, &qinfo)
			    && qinfo.Size != 0
			    && (qinfo.Type == EVE_RESOURCE_PNG || qinfo.Type == EVE_RESOURCE_JPEG))
			{
				/* Single-channel JPEG: re-probe with OPT_MONO so Size/Stride
				 * reflect the L8 decode (half the RAM_G of default RGB565),
				 * and apply OPT_MONO at load. SD SW-path staging from the
				 * first probe is dropped first so the re-probe can re-stage
				 * cleanly. Falls back silently if the re-probe rejects. */
				if (qinfo.Type == EVE_RESOURCE_JPEG && qinfo.Channels == 1)
				{
					if (querySrcStagingHandle.Id != GA_HANDLE_INVALID.Id)
					{
						Esd_GpuAlloc_Free(Esd_GAlloc, querySrcStagingHandle);
						querySrcStagingHandle = GA_HANDLE_INVALID;
						querySrcStagingSize = 0;
					}
					EVE_ResourceInfo qinfoMono;
					if (queryCompressedBitmap(bitmapInfo, OPT_MONO, &querySrcStagingHandle, &querySrcStagingSize, &qinfoMono)
					    && qinfoMono.Size != 0
					    && (qinfoMono.Flags & EVE_RESOURCE_FLAG_HARDWARE_LOADABLE))
					{
						qinfo = qinfoMono;
						imageOpts = OPT_MONO;
					}
				}
				/* Indexed PNG: record the actual palette byte count so the
				 * bitmap-handle setup offsets BITMAP_SOURCE past the front-
				 * laid palette by the right amount. PaletteSize=0 falls back
				 * to a legacy 512-byte assumption and shifts sub-256-entry
				 * palettes (e.g. 80 px off for the 216-entry websafe).
				 * Sign carries the layout: positive = palette-FRONT (BT820
				 * PALETTEDARGB8 + EVE3 PALETTED565), negative = palette-AFTER
				 * (EVE4 PALETTED565 firmware), driven by FLAG_PALETTE_AFTER_DATA. */
				if (qinfo.Type == EVE_RESOURCE_PNG
				    && (qinfo.Flags & EVE_RESOURCE_FLAG_INDEXED)
				    && qinfo.PaletteSize != 0
				    && qinfo.PaletteSize <= (uint32_t)INT16_MAX)
				{
					int16_t paletteSize = (int16_t)qinfo.PaletteSize;
					if (qinfo.Flags & EVE_RESOURCE_FLAG_PALETTE_AFTER_DATA)
						paletteSize = (int16_t)-paletteSize;
					bitmapInfo->PaletteSize = paletteSize;
				}
				/* Chip would reject this asset (PNG bit-depth, ct=4 pre-BT820,
				 * progressive/CMYK/arithmetic JPEG, …). Skip + flag CmdFault. */
				if (!(qinfo.Flags & EVE_RESOURCE_FLAG_HARDWARE_LOADABLE))
				{
					if (querySrcStagingHandle.Id != GA_HANDLE_INVALID.Id)
					{
						Esd_GpuAlloc_Free(Esd_GAlloc, querySrcStagingHandle);
						querySrcStagingHandle = GA_HANDLE_INVALID;
					}
#ifdef ESD_BITMAPINFO_DEBUG
					eve_printf_debug("Query rejects %s decode on this chip; skipping load\n",
					    qinfo.Type == EVE_RESOURCE_PNG ? "PNG" : "JPEG");
#endif
					bitmapInfo->CmdFault = true;
					return GA_INVALID;
				}
				/* Format stays PNG/JPEG (load-method marker); FromCoCmd rewrites
				 * it post-decode with the chip's actual EVE bitmap format. */
				if (bitmapInfo->Width == 0)  bitmapInfo->Width  = qinfo.Width;
				if (bitmapInfo->Height == 0) bitmapInfo->Height = qinfo.Height;
				bitmapInfo->Stride = qinfo.Stride;
				bitmapInfo->Size   = qinfo.Size;
				allocSize          = qinfo.Size;
			}
			else
			{
#ifdef ESD_BITMAPINFO_DEBUG
				eve_printf_debug("Bare PNG/JPEG load requires .esdm sidecar or queryable source\n");
#endif
				bitmapInfo->CmdFault = true;
				return GA_INVALID;
			}
		}
		/* JPEG/PNG/AVI → CMD_LOADIMAGE. The chip writes the decoded bitmap
		 * in 32-byte units and the sampling unit assumes 32-byte source
		 * alignment, so allocate with GA_ALIGN_32 and round size up to a
		 * 32-byte multiple. A misaligned base produces a uniform N-pixel
		 * right shift on byte-per-pixel decoded formats (PALETTEDARGB8). */
		bool isLoadImage = (bitmapInfo->Format == JPEG || bitmapInfo->Format == PNG || bitmapInfo->Format == AVI);
		/* Relocatable assets (CMD_LOADASSET) require a 32-byte aligned destination
		 * for image assets and pad their output with zeros to a 32-byte boundary. */
		bool isLoadAsset = bitmapInfo->Compressed == ESD_RESOURCE_ASSET;
		uint32_t allocFlags = (bitmapInfo->Persistent ? 0 : GA_GC_FLAG)
		    | ((!bitmapInfo->Persistent && ESD_RESOURCE_IS_FLASH(bitmapInfo->Type) && ESD_RESOURCE_IS_PREFERRAM(bitmapInfo->Type)) ? GA_LOW_FLAG : 0)
		    | ((isLoadImage || isLoadAsset || ESD_RESOURCE_IS_SD(bitmapInfo->Type)) ? GA_ALIGN_32 : 0);
		uint32_t finalAllocSize = (isLoadImage || isLoadAsset) ? ((allocSize + 31u) & ~31u) : allocSize;
		bitmapInfo->GpuHandle = Esd_GpuAlloc_Alloc(Esd_GAlloc, finalAllocSize, allocFlags);
		addr = Esd_GpuAlloc_Get(Esd_GAlloc, bitmapInfo->GpuHandle);
		if (addr != GA_INVALID)
		{
			// Coprocessor image formats (JPEG/PNG/AVI) imply the IMAGE load method
			if (bitmapInfo->Format == JPEG || bitmapInfo->Format == PNG || bitmapInfo->Format == AVI)
				bitmapInfo->Compressed = ESD_RESOURCE_IMAGE;
#ifdef ESD_COMPATIBILITY_COLOAD
			// Migrate the legacy CoLoad flag into the Compressed load method
			if (bitmapInfo->CoLoad)
				bitmapInfo->Compressed = ESD_RESOURCE_IMAGE;
#endif
			bool image = bitmapInfo->Compressed == ESD_RESOURCE_IMAGE;
			bool asset = bitmapInfo->Compressed == ESD_RESOURCE_ASSET;
			bool sd = ESD_RESOURCE_IS_SD(bitmapInfo->Type);

			bool video = bitmapInfo->Video || bitmapInfo->Format == AVI;
			bitmapInfo->Video = video;

			uint16_t opt = OPT_NODL; /* SD uses the EVE-filesystem branch below, not the host loader with OPT_FS */

			if (video && !EVE_Hal_supportVideo(phost))
			{
#ifdef ESD_BITMAPINFO_DEBUG
				eve_printf_debug_once("Video is not supported\n");
#endif
				/* Video not supported */
				/* TODO: We *could* do a software AVI parse, and submit it as JPG */
				Esd_GpuAlloc_Free(Esd_GAlloc, bitmapInfo->GpuHandle);
				if (querySrcStagingHandle.Id != GA_HANDLE_INVALID.Id)
					Esd_GpuAlloc_Free(Esd_GAlloc, querySrcStagingHandle); /* defensive — query path doesn't run for AVI */
				bitmapInfo->CmdFault = true; // Permanent: this platform can't play video
				return GA_INVALID;
			}

#ifdef ESD_BITMAPINFO_DEBUG
			eve_printf_debug("Allocated %u bytes for bitmap\n", (unsigned)bitmapInfo->Size);
#endif

			// Flush the coprocessor before the load so any resulting fault is attributable to this bitmap.
			// If we cannot flush (the coprocessor already faulted or is stuck), skip the load attempt entirely.
			if (!EVE_Cmd_waitFlush(phost))
			{
				Esd_GpuAlloc_Free(Esd_GAlloc, bitmapInfo->GpuHandle);
				return GA_INVALID;
			}
			phost->SuppressErrorOverlay = true; // Skip the debug error overlay; an isolated fault here is reset immediately below

			// EVE coprocessor SD card: filename-addressed via the EVE filesystem (analogous to flash, no LittleFS resolution)
			if (sd && !video)
			{
				bool ok;
				if (bitmapInfo->Compressed == ESD_RESOURCE_IMAGE
				    && querySrcStagingHandle.Id != GA_HANDLE_INVALID.Id)
				{
					/* Decode from the SW query's RAM_G staging via OPT_MEDIAFIFO
					 * — saves a second SD read. */
					uint32_t stagingAddr = Esd_GpuAlloc_Get(Esd_GAlloc, querySrcStagingHandle);
					uint32_t stagingExtent = (querySrcStagingSize + 31u) & ~31u;
					if (stagingAddr != GA_INVALID
					    && EVE_MediaFifo_set(phost, stagingAddr, stagingExtent))
					{
						EVE_Hal_wr32(phost, REG_MEDIAFIFO_WRITE, querySrcStagingSize);
						EVE_CoCmd_loadImage(phost, addr, OPT_MEDIAFIFO | OPT_NODL | imageOpts);
						ok = EVE_CoCmd_getImage_format(phost, &bitmapInfo->Format)
						    && !phost->CmdFault;
						EVE_MediaFifo_close(phost);
					}
					else
					{
						ok = false;
					}
					Esd_GpuAlloc_Free(Esd_GAlloc, querySrcStagingHandle);
					querySrcStagingHandle = GA_HANDLE_INVALID;
				}
				else
				{
					switch (bitmapInfo->Compressed)
					{
					case ESD_RESOURCE_DEFLATE:
						ok = (EVE_CoCmd_inflate_fs(phost, addr, bitmapInfo->File, 0) == 0); /* CMD_FSSOURCE + CMD_INFLATE2 */
						break;
					case ESD_RESOURCE_IMAGE:
						ok = (EVE_CoCmd_loadImage_fs(phost, addr, bitmapInfo->File, imageOpts, &bitmapInfo->Format, NULL, NULL, NULL, NULL) == 0); /* CMD_FSSOURCE + CMD_LOADIMAGE */
						break;
					case ESD_RESOURCE_ASSET:
						ok = (EVE_CoCmd_loadAsset_fs(phost, addr, bitmapInfo->File, 0) == 0); /* CMD_FSSOURCE + CMD_LOADASSET */
						break;
					default: /* ESD_RESOURCE_RAW */
						ok = (EVE_CoCmd_fsRead(phost, addr, bitmapInfo->File) == 0); /* CMD_FSREAD */
						break;
					}
				}
				if (!ok)
				{
					Esd_GpuAlloc_Free(Esd_GAlloc, bitmapInfo->GpuHandle);
					addr = GA_INVALID;
				}
			}
			// ASSET (relocatable .reloc): CMD_LOADASSET from flash, a streamed host file, or progmem
			else if (asset)
			{
				bool ok;
				if (bitmapInfo->Type == ESD_RESOURCE_FILE)
				{
					/* Route through the loader media fifo (OPT_MEDIAFIFO) when available
					 * so a malformed asset bundle can't smuggle commands past the
					 * asset's declared length. */
					uint32_t opts = Esd_Loader_setupMediaFifo(0);
					ok = EVE_Util_loadAssetFile_ex(phost, addr, bitmapInfo->File, opts);
				}
				else if (bitmapInfo->Type == ESD_RESOURCE_PROGMEM)
				{
					uint32_t opts = Esd_Loader_setupMediaFifo(0);
					ok = EVE_CoCmd_loadAsset_progMem_ex(phost, addr, bitmapInfo->ProgMem, bitmapInfo->StorageSize << 2, opts);
				}
				else
				{
					ok = false;
					eve_printf_debug("ASSET bitmap: unsupported source type\n");
				}
				if (!ok)
				{
					Esd_GpuAlloc_Free(Esd_GAlloc, bitmapInfo->GpuHandle);
					addr = GA_INVALID;
				}
			}
			// Allocation space OK
			else if (
			          (
			                                                      (bitmapInfo->Type == ESD_RESOURCE_PROGMEM
			                                                              ? !Esd_LoadFromProgMem(image ? &bitmapInfo->Format : NULL, bitmapInfo->Compressed == ESD_RESOURCE_DEFLATE, addr, bitmapInfo->ProgMem, bitmapInfo->StorageSize << 2, imageOpts)
			                                                              : !Esd_LoadFromFile_ex(image ? &bitmapInfo->Format : NULL, bitmapInfo->Compressed == ESD_RESOURCE_DEFLATE, addr, bitmapInfo->File, opt | imageOpts))))
			{
#ifdef ESD_BITMAPINFO_DEBUG
				eve_printf_debug(ESD_RESOURCE_IS_FLASH(bitmapInfo->Type) ? "Failed to load bitmap from flash\n" : "Failed to load bitmap from file\n");
#endif
				// Failed to load from file
				Esd_GpuAlloc_Free(Esd_GAlloc, bitmapInfo->GpuHandle);
				addr = GA_INVALID;
			}

			if (addr == GA_INVALID)
			{
				// The load attempt failed (bad/missing content or a decode fault), as
				// opposed to an allocation failure. Mark the bitmap so it isn't retried
				// every frame. (Allocation failures take the else branch below and stay
				// retryable, since RAM_G may free up later.)
				bitmapInfo->CmdFault = true;
				if (phost->CmdFault)
				{
					// Load failed with a coprocessor fault. The FIFO was flushed clean before the
					// attempt, so the fault is isolated to this bitmap; reset to recover.
					Esd_ResetCoprocessor(Esd_CurrentContext);
				}
			}
			phost->SuppressErrorOverlay = false; // Load attempt done; re-enable the debug error overlay for the rest of the frame

			    if (image && (
#if EVE_SUPPORT_CHIPID_FROM(EVE_FT810)
			            /* PNG decode outputs; the PALETTED565/PALETTED4444
			            macros are not declared on FT800-only builds. */
			            bitmapInfo->Format == PALETTED565 || bitmapInfo->Format == PALETTED4444 ||
#endif
			            bitmapInfo->Format == L8))
			{
				// Truncate co loaded PNG that has paletted or L8 format
				Esd_GpuAlloc_Truncate(Esd_GAlloc, bitmapInfo->GpuHandle, ((bitmapInfo->Format != L8) ? 512 : 0) + (bitmapInfo->Stride * bitmapInfo->Height));
			}

#ifdef ESD_COMPATIBILITY_ADDITIONALFILE
			int32_t additionalFlashAddr = ESD_RESOURCE_IS_FLASH(bitmapInfo->Type) ? Esd_LittleFs_LoadFlashAddress(&bitmapInfo->AdditionalFlashAddress, bitmapInfo->AdditionalFile, NULL) : FA_INVALID;
			// Special load for DXT1, additional file loaded halfway the address space
			if (ESD_RESOURCE_IS_FLASH(bitmapInfo->Type) ? (additionalFlashAddr != FA_INVALID) : (!!bitmapInfo->AdditionalFile))
			{
				if (
				                                            !Esd_LoadFromFile_ex(image ? &bitmapInfo->Format : NULL, bitmapInfo->Compressed == ESD_RESOURCE_DEFLATE, addr + (bitmapInfo->Size >> 1), bitmapInfo->AdditionalFile, opt))
				{
#ifdef ESD_BITMAPINFO_DEBUG
					eve_printf_debug(ESD_RESOURCE_IS_FLASH(bitmapInfo->Type) ? "Failed to load additional bitmap from flash\n" : "Failed to load additional bitmap from file\n");
#endif
					// Failed to load from additional file
					// Esd_GpuAlloc_Free(Esd_GAlloc, bitmapInfo->GpuHandle);
					addr = GA_INVALID;
				}
			}
#endif
		}
		else
		{
#ifdef ESD_BITMAPINFO_DEBUG
			eve_printf_debug("Unable to allocate space for bitmap\n");
#endif
		}

		/* Catch-all: free the query-staging if nothing above consumed it. */
		if (querySrcStagingHandle.Id != GA_HANDLE_INVALID.Id)
			Esd_GpuAlloc_Free(Esd_GAlloc, querySrcStagingHandle);
	}


	if (addr != GA_INVALID)
	{
		addr = ESD_DL_RAM_G_ADDRESS(addr);
	}

	return addr;
}

ESD_CORE_EXPORT uint32_t Esd_LoadBitmap(Esd_BitmapInfo *bitmapInfo)
{
	uint8_t metadata[ESD_METADATA_MAX];
	return Esd_LoadBitmapEx(bitmapInfo, metadata);
}

ESD_CORE_EXPORT uint32_t Esd_LoadPalette(Esd_BitmapInfo *bitmapInfo)
{
	// eve_printf("Esd_LoadPalette %d\n", bitmapInfo->Type);
	EVE_HalContext *phost = Esd_GetHost();
	uint32_t addr;
	(void)phost;

	if (!bitmapInfo)
	{
#ifdef ESD_BITMAPINFO_DEBUG
		eve_printf_debug("Bitmap info is NULL\n");
#endif
		return GA_INVALID;
	}

	// A previous load attempt for this bitmap faulted; don't retry the palette either
	if (bitmapInfo->CmdFault)
		return GA_INVALID;

	if (!ESD_IS_FORMAT_PALETTED(bitmapInfo->Format))
	{
		// Not paletted
		return GA_INVALID;
	}

	if (ESD_RESOURCE_IS_FLASH(bitmapInfo->Type))
	{
#ifdef ESD_BITMAPINFO_DEBUG
		// eve_printf_debug("Flash storage not supported on this platform\n");
#endif
		return GA_INVALID;
	}

	{
		eve_printf_debug("Palette not yet implemented for FT80x\n");
		addr = GA_INVALID;
	}

	if (addr != GA_INVALID)
	{
		addr = ESD_DL_RAM_G_ADDRESS(addr);
	}

	return addr;
}

ESD_CORE_EXPORT void Esd_BitmapCell_Persist(Esd_BitmapCell bitmapCell)
{
	if (bitmapCell.Info)
	{
		Esd_LoadBitmap(bitmapCell.Info);
		Esd_LoadPalette(bitmapCell.Info);
	}
}

ESD_CORE_EXPORT void Esd_BitmapInfo_FromCoCmd(Esd_BitmapInfo *bitmapInfo)
{
	EVE_HalContext *phost = Esd_GetHost();
	Esd_GpuAlloc *ga = Esd_GAlloc;
	(void)phost;
	(void)ga;

}

/* end of file */
