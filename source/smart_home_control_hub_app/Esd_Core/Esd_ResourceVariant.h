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
ESD Core
Copyright (C) 2023  Bridgetek Pte Lte
Author: Jan Boon <jan.boon@kaetemi.be>
*/

/*
Structure for dynamically loading resources from the SD card FAT or Flash
LittleFS filesystem at runtime, driven by the asset's .esdm metadata sidecar.
This requires an .esdm metadata file to be present along with the asset file.

Unlike the compile-time Esd_BitmapInfo / Esd_AnimationInfo resources generated
by the asset pipeline, Esd_ResourceVariant discovers the resource type and
parameters from the sidecar, so arbitrary files can be loaded without a
pre-generated resource definition (e.g. an asset browser preview).
*/

/*
Known limitations:
- Only plain resources, bitmaps and animations can be loaded. Fonts are not yet supported.
*/

#ifndef ESD_RESOURCEVARIANT__H
#define ESD_RESOURCEVARIANT__H

#include "Esd_Base.h"
#include "Esd_LittleFS.h"
#include "Esd_ResourceInfo.h"
#include "Esd_BitmapInfo.h"
#include "Esd_FontInfo.h"
#include "Esd_AnimationInfo.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESD_RESOURCEVARIANT_FILE_MAX (128 - ESD_METADATA_BITMAP_ADDTLRESEXT_MAX)

ESD_TYPE(Esd_ResourceVariant, Native = Struct)
typedef struct Esd_ResourceVariant
{
	// Resource type signature (ESD_RESOURCE_RES / _BMP / _FNT / _ANI, 0 = none)
	uint32_t Signature;
	// Plain resource info
	Esd_ResourceInfo Resource;
	// Specific resource info
	union
	{
		Esd_BitmapInfo Bitmap;
		Esd_FontInfo Font;
		Esd_AnimationInfo Animation;
	} Info;
	// Additional resource info (DXT1 layers, etc)
	union
	{
		Esd_BitmapInfo Bitmap;
	} AdditionalInfo;
	char File[ESD_RESOURCEVARIANT_FILE_MAX];
	char AdditionalFile[ESD_RESOURCEVARIANT_FILE_MAX + ESD_METADATA_BITMAP_ADDTLRESEXT_MAX]; // Also FramesFile
	char PaletteFile[ESD_RESOURCEVARIANT_FILE_MAX + ESD_METADATA_BITMAP_PALETTEFILEEXT_MAX]; // Also AtlasFile
} Esd_ResourceVariant;

ESD_TYPE(Esd_ResourceVariant *, Native = Pointer, Edit = Library)

/// Clears the Esd_ResourceVariant struct, releasing any associated resources
ESD_FUNCTION(Esd_ResourceVariant_Clear, DisplayName = "ESD ResourceVariant Clear", Category = EsdUtilities)
ESD_PARAMETER(resourceVariant, Type = Esd_ResourceVariant *)
ESD_CORE_EXPORT void Esd_ResourceVariant_Clear(Esd_ResourceVariant *resourceVariant);

/// Sets the filename and storage location and calls Esd_ResourceVariant_LoadMetadata, loading only the metadata file associated with the resource
/// Success can be checked by checking if `Signature` is non-zero
ESD_FUNCTION(Esd_ResourceVariant_SetFile, DisplayName = "ESD ResourceVariant SetFile", Category = EsdUtilities)
ESD_PARAMETER(resourceVariant, Type = Esd_ResourceVariant *)
ESD_PARAMETER(filename, Type = const char *)
ESD_PARAMETER(storageType, Type = Esd_ResourceType) // Enum for storage types: ESD_RESOURCE_FILE (SD), ESD_RESOURCE_FLASH (LittleFS), or ESD_RESOURCE_DIRECTFLASH
ESD_CORE_EXPORT void Esd_ResourceVariant_SetFile(Esd_ResourceVariant *resourceVariant, const char *filename, uint32_t storageType);

/// Loads the metadata for the resource, based on the values in `Resource`.
/// This function assumes that at minimum File (filename) and Type (ESD_RESOURCE_FILE (SD),
/// ESD_RESOURCE_FLASH (LittleFS), or ESD_RESOURCE_DIRECTFLASH) have been set.
/// If you use Esd_ResourceVariant_SetFile, do not call this function.
ESD_FUNCTION(Esd_ResourceVariant_LoadMetadata, DisplayName = "ESD ResourceVariant LoadMetadata", Category = EsdUtilities)
ESD_PARAMETER(resourceVariant, Type = Esd_ResourceVariant *)
ESD_PARAMETER(forceNow, Type = bool, Default = false) // Force loading all metadata now, instead of lazily loading
ESD_CORE_EXPORT void Esd_ResourceVariant_LoadMetadata(Esd_ResourceVariant *resourceVariant, bool forceNow);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ESD_RESOURCEVARIANT__H */

/* end of file */
