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
Bitmap info structure
*/

#ifndef ESD_BITMAPINFO__H
#define ESD_BITMAPINFO__H

#include "Esd_Base.h"
#include "Esd_GpuAlloc.h"
#include "Esd_ResourceInfo.h"
#include "Esd_LittleFS.h"

// #define ESD_COMPATIBILITY_ADDITIONALFILE // Compatibility with deprecated AdditionalFile field for old DXT1 structure format
// Deprecated Flash/PreferRam fields, replaced by Type. Off: the fields and their migration
// in Esd_LoadBitmapEx compile out, freeing two bits in the StorageSize/Type word.
// #define ESD_COMPATIBILITY_FLASHPREFERRAM

// Legacy 1-bit Compressed flag and separate CoLoad flag. On until the 2-bit load-method
// field (RAW/DEFLATE/IMAGE/ASSET) that subsumes them is wired in.
#define ESD_COMPATIBILITY_COLOAD

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ESD_LITTLEFS_FLASH
#define ESD_BITMAP_DEFAULTS            \
	.FlashAddress = FA_INVALID,        \
	.GpuHandle = GA_HANDLE_INIT,       \
	.BitmapHandle = ~0,                \
	.PaletteFlashAddress = FA_INVALID, \
	.PaletteGpuHandle = GA_HANDLE_INIT
#else
#define ESD_BITMAP_DEFAULTS      \
	.GpuHandle = GA_HANDLE_INIT, \
	.BitmapHandle = ~0,          \
	.PaletteGpuHandle = GA_HANDLE_INIT
#endif

/* Worst-case destination for a coprocessor image decode (PNG/JPEG) whose dimensions
 * aren't known until after the decode, e.g. a bare image with no .esdm metadata.
 * Esd_LoadBitmapEx allocates DOUBLE this (2 * MAX_DIM^2 * 4 bytes) when Size is 0,
 * Esd_BitmapInfo_FromCoCmd truncates to the actual size, and Esd_LoadBitmapEx then
 * copies the bytes out to a fresh exact-sized allocation (CMD_MEMCPY + flush +
 * immediate Free) so the worst-case VL blocks fully return to the EMPTY pool. The
 * doubling ensures the truncate releases enough front blocks of the VL region for
 * the exact-size relocate alloc to land. Tunable; lower it if the transient
 * allocation is too large for your RAM_G budget. */
#ifndef ESD_IMAGE_DECODE_MAX_DIM
#define ESD_IMAGE_DECODE_MAX_DIM 2048
#endif

ESD_TYPE(Esd_BitmapInfo, Native = Struct) // TODO: Struct support, expose values
typedef struct Esd_BitmapInfo
{
	int32_t Width;
	int32_t Height;
	int32_t Stride; // TODO: Two bits for a YCBCR/TRUECOLOR/MONO/NONE option toggle for JPG/PNG loading
	uint32_t Format;

	// Size of data in storage, divided by 4, rounded up ((size + 3) >> 2) (size in int32)
	// Required only for Type ESD_RESOURCE_PROGMEM
	uint32_t StorageSize : 27;

	// (Esd_ResourceType) Source of data
	// Replaces options Flash and PreferRam
	uint32_t Type : 3;

	// (Esd_ResourceCompression) Load method: RAW (0), DEFLATE (1), IMAGE (2), ASSET (3).
	// Ghosts the legacy 1-bit Compressed flag: value 1 still means deflate-compressed, so
	// existing `Compressed` / `== ESD_RESOURCE_DEFLATE` usage keeps working. IMAGE subsumes CoLoad.
	uint32_t Compressed : 2;

	// 27 + 3 + 2 = 32 bits. Flash/PreferRam relocated to the bottom of the struct.

	// Size of bitmap when decompressed into RAM_G
	uint32_t Size : 31;

	// When this is set, the allocated ram is not free'd automatically
	// Use Esd_GpuAlloc_Free(GpuAlloc, GpuHandle) to free the GPU ram manually
	uint32_t Persistent : 1;

	// Source of data
	union
	{
		eve_progmem_const uint8_t *ProgMem;
		const char *File;
#ifdef ESD_LITTLEFS_FLASH
	};
	union
	{
#endif
		int32_t FlashAddress;
	};

	// (Runtime) Handle pointing to the address in RAM_G if it is allocated
	Esd_GpuHandle GpuHandle;

	// (Runtime) Bitmap handle that is being used
	uint32_t BitmapHandle;

	// Used for DXT1 format
	struct Esd_BitmapInfo *AdditionalInfo;

	// Used for paletted format
	union
	{
		eve_progmem_const uint8_t *PaletteProgMem;
		const char *PaletteFile;
#ifdef ESD_LITTLEFS_FLASH
	};
	union
	{
#endif
		int32_t PaletteFlashAddress;
	};
	union
	{
		// Handle to a separately-loaded palette in RAM_G (palette from file/flash/progmem)
		Esd_GpuHandle PaletteGpuHandle;
		// When PaletteGpuHandle is the invalid marker (Id == 0xFFFF, i.e. no separate
		// handle), the palette is embedded in this bitmap's own RAM_G allocation (e.g.
		// a coprocessor-decoded paletted PNG). PaletteSize then records it:
		//   0  = legacy 512-byte palette at the front
		//   >0 = that many palette bytes at the front (index data follows)
		//   <0 = |size| palette bytes at the back (index data at the allocation base)
		// PaletteSize aliases Seq (offset 2), never Id: keeping Id == 0xFFFF guarantees
		// Esd_GpuAlloc_Get treats this as an invalid handle regardless of PaletteSize.
		struct
		{
			uint16_t PaletteHandleMarker; // aliases PaletteGpuHandle.Id
			int16_t PaletteSize;          // aliases PaletteGpuHandle.Seq
		};
	};

	// Used for DXT1 format
	// AdditionalFile and AdditionalFlashAddress are deprecated
	// DXT1 is now loaded from a single file per bitmap resource
#ifdef ESD_COMPATIBILITY_ADDITIONALFILE
#ifndef ESD_LITTLEFS_FLASH
	union
	{
#endif
		const char *AdditionalFile;
		int32_t AdditionalFlashAddress;
#ifndef ESD_LITTLEFS_FLASH
	};
#endif
#endif

	// Number of cells usable by the user. There may be additional internally used cells after this
	uint16_t Cells;


#ifdef ESD_COMPATIBILITY_COLOAD
	// Legacy CoLoad flag, kept until callers move to Compressed == ESD_RESOURCE_IMAGE.
	// (The old 1-bit Compressed field is now ghosted by the 2-bit Compressed above.)

	// Load image using coprocessor (for JPEG and PNG)
	// Flagged at runtime whenever Format is JPEG, PNG, or AVI
	// When set, the Format field may be read out from the coprocessor
	uint16_t CoLoad : 1;
#endif

	// This is a video (for AVI)
	// Flagged at runtime whenever Format is AVI
	uint16_t Video : 1;

	// Set when a load attempt faulted: bad/missing content or a coprocessor decode
	// fault, as opposed to a transient out-of-memory. Once set, Esd_LoadBitmap /
	// Esd_LoadPalette skip the load so a broken bitmap isn't retried every frame.
	// Allocation failures do NOT set this, so an out-of-RAM_G bitmap still retries
	// once space frees. Cleared by re-initializing the BitmapInfo.
	uint16_t CmdFault : 1;

	// Swizzle 4x3 + Swizzle 1 + Video 1 + CmdFault 1 = 15 bits, + CoLoad 1 (compat)
	// = 16 bits + 16 bits (cells) = 32 bits (aligned)

	// Deprecated, replaced by Type. Relocated from the StorageSize/Type word so its freed
	// bits can hold the new load-method field. Off by default (see top of file).
#ifdef ESD_COMPATIBILITY_FLASHPREFERRAM
	uint32_t Flash : 1;
	uint32_t PreferRam : 1;
#endif

} Esd_BitmapInfo;

ESD_TYPE(Esd_BitmapInfo *, Native = Pointer, Edit = Library)

ESD_TYPE(Esd_BitmapCell, Native = Struct, Edit = Library) // TODO: Struct support, expose values
typedef struct
{
	Esd_BitmapInfo *Info;
	int32_t Cell;
} Esd_BitmapCell;

ESD_TYPE(Esd_BitmapCell *, Native = Pointer, Edit = Library)

/* FIXME: This needs to be a runtime check!!! */
/* FT800: only the global-palette PALETTED format exists; PALETTED565..PALETTED8 are not declared. */
#define ESD_IS_FORMAT_PALETTED(format) (format == PALETTED)

/// Update a bitmap info's compression, size, format, dimensions, cells and swizzle from a loaded
/// metadata buffer (no-op if the buffer holds no signature). Returns false on a signature mismatch.
ESD_CORE_EXPORT bool Esd_LoadBitmapMetadata(Esd_BitmapInfo *bitmapInfo, uint8_t *metadata);

/// A function to load bitmap data(not including palette data) into RAM_G
ESD_FUNCTION(Esd_LoadBitmap, Type = uint32_t, Attributes = ESD_CORE_EXPORT, Include = "Esd_BitmapInfo.h", DisplayName = "Load Bitmap to RAM_G", Category = EsdUtilities)
ESD_PARAMETER(bitmapInfo, Type = Esd_BitmapInfo *)
ESD_CORE_EXPORT uint32_t Esd_LoadBitmap(Esd_BitmapInfo *bitmapInfo);

/// A function to load palette data of bitmap into RAM_G
ESD_FUNCTION(Esd_LoadPalette, Type = uint32_t, Attributes = ESD_CORE_EXPORT, Include = "Esd_BitmapInfo.h", DisplayName = "Load Palette to RAM_G", Category = EsdUtilities)
ESD_PARAMETER(bitmapInfo, Type = Esd_BitmapInfo *)
ESD_CORE_EXPORT uint32_t Esd_LoadPalette(Esd_BitmapInfo *bitmapInfo);

ESD_ENUM(_BitmapResourceFormat, DisplayName = "Bitmap Format")
// Hardware bitmap formats
ESD_IDENTIFIER(ARGB1555)
ESD_IDENTIFIER(L1)
ESD_IDENTIFIER(L2)
ESD_IDENTIFIER(L4)
ESD_IDENTIFIER(L8)
ESD_IDENTIFIER(RGB332)
ESD_IDENTIFIER(ARGB2)
ESD_IDENTIFIER(ARGB4)
ESD_IDENTIFIER(RGB565)
ESD_IDENTIFIER(PALETTED)
ESD_IDENTIFIER(PALETTED565)
ESD_IDENTIFIER(PALETTED4444)
ESD_IDENTIFIER(PALETTED8)
// Specially loaded bitmap formats
// (Legacy spellings DXT1, DXT1L2, DXT1PALETTED, DXT1_L1_PALETTED, DXT1_L2_PALETTED remap in Compatibility/Ft_Esd_BitmapInfo.h)
#define DXT1_L1_RGB565 0x81
#define DXT1_L2_RGB565 0x82
#define DXT1_L2_PALETTED565 0x83
#define DXT1_L1_PALETTED565 0x84 // VERIFY: Not sure if this actually renders?
#define JPEG 0x91
#define PNG 0x92
ESD_END()
// Internal bitmap formats
#define AVI 0x93

///  Switch bitmap cell number
ESD_FUNCTION(Esd_BitmapCell_Switched, Type = Esd_BitmapCell, DisplayName = "Switch Bitmap Cell", Category = EsdUtilities, Inline)
ESD_PARAMETER(BitmapInfo, Type = Esd_BitmapCell, DisplayName = "Bitmap Cell")
ESD_PARAMETER(Cell, Type = uint16_t, DisplayName = "Cell")
static inline Esd_BitmapCell Esd_BitmapCell_Switched(Esd_BitmapCell bitmapCell, uint16_t cell)
{
	bitmapCell.Cell = cell;
	return bitmapCell;
}

/// A function to make bitmap persistent in memory by reloading the data if necessary, called during the Update cycle of each frame
ESD_UPDATE(Esd_BitmapCell_Persist, DisplayName = "Persist Bitmap", Category = EsdUtilities)
ESD_PARAMETER(bitmapCell, Type = Esd_BitmapCell)
ESD_CORE_EXPORT void Esd_BitmapCell_Persist(Esd_BitmapCell bitmapCell);

/// A function to get bitmap information structure from bitmap cell
ESD_FUNCTION(Esd_BitmapCell_GetInfo, Type = Esd_BitmapInfo *, DisplayName = "ESD BitmapCell GetInfo", Category = EsdUtilities, Inline)
ESD_PARAMETER(bitmapCell, Type = Esd_BitmapCell)
static inline Esd_BitmapInfo *Esd_BitmapCell_GetInfo(Esd_BitmapCell bitmapCell)
{
	return bitmapCell.Info;
}

/// A function to get the bitmap width from bitmap information. Returns width of 1 pixel for NULL bitmapInfo
ESD_FUNCTION(Esd_BitmapInfo_GetWidth, Type = int32_t, DisplayName = "ESD BitmapInfo GetWidth", Category = EsdUtilities, Inline)
ESD_PARAMETER(bitmapInfo, Type = Esd_BitmapInfo *)
static inline int32_t Esd_BitmapInfo_GetWidth(Esd_BitmapInfo *bitmapInfo)
{
	if (!bitmapInfo)
		return 1;
	return bitmapInfo->Width;
}

/// A function to get the bitmap height from bitmap information. Returns height of 1 pixel for NULL bitmapInfo
ESD_FUNCTION(Esd_BitmapInfo_GetHeight, Type = int32_t, DisplayName = "ESD BitmapInfo GetHeight", Category = EsdUtilities, Inline)
ESD_PARAMETER(bitmapInfo, Type = Esd_BitmapInfo *)
static inline int32_t Esd_BitmapInfo_GetHeight(Esd_BitmapInfo *bitmapInfo)
{
	if (!bitmapInfo)
		return 1;
	return bitmapInfo->Height;
}

/// Embedded-palette descriptor for paletted bitmaps that carry their palette inside
/// their own RAM_G allocation (no separate PaletteGpuHandle), e.g. coprocessor-decoded
/// paletted PNGs. Returns the palette size in bytes (>= 1) and sets *atBack to whether
/// it sits at the back of the allocation; returns 0 when the bitmap uses a real separate
/// palette handle (PaletteGpuHandle.Id != 0xFFFF). Only meaningful for paletted formats.
static inline uint32_t Esd_BitmapInfo_EmbeddedPalette(const Esd_BitmapInfo *bitmapInfo, bool *atBack)
{
	if (atBack)
		*atBack = false;
	if (bitmapInfo->PaletteHandleMarker != 0xFFFF)
		return 0; // real separate palette handle, not embedded
	if (bitmapInfo->PaletteSize < 0)
	{
		if (atBack)
			*atBack = true;
		return (uint32_t)(-(int32_t)bitmapInfo->PaletteSize); // palette at the back
	}
	return bitmapInfo->PaletteSize ? (uint32_t)bitmapInfo->PaletteSize : 512u; // 0 = legacy 512-byte front palette
}

#ifdef ESD_LITTLEFS_FLASH
ESD_CORE_EXPORT void Esd_BitmapInfo_LoadFlashAddressEx(Esd_BitmapInfo *bitmapInfo, uint8_t *metadata);
ESD_CORE_EXPORT void Esd_BitmapInfo_LoadFlashAddress(Esd_BitmapInfo *bitmapInfo);
#else
#define Esd_BitmapInfo_LoadFlashAddressEx(bitmapInfo, metadata)
#define Esd_BitmapInfo_LoadFlashAddress(bitmapInfo)
#endif

/*

Bitmap metadata format (little-endian), type-specific data following the 12-byte
common header (see Esd_ResourceInfo.h):

0  int32_t  width;          // Width in pixels
4  int32_t  height;         // Height in pixels
8  int32_t  stride;         // Stride of the bitmap data
12 uint32_t format;         // Format of the bitmap data
16 uint16_t paletteSize;    // Uncompressed size of the palette file
18 uint8_t  paletteFileExt[10]; // Filename suffix of the palette (paletted formats)
28 uint8_t  addtlResExt[12];     // Filename suffix of the additional resource (DXT1)
40 uint16_t cells;          // Number of cells usable by the user
42 uint16_t swizzle;        // Swizzle, same format as BITMAP_SWIZZLE, plus one enable bit

esdSignature must match "BMP", version must be 1, size must match ESD_METADATA_BITMAP_END.
The palette / additional filename is the resource filename with its extension
(extLen characters, see ESD_METADATA_EXTLEN) stripped, then the suffix appended.

*/

#define ESD_METADATA_BITMAP_WIDTH (ESD_METADATA_DATA + 0)
#define ESD_METADATA_BITMAP_HEIGHT (ESD_METADATA_DATA + 4)
#define ESD_METADATA_BITMAP_STRIDE (ESD_METADATA_DATA + 8)
#define ESD_METADATA_BITMAP_FORMAT (ESD_METADATA_DATA + 12)
#define ESD_METADATA_BITMAP_PALETTESIZE (ESD_METADATA_DATA + 16)
#define ESD_METADATA_BITMAP_PALETTEFILEEXT (ESD_METADATA_DATA + 18)
#define ESD_METADATA_BITMAP_PALETTEFILEEXT_MAX (10)
#define ESD_METADATA_BITMAP_ADDTLRESEXT (ESD_METADATA_DATA + 28)
#define ESD_METADATA_BITMAP_ADDTLRESEXT_MAX (12)
#define ESD_METADATA_BITMAP_CELLS (ESD_METADATA_DATA + 40)
#define ESD_METADATA_BITMAP_SWIZZLE (ESD_METADATA_DATA + 42)
#define ESD_METADATA_BITMAP_END (ESD_METADATA_DATA + 44)

// Preload LittleFS flash address for a bitmap, call once
ESD_FUNCTION(Esd_BitmapCell_LoadFlashAddress, DisplayName = "ESD BitmapCell LoadFlashAddress", Category = EsdUtilities, Inline)
ESD_PARAMETER(bitmapCell, Type = Esd_BitmapCell)
static inline void Esd_BitmapCell_LoadFlashAddress(Esd_BitmapCell bitmapCell)
{
	Esd_BitmapInfo_LoadFlashAddress(bitmapCell.Info);
}

/// Update BitmapInfo from CMD_GETIMAGE after a coprocessor decode. Always records an embedded
/// palette (PALETTEDARGB8) into the PaletteGpuHandle/PaletteSize union. Width/Height/Stride/Format/
/// Size are taken from the decode (and the allocation truncated to the actual size) only when the
/// bitmap has no dimensions yet (Width == 0); when they are already set (e.g. from an .esdm, or a
/// previously-sized video bitmap), they stay authoritative, so cropping/padding and cells over the
/// full decoded image are preserved.
ESD_CORE_EXPORT void Esd_BitmapInfo_FromCoCmd(Esd_BitmapInfo *bitmapInfo);

/* Returns true if the given EVE bitmap format code is implemented on the
 * current chip (runtime EVE_CHIPID gate). Used to bail out before sending a
 * format the firmware doesn't recognize, which otherwise faults the
 * coprocessor with "unknown bitmap format in cmd_setbitmap()". GLFORMAT
 * (ASTC) is BT815+. */
ESD_CORE_EXPORT bool Esd_BitmapInfo_IsFormatSupported(uint32_t format);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ESD_BITMAPINFO__H */

/* end of file */
