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

#include "Esd_ResourceVariant.h"

#include "Esd_Context.h"

/* Case-insensitive check that `file` ends with `ext` (ext given lowercase). */
static bool Esd_ResourceVariant_HasExtCI(const char *file, const char *ext)
{
	size_t fl = strlen(file);
	size_t el = strlen(ext);
	if (fl < el)
		return false;
	const char *p = file + (fl - el);
	for (size_t k = 0; k < el; ++k)
	{
		char a = p[k];
		if (a >= 'A' && a <= 'Z')
			a = (char)(a + ('a' - 'A'));
		if (a != ext[k])
			return false;
	}
	return true;
}

void Esd_ResourceVariant_Clear(Esd_ResourceVariant *resourceVariant)
{
	if (!resourceVariant)
		return;

	// WONTFIX: Release RAM_G resources
	// Not really necessary, since we disable Persistent by default, RAM_G will always be dropped on next frame
	// Otherwise, we need to enable the GC flag here on any allocation that's known in the resource info

	// Erase Resource and Signature values
	resourceVariant->Signature = 0;
	resourceVariant->Resource = (Esd_ResourceInfo) { 0 };
}

void Esd_ResourceVariant_SetFile(Esd_ResourceVariant *resourceVariant, const char *filename, uint32_t storageType)
{
	// Erase Resource and Signature values
	Esd_ResourceVariant_Clear(resourceVariant);

	if (!resourceVariant || !filename)
		return;

	// Set filename and storage type
	strcpy_s(resourceVariant->File, sizeof(resourceVariant->File), filename);
	resourceVariant->Resource.File = resourceVariant->File;
	resourceVariant->Resource.Type = storageType;

	// Load metadata without force
	Esd_ResourceVariant_LoadMetadata(resourceVariant, false);
}

void Esd_ResourceVariant_LoadMetadata(Esd_ResourceVariant *resourceVariant, bool forceNow)
{
	if (!resourceVariant)
		return;
	resourceVariant->Signature = 0;
	uint8_t metadata[ESD_METADATA_MAX];
	metadata[ESD_METADATA_SIGNATURE] = '\0';
	if (resourceVariant->Resource.File && resourceVariant->Resource.File != resourceVariant->File)
	{
		// Copy file name from user provided pointer to our own static buffer
		strcpy_s(resourceVariant->File, sizeof(resourceVariant->File), resourceVariant->Resource.File);
	}
	resourceVariant->Resource.File = resourceVariant->File;

	if (ESD_RESOURCE_IS_FLASH(resourceVariant->Resource.Type))
	{
		// LittleFS flash: resolve the flash address and read metadata from flash
		Esd_ResourceInfo_LoadFlashAddressEx(&resourceVariant->Resource, metadata);
	}
	else if (resourceVariant->Resource.Type == ESD_RESOURCE_FILE)
	{
		// Host filesystem: read "<File>.esdm" directly
		size_t nameLen = strlen(resourceVariant->File);
		char metaFile[128];
		if (nameLen + EVE_METADATA_FILE_EXT_LEN + 1 <= sizeof(metaFile))
		{
			strcpy_s(metaFile, sizeof(metaFile), resourceVariant->File);
			strcpy_s(&metaFile[nameLen], sizeof(metaFile) - nameLen, EVE_METADATA_FILE_EXT);
			EVE_Util_readFile(Esd_Host, metadata, ESD_METADATA_MAX, metaFile);
			Esd_LoadResourceMetadata(&resourceVariant->Resource, metadata);
		}
	}
	else if (ESD_RESOURCE_IS_SD(resourceVariant->Resource.Type))
	{
		// EVE SD card: read "<File>.esdm" through the coprocessor filesystem
		size_t nameLen = strlen(resourceVariant->File);
		char metaFile[128];
		if (nameLen + EVE_METADATA_FILE_EXT_LEN + 1 <= sizeof(metaFile))
		{
			strcpy_s(metaFile, sizeof(metaFile), resourceVariant->File);
			strcpy_s(&metaFile[nameLen], sizeof(metaFile) - nameLen, EVE_METADATA_FILE_EXT);
			Esd_Sd_ReadFile(Esd_Host, metadata, ESD_METADATA_MAX, metaFile);
			Esd_LoadResourceMetadata(&resourceVariant->Resource, metadata);
		}
	}

	/* metadata[ESD_METADATA_SIGNATURE] == '\0' is the "no sidecar" marker (set at the top
	 * and left in place by EVE_Util_readFile / Esd_Sd_ReadFile when the file is missing).
	 * The remaining signature bytes are not guaranteed zero, so read the full uint32 only
	 * once the first byte confirms a sidecar was actually loaded. Matches the gating in
	 * Esd_LoadResourceMetadata. */
	uint32_t signature = metadata[ESD_METADATA_SIGNATURE]
	    ? ESD_RD32_LE(metadata, ESD_METADATA_SIGNATURE)
	    : 0;
	resourceVariant->Signature = signature;

	if (signature == 0)
	{
		// No .esdm sidecar. ResourceVariant still loads bare PNG/JPEG files (e.g. an
		// asset-browser preview), recognized by extension, via coprocessor decode.
		// The dimensions aren't known until after the decode, so the destination is
		// sized for the worst case (largest supported bitmap); the real format,
		// dimensions, stride and any embedded palette are filled in by the decode
		// (Esd_LoadBitmapEx -> Esd_BitmapInfo_FromCoCmd), which truncates to the
		// actual size. Works from host (ESD_RESOURCE_FILE) and EVE SD (ESD_RESOURCE_SD).
		bool isPng = Esd_ResourceVariant_HasExtCI(resourceVariant->File, ".png");
		bool isJpeg = Esd_ResourceVariant_HasExtCI(resourceVariant->File, ".jpg")
		    || Esd_ResourceVariant_HasExtCI(resourceVariant->File, ".jpeg");
		/* SD on non-BT820 can't be read; leave Signature=0 instead of a "loaded" empty tile. */
		bool sourceUsable = !(ESD_RESOURCE_IS_SD(resourceVariant->Resource.Type)
		    && !EVE_Hal_supportSdCard(Esd_Host));
		if ((isPng || isJpeg) && sourceUsable)
		{
			// Identity only. Dimensions, stride, size and any palette are unknown until
			// the decode: Esd_LoadBitmapEx allocates the worst case for a zero-size image
			// decode, and Esd_BitmapInfo_FromCoCmd fills them in and truncates afterward.
			resourceVariant->Info.Bitmap = (Esd_BitmapInfo){ ESD_BITMAP_DEFAULTS };
			resourceVariant->Info.Bitmap.File = resourceVariant->File;
			resourceVariant->Info.Bitmap.Type = resourceVariant->Resource.Type;
			resourceVariant->Info.Bitmap.Format = isPng ? PNG : JPEG;
			resourceVariant->Info.Bitmap.Compressed = ESD_RESOURCE_IMAGE;
			resourceVariant->Signature = ESD_RESOURCE_BMP;
		}
		return;
	}

	// The palette / additional filename is the resource filename with its
	// extension (extLen characters) stripped, then the suffix appended.
	uint8_t extLen = metadata[ESD_METADATA_EXTLEN];
	size_t nameLen = strlen(resourceVariant->File);
	size_t baseLen = (extLen <= nameLen) ? (nameLen - extLen) : nameLen;

	switch (signature)
	{
	case ESD_RESOURCE_RES: {
		// Nothing more to do
		break;
	}
	case ESD_RESOURCE_BMP: {
		// Load bitmap info
		// Erase previous to defaults
		resourceVariant->Info.Bitmap = (Esd_BitmapInfo) { ESD_BITMAP_DEFAULTS };
		// Copy parameters from Esd_ResourceInfo
		resourceVariant->Info.Bitmap.File = resourceVariant->File;
#ifdef ESD_LITTLEFS_FLASH
		resourceVariant->Info.Bitmap.FlashAddress = resourceVariant->Resource.FlashAddress; // VERIFY: Check if this doesn't skip over loading palette
#endif
		resourceVariant->Info.Bitmap.Type = resourceVariant->Resource.Type;
		resourceVariant->Info.Bitmap.Persistent = resourceVariant->Resource.Persistent; // This may cause RAM_G leaks if set to true!
		// Handle the additional bitmap info struct
		if (metadata[ESD_METADATA_BITMAP_ADDTLRESEXT])
		{
			// Copy primary structure to additional, so settings match
			resourceVariant->AdditionalInfo.Bitmap = resourceVariant->Info.Bitmap;
			// Link the additional bitmap info structure
			resourceVariant->Info.Bitmap.AdditionalInfo = &resourceVariant->AdditionalInfo.Bitmap;
			// Generate additional file name (strip extension, append suffix)
			strcpy_s(resourceVariant->AdditionalFile, sizeof(resourceVariant->AdditionalFile), resourceVariant->File);
			strcpy_s(&resourceVariant->AdditionalFile[baseLen], sizeof(resourceVariant->AdditionalFile) - baseLen, (const char *)&metadata[ESD_METADATA_BITMAP_ADDTLRESEXT]);
			resourceVariant->AdditionalInfo.Bitmap.File = resourceVariant->AdditionalFile;
#ifdef ESD_LITTLEFS_FLASH
			resourceVariant->Info.Bitmap.FlashAddress = FA_INVALID;
#endif
		}
		// Handle palette filename (strip extension, append suffix)
		if (metadata[ESD_METADATA_BITMAP_PALETTEFILEEXT])
		{
			strcpy_s(resourceVariant->PaletteFile, sizeof(resourceVariant->PaletteFile), resourceVariant->File);
			strcpy_s(&resourceVariant->PaletteFile[baseLen], sizeof(resourceVariant->PaletteFile) - baseLen, (const char *)&metadata[ESD_METADATA_BITMAP_PALETTEFILEEXT]);
			resourceVariant->Info.Bitmap.PaletteFile = resourceVariant->PaletteFile;
		}
		// Load bitmap info metadata
		Esd_LoadBitmapMetadata(&resourceVariant->Info.Bitmap, metadata);
		if (forceNow && ESD_RESOURCE_IS_FLASH(resourceVariant->Info.Bitmap.Type))
		{
			// Flash assets only: eagerly resolve the LittleFS flash addresses (bitmap block, palette, additional
			// layers). For host-file and EVE-SD sources this LittleFS lookup would query the wrong filesystem by
			// name and could overwrite the already-parsed sidecar metadata, so it is skipped; their data and
			// palette/additional sidecars load lazily by name through the file/SD paths.
			Esd_BitmapInfo_LoadFlashAddressEx(&resourceVariant->Info.Bitmap, metadata); // Load palette flash address, if any
			if (resourceVariant->Info.Bitmap.AdditionalInfo) // Load additional bitmap flash addresses, if any
				Esd_BitmapInfo_LoadFlashAddress(resourceVariant->Info.Bitmap.AdditionalInfo);
		}
		break;
	}
	case ESD_RESOURCE_FNT: {
		// TODO: Implement dynamic font loading in Esd_FontInfo
		resourceVariant->Info.Font = (Esd_FontInfo) { 0 }; // TODO: ESD_FONT_DEFAULTS
		break;
	}
	case ESD_RESOURCE_ANI: {
		resourceVariant->Info.Animation = (Esd_AnimationInfo) {
			.Object = { ESD_RESOURCE_DEFAULTS },
			.Frames = { ESD_RESOURCE_DEFAULTS },
			.Atlas = { ESD_RESOURCE_DEFAULTS },
		}; // TODO: ESD_ANIMATION_DEFAULTS
		// Copy parameters from Esd_ResourceInfo
		resourceVariant->Info.Animation.Object = resourceVariant->Resource;
		resourceVariant->Info.Animation.Frames = resourceVariant->Resource;
		resourceVariant->Info.Animation.Atlas = resourceVariant->Resource;
		// Files are named as follows, extensions are followed strictly here
		// There's only one metadata file that sets up the remaining objects
		// - filename.anim.object.esdm
		// - filename.anim.object
		// - filename.anim.frames
		// - filename.anim.atlas
		if (nameLen >= 6)
		{
			strcpy_s(resourceVariant->AdditionalFile, sizeof(resourceVariant->AdditionalFile), resourceVariant->File);
			strcpy_s(resourceVariant->PaletteFile, sizeof(resourceVariant->PaletteFile), resourceVariant->File);
			strcpy_s(&resourceVariant->AdditionalFile[nameLen - 6], sizeof(resourceVariant->AdditionalFile) - (nameLen - 6), "frames");
			strcpy_s(&resourceVariant->PaletteFile[nameLen - 6], sizeof(resourceVariant->PaletteFile) - (nameLen - 6), "atlas");
			resourceVariant->Info.Animation.Frames.File = resourceVariant->AdditionalFile;
			resourceVariant->Info.Animation.Atlas.File = resourceVariant->PaletteFile;
		}
#ifdef ESD_LITTLEFS_FLASH
		resourceVariant->Info.Animation.Frames.FlashAddress = FA_INVALID;
		resourceVariant->Info.Animation.Atlas.FlashAddress = FA_INVALID;
#endif
		if (forceNow)
		{
			Esd_LoadAnimationEx(&resourceVariant->Info.Animation, metadata);
		}
#ifdef ESD_LITTLEFS_FLASH
		else
		{
			// Reset the cached flash address so the metadata (and the load-time offset checks) reload on next use.
			// Guarded: only a distinct field under LittleFS; otherwise FlashAddress aliases Object.File and this
			// would clobber the object filename for host-file and EVE-SD animations.
			resourceVariant->Info.Animation.Object.FlashAddress = FA_INVALID;
		}
#endif
		break;
	}
	}
}

/* end of file */
