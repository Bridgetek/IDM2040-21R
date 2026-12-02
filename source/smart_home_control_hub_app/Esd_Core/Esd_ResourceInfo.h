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
Copyright (C) 2018  Bridgetek Pte Lte
Author: Jan Boon <jan.boon@kaetemi.be>
*/

/*
Resource info structure
*/

#ifndef ESD_RESOURCEINFO__H
#define ESD_RESOURCEINFO__H

#include "Esd_Base.h"
#include "Esd_GpuAlloc.h"
#include "Esd_LittleFS.h"

#ifdef __cplusplus
extern "C" {
#endif

// Resource loading mechanisms
// (3-bit enum, see Esd_ResourceInfo::Type)
ESD_ENUM(Esd_ResourceType, DisplayName = "Resource Type")
// Load from host SD card or other filesystem
#define ESD_RESOURCE_FILE 0
// Load from embedded data
#define ESD_RESOURCE_PROGMEM 1
// Load from flash connected to EVE chip
#define ESD_RESOURCE_FLASH 2
// Use asset directly from EVE chip connected flash (only available on BT81x)
#define ESD_RESOURCE_DIRECTFLASH 3 /* This shares bit 2 with flash */
// Load from GPU SD card (handled by BT82X)
#define ESD_RESOURCE_SD 4
ESD_END()
#define ESD_RESOURCE_RESERVED 6 /* Reserved value, do not use, has bit 2 set */

// Resource compression
// (2-bit enum, see Esd_ResourceInfo::Compressed)
ESD_ENUM(Esd_ResourceCompression, DisplayName = "Resource Compression")
// Data is uncompressed and can be used as-is
#define ESD_RESOURCE_RAW 0
// Load to RAM using CMD_INFLATE
#define ESD_RESOURCE_DEFLATE 1
// Load to RAM using CMD_LOADIMAGE
#define ESD_RESOURCE_IMAGE 2
// Load to RAM using CMD_LOADASSET
#define ESD_RESOURCE_ASSET 3
// Load to RAM using CMD_VIDEOFRAME
// TBD: #define ESD_RESOURCE_VIDEOFRAME 4 /* Currently handled by bool BitmapInfo->Video as ESD_RESOURCE_IMAGE */
ESD_END()

// Both flash and direct flash have the same type bit set on purpose
#define ESD_RESOURCE_IS_FLASH(resourceType) ((resourceType & ESD_RESOURCE_FLASH) == ESD_RESOURCE_FLASH)
#define ESD_RESOURCE_IS_PREFERRAM(resourceType) (resourceType == ESD_RESOURCE_FLASH) // When not ESD_RESOURCE_DIRECTFLASH, prefer loading to graphics RAM

// EVE coprocessor SD card: loaded coprocessor-side through the EVE filesystem (CMD_FS*),
// filename-addressed like a host file but without host-side or LittleFS parsing (analogous to flash)
#define ESD_RESOURCE_IS_SD(resourceType) ((resourceType) == ESD_RESOURCE_SD)

#ifdef ESD_LITTLEFS_FLASH
#define ESD_RESOURCE_DEFAULTS   \
	.FlashAddress = FA_INVALID, \
	.GpuHandle = GA_HANDLE_INIT
#else
#define ESD_RESOURCE_DEFAULTS \
	.GpuHandle = GA_HANDLE_INIT
#endif

ESD_TYPE(Esd_ResourceInfo, Native = Struct)
typedef struct Esd_ResourceInfo // (16 bytes) (24 bytes on 64 bit)
{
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

	// Size of data in storage, divided by 4, rounded up ((size + 3) >> 2) (size in int32)
	// Required only for resource types ESD_RESOURCE_PROGMEM and ESD_RESOURCE_FLASH
	uint32_t StorageSize : 27;

	// (Esd_ResourceType) Source of data
	uint32_t Type : 3;

	// Load from compressed format
	uint32_t Compressed : 2;

	// (27 + 3 + 2 = 32 bits aligned)

	// Size of data when decompressed into RAM_G
	uint32_t RawSize : 31;

	// When this is set, the allocated ram is not free'd automatically
	// Use Esd_GpuAlloc_Free(GpuAlloc, GpuHandle) or Esd_FreeResource to free the GPU ram manually
	uint32_t Persistent : 1;
	
	// (31 + 1 = 32 bits aligned)

} Esd_ResourceInfo;

ESD_TYPE(Esd_ResourceInfo *, Native = Pointer, Edit = Library)

/// Transform RAM_G address to BITMAP_SOURCE address paramter
#define ESD_DL_RAM_G_ADDRESS(address) (address & 0xFFFFF)

/// Flash address invalid
#define FA_INVALID 0

/// Largest size of resource metadata file
#define ESD_METADATA_MAX 64

/// Resource signatures
#define ESD_RESOURCE_RES 0x534552
#define ESD_RESOURCE_BMP 0x504D42
#define ESD_RESOURCE_FNT 0x544E46
#define ESD_RESOURCE_ANI 0x494E41

/// Offsets for the first 12 bytes
#define ESD_METADATA_SIGNATURE 0
#define ESD_METADATA_VERSION 4
#define ESD_METADATA_SIZE 5
#define ESD_METADATA_COMPRESSION 6
#define ESD_METADATA_EXTLEN 7
#define ESD_METADATA_RAWSIZE 8
#define ESD_METADATA_DATA 12

/*

Resource metadata format (little-endian):

0 uint32 esdSignature; // Serialized byte sequence equals "RES", "ANI", "BMP" or "FNT", NUL-terminated
4 uint8 version; // Version of the metadata format
5 uint8 size; // Size of the metadata structure
6 uint8 compression; // The Compression option in ResourceInfo
7 uint8 extLen; // The string length of the complete file extension of the resource
8 uint32 rawSize; // The uncompressed size of the resource, RawSize in ResourceInfo

Type-specific data follows immediately after

*/

/// Read utility
#define ESD_RD32_LE(buffer, offset) ((uint32_t)buffer[offset] | (((uint32_t)buffer[offset + 1]) << 8) | (((uint32_t)buffer[offset + 2]) << 16) | (((uint32_t)buffer[offset + 3]) << 24))
#define ESD_RD16_LE(buffer, offset) ((uint16_t)buffer[offset] | (((uint16_t)buffer[offset + 1]) << 8))
#define ESD_RD32I_LE(buffer, offset) ((int32_t)ESD_RD32_LE(buffer, offset))
#define ESD_RD16I_LE(buffer, offset) ((int16_t)ESD_RD16_LE(buffer, offset))
#define ESD_WR32_LE(buffer, offset, value)                       \
	do                                                           \
	{                                                            \
		buffer[offset] = (uint32_t)(value)&0xFF;                 \
		buffer[offset + 1] = (((uint32_t)(value)) >> 8) & 0xFF;  \
		buffer[offset + 2] = (((uint32_t)(value)) >> 16) & 0xFF; \
		buffer[offset + 3] = (((uint32_t)(value)) >> 24) & 0xFF; \
	} while (0)
#define ESD_WR16_LE(buffer, offset, value)                      \
	do                                                          \
	{                                                           \
		buffer[offset] = (uint16_t)(value)&0xFF;                \
		buffer[offset + 1] = (((uint16_t)(value)) >> 8) & 0xFF; \
	} while (0)
#define ESD_WR32I_LE(buffer, offset, value) ESD_WR32_LE(buffer, offset, (int32_t)(value))
#define ESD_WR16I_LE(buffer, offset, value) ESD_WR16_LE(buffer, offset, (int16_t)(value))

/// Set utility with logging
#define ESD_METADATA_SET_EX(type, info, member, value, filename, expression)                                                                                           \
	do                                                                                                                                                                 \
	{                                                                                                                                                                  \
		type value_ = (value);                                                                                                                                         \
		if (((info)->member) != (value_))                                                                                                                              \
		{                                                                                                                                                              \
			eve_printf_debug("Metadata %s in resource %s changed from %i to %i\n", (#member), (filename) ? (filename) : "NULL", (int)((info)->member), (int)(value_)); \
			expression;                                                                                                                                                \
			(info)->member = (value_);                                                                                                                                 \
		}                                                                                                                                                              \
	} while (0)
#define ESD_METADATA_SET(type, info, member, value, filename) ESD_METADATA_SET_EX( \
	type, info, member, value, filename, do {} while (0))

/// Update a resource info's compression and uncompressed size from a loaded metadata buffer (no-op if the buffer holds no signature)
ESD_CORE_EXPORT void Esd_LoadResourceMetadata(Esd_ResourceInfo *resourceInfo, uint8_t *metadata);

/// A function to load resource data into RAM_G (or to use the resource from flash directly)
/// Returns address in the format as specified by the BITMAP_SOURCE command (see ESD_DL_FLASH_ADDRESS and ESD_DL_RAM_G_ADDRESS macros)
/// Returns the output image format if the resource is an image loaded through the coprocessor
/// First character of `metadata` must be '\0' to indicate the metadata has not been read out yet (first character is part of ESD_METADATA_SIGNATURE)
/// First character of `metadata` remains '\0' if the metadata didn't need to be read out (e.g. flash address already valid), allowing reuse of already-loaded metadata
ESD_CORE_EXPORT uint32_t Esd_LoadResourceEx(Esd_ResourceInfo *resourceInfo, uint8_t *metadata, uint32_t *imageFormat);
ESD_CORE_EXPORT uint32_t Esd_LoadResource(Esd_ResourceInfo *resourceInfo, uint32_t *imageFormat);

/// Read a file from the EVE coprocessor SD card into a host buffer, via CMD_FSREAD through a
/// temporary RAM_G staging buffer. Returns the number of bytes read (0 on failure). BT820+ only.
/// This is the EVE-filesystem analog of EVE_Util_readFile (which reads the host filesystem).
ESD_CORE_EXPORT size_t Esd_Sd_ReadFile(EVE_HalContext *phost, uint8_t *buffer, size_t size, const char *filename);

/// Free a currently loaded resource from RAM_G. Can be used to enforce reloading a resource.
ESD_CORE_EXPORT void Esd_FreeResource(Esd_ResourceInfo *resourceInfo);

/// A function to make fonts persistent in memory by reloading the data if necessary, called during the Update cycle of each frame
ESD_UPDATE(Esd_ResourcePersist, DisplayName = "Persist Resource", Category = EsdUtilities)
ESD_PARAMETER(resourceInfo, Type = Esd_ResourceInfo *)
ESD_CORE_EXPORT void Esd_ResourcePersist(Esd_ResourceInfo *resourceInfo);

/* Available bitmap handles*/

/* One bitmap handle is reserved by the coprocessor, so it is not counted in allocatin metrics */
#define ESD_BITMAPHANDLE_RESERVED (1)

/* Runtime check, all bitmap handles that can technically be modified by the application */
#define ESD_BITMAPHANDLE_NB (EVE_CHIPID >= EVE_BT820 ? 64UL : (EVE_CHIPID >= EVE_FT810 ? 32UL : 16UL))

/* Hardcoded limit */
#define ESD_BITMAPHANDLE_CAP (16UL)

/* An invalid bitmap handle */
#define ESD_BITMAPHANDLE_INVALID 0xFF
#define ESD_BITMAPHANDLE_VALID(bitmapHandle) (bitmapHandle < ESD_BITMAPHANDLE_NB)

/// Check if a format is an ASTC format
#define ESD_IS_FORMAT_ASTC(format) ((format & 0xFFF0) == 0x93B0)

#ifdef ESD_LITTLEFS_FLASH
ESD_CORE_EXPORT void Esd_ResourceInfo_LoadFlashAddressEx(Esd_ResourceInfo *resourceInfo, uint8_t *metadata);
#else
#define Esd_ResourceInfo_LoadFlashAddressEx(resourceInfo, metadata)
#endif

// Preload LittleFS flash address for a resource, call once
ESD_FUNCTION(Esd_ResourceInfo_LoadFlashAddress, DisplayName = "ESD ResourceInfo LoadFlashAddress", Category = EsdUtilities, Inline)
ESD_PARAMETER(resourceInfo, Type = Esd_ResourceInfo *)
static inline void Esd_ResourceInfo_LoadFlashAddress(Esd_ResourceInfo *resourceInfo)
{
#ifdef ESD_LITTLEFS_FLASH
	uint8_t metadata[ESD_METADATA_MAX];
	metadata[ESD_METADATA_SIGNATURE] = '\0';
	Esd_ResourceInfo_LoadFlashAddressEx(resourceInfo, metadata);
#endif
}

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ESD_FONTINFO__H */

/* end of file */
