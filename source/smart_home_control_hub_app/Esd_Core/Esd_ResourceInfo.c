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

#include "Esd_ResourceInfo.h"
#include "Esd_Context.h"

#ifndef NDEBUG
#define ESD_RESOURCEINFO_DEBUG
#endif

#ifdef ESD_RESOURCEINFO_DEBUG
#define esd_resourceinfo_printf(fmt, ...) eve_printf(fmt, ##__VA_ARGS__)
#else
#define esd_resourceinfo_printf(fmt, ...) \
	do                                    \
	{                                     \
	} while (false)
#endif

extern ESD_CORE_EXPORT EVE_HalContext *Esd_Host;
extern ESD_CORE_EXPORT Esd_GpuAlloc *Esd_GAlloc;

ESD_CORE_EXPORT size_t Esd_Sd_ReadFile(EVE_HalContext *phost, uint8_t *buffer, size_t size, const char *filename)
{
	/* EVE-filesystem analog of EVE_Util_readFile: stage the whole file into a temporary
	 * RAM_G buffer via CMD_FSREAD, then copy back to the host buffer. */
	if (!EVE_Hal_supportSdCard(phost))
		return 0; /* BT820+ only; silent so callers can fall through cleanly */
	size_t res = 0;
	uint32_t fileSize = EVE_CoCmd_fsSize(phost, filename);
	if (fileSize == 0 || fileSize == 0xFFFFFFFFu)
	{
		eve_printf_debug("Unable to open SD: %s\n", filename);
	}
	else
	{
		uint32_t readSize = (fileSize < (uint32_t)size) ? fileSize : (uint32_t)size;
		/* CMD_FSREAD dst must be 32-byte aligned; round the staging size up to 32 so a granular write can't overrun */
		Esd_GpuHandle handle = Esd_GpuAlloc_AlignedAlloc(Esd_GAlloc, (fileSize + 31u) & ~31u, GA_GC_FLAG, 32);
		uint32_t tmp = Esd_GpuAlloc_Get(Esd_GAlloc, handle);
		if (tmp != GA_INVALID)
		{
			if (EVE_CoCmd_fsRead(phost, tmp, filename) == 0)
			{
				EVE_Hal_rdMem(phost, buffer, tmp, readSize);
				res = readSize;
			}
			Esd_GpuAlloc_Free(Esd_GAlloc, handle);
		}
	}

	return res;
}

ESD_CORE_EXPORT void Esd_LoadResourceMetadata(Esd_ResourceInfo *resourceInfo, uint8_t *metadata)
{
	if (metadata && metadata[ESD_METADATA_SIGNATURE])
	{
		// Update compression and extracted size from metadata
		ESD_METADATA_SET(uint8_t, resourceInfo, Compressed, metadata[ESD_METADATA_COMPRESSION], resourceInfo->File);
		ESD_METADATA_SET(uint32_t, resourceInfo, RawSize, ESD_RD32_LE(metadata, ESD_METADATA_RAWSIZE), resourceInfo->File);
	}
}

#ifdef ESD_LITTLEFS_FLASH
ESD_CORE_EXPORT void Esd_ResourceInfo_LoadFlashAddressEx(Esd_ResourceInfo *resourceInfo, uint8_t *metadata)
{
	Esd_LittleFs_LoadFlashAddress(&resourceInfo->FlashAddress, resourceInfo->File, metadata);
	Esd_LoadResourceMetadata(resourceInfo, metadata);
}
#endif

ESD_CORE_EXPORT uint32_t Esd_LoadResourceEx(Esd_ResourceInfo *resourceInfo, uint8_t *metadata, uint32_t *imageFormat)
{
	EVE_HalContext *phost = Esd_GetHost();
	int32_t flashAddr = FA_INVALID;
	uint32_t addr;
	bool loaded;
	(void)phost;

	/* Caller must set metadata[0] = '\0' before the first call to indicate the
	 * metadata has not been read yet. It is left '\0' when no read was needed
	 * (e.g. a valid flash address was already cached), so a subsequent caller
	 * can reuse already-loaded metadata instead of re-reading the sidecar. */

	if (!resourceInfo)
	{
		esd_resourceinfo_printf("Resource info is NULL\n");
		return GA_INVALID;
	}

	if (!resourceInfo->Compressed && resourceInfo->Type == ESD_RESOURCE_DIRECTFLASH)
	{
		esd_resourceinfo_printf("Flash storage not supported on this platform\n");
		return GA_INVALID;
	}

	// Get address of specified handle
	addr = Esd_GpuAlloc_Get(Esd_GAlloc, resourceInfo->GpuHandle);
	if (addr != GA_INVALID)
	{
		return ESD_DL_RAM_G_ADDRESS(addr);
	}

	// Validate source
	switch (resourceInfo->Type)
	{
	case ESD_RESOURCE_FILE:
		if (!resourceInfo->File)
		{
			esd_resourceinfo_printf("Resource file name is NULL\n");
			return GA_INVALID;
		}
		break;
	case ESD_RESOURCE_PROGMEM:
		if (!resourceInfo->ProgMem)
		{
			esd_resourceinfo_printf("Resource program memory address is NULL\n");
			return GA_INVALID;
		}
		break;
	case ESD_RESOURCE_FLASH:
	case ESD_RESOURCE_DIRECTFLASH:
		if ((flashAddr = Esd_LittleFs_LoadFlashAddress(&resourceInfo->FlashAddress, resourceInfo->File, metadata)) == FA_INVALID)
		{
			esd_resourceinfo_printf("Resource flash address is invalid\n");
			return GA_INVALID;
		}
		break;
	case ESD_RESOURCE_SD:
		if (!EVE_Hal_supportSdCard(phost))
		{
			esd_resourceinfo_printf("Resource SD type requested but chip has no coprocessor SD support\n");
			return GA_INVALID;
		}
		if (!resourceInfo->File)
		{
			esd_resourceinfo_printf("Resource SD file name is NULL\n");
			return GA_INVALID;
		}
		break;
	}

	// Load metadata sidecar (host file, or EVE SD card via the coprocessor filesystem)
	if (metadata && (resourceInfo->Type == ESD_RESOURCE_FILE || ESD_RESOURCE_IS_SD(resourceInfo->Type)) && resourceInfo->File)
	{
		// Generate metafile name
		size_t nameLen = strlen(resourceInfo->File);
		if (nameLen + EVE_METADATA_FILE_EXT_LEN + 1 > 128)
			return GA_INVALID;
		char metaFile[128];
		strcpy_s(metaFile, sizeof(metaFile), resourceInfo->File);
		strcpy_s(&metaFile[nameLen], sizeof(metaFile) - nameLen, EVE_METADATA_FILE_EXT);

		// Try to load (EVE SD via CMD_FSREAD staging, host file via host filesystem)
		if (ESD_RESOURCE_IS_SD(resourceInfo->Type))
			Esd_Sd_ReadFile(phost, metadata, ESD_METADATA_MAX, metaFile);
		else
			EVE_Util_readFile(phost, metadata, ESD_METADATA_MAX, metaFile);
	}

	// Load metadata
	Esd_LoadResourceMetadata(resourceInfo, metadata);

	// Allocate gpu memory
	uint32_t allocSize = resourceInfo->RawSize;
	uint32_t allocFlags = (resourceInfo->Persistent ? 0 : GA_GC_FLAG)
	    | ((!resourceInfo->Compressed && ESD_RESOURCE_IS_FLASH(resourceInfo->Type)) ? GA_LOW_FLAG : 0);
	if (resourceInfo->Compressed == ESD_RESOURCE_ASSET)
	{
		/* CMD_LOADASSET requires a 64-byte aligned destination for animation objects
		 * (32 for fonts and images), and pads its output with zeros up to the next
		 * 32-byte boundary. Animation and font objects load through this path, so
		 * take the strictest alignment and round the size up to cover the padding. */
		allocSize = (allocSize + 31u) & ~31u;
		allocFlags |= GA_ALIGN_64;
	}
	resourceInfo->GpuHandle = Esd_GpuAlloc_Alloc(Esd_GAlloc, allocSize, allocFlags);
	addr = Esd_GpuAlloc_Get(Esd_GAlloc, resourceInfo->GpuHandle);
	if (addr == GA_INVALID)
	{
		return GA_INVALID;
	}

	// Flush the coprocessor before the load so any resulting fault is attributable to this resource.
	// If we cannot flush (the coprocessor already faulted or is stuck), skip the load attempt entirely.
	if (!EVE_Cmd_waitFlush(phost))
	{
		Esd_GpuAlloc_Free(Esd_GAlloc, resourceInfo->GpuHandle);
		return GA_INVALID;
	}
	phost->SuppressErrorOverlay = true; // Skip the debug error overlay; an isolated fault here is reset immediately below

	// Attempt to load
	loaded = false;
	switch (resourceInfo->Type)
	{
	case ESD_RESOURCE_FILE: {
		/* Route INFLATE/IMAGE/ASSET through the loader media fifo (OPT_MEDIAFIFO)
		 * so trailing bytes past the decoder's end-of-stream are dropped instead
		 * of being read back as coprocessor commands, defending against malformed
		 * or attacker-crafted runtime files. RAW writes directly to RAM_G and
		 * doesn't go through the decoder, no MEDIAFIFO needed. */
		uint32_t opts = Esd_Loader_setupMediaFifo(0);
		switch (resourceInfo->Compressed)
		{
		case ESD_RESOURCE_RAW:
			loaded = EVE_Util_loadRawFile(phost, addr, resourceInfo->File);
			break;
		case ESD_RESOURCE_DEFLATE:
			loaded = EVE_Util_loadInflateFile_ex(phost, addr, resourceInfo->File, opts);
			break;
		case ESD_RESOURCE_IMAGE:
			loaded = EVE_Util_loadImageFile_ex(phost, addr, resourceInfo->File, imageFormat, opts | OPT_NODL);
			break;
		case ESD_RESOURCE_ASSET:
			loaded = EVE_Util_loadAssetFile_ex(phost, addr, resourceInfo->File, opts); /* streams the .reloc via media fifo (or cocmd FIFO) to CMD_LOADASSET */
			break;
		}
		break;
	}
	case ESD_RESOURCE_PROGMEM: {
		/* PROGMEM gets the same defense: OTA/DFU-updated blobs or buffers
		 * cast through the PROGMEM API count as untrusted input. */
		uint32_t opts = Esd_Loader_setupMediaFifo(0);
		switch (resourceInfo->Compressed)
		{
		case ESD_RESOURCE_RAW:
			EVE_Hal_wrProgMem(phost, addr, resourceInfo->ProgMem, resourceInfo->StorageSize << 2);
			loaded = true;
			break;
		case ESD_RESOURCE_DEFLATE:
			loaded = EVE_CoCmd_inflate_progMem_ex(phost, addr, resourceInfo->ProgMem, resourceInfo->StorageSize << 2, opts);
			break;
		case ESD_RESOURCE_IMAGE:
			loaded = EVE_CoCmd_loadImage_progMem_ex(phost, addr, resourceInfo->ProgMem, resourceInfo->StorageSize << 2, imageFormat, opts | OPT_NODL);
			break;
		case ESD_RESOURCE_ASSET:
			loaded = EVE_CoCmd_loadAsset_progMem_ex(phost, addr, resourceInfo->ProgMem, resourceInfo->StorageSize << 2, opts); /* streams the .reloc via media fifo (or cocmd FIFO) to CMD_LOADASSET */
			break;
		}
		break;
	}
	case ESD_RESOURCE_SD: {
		/* EVE coprocessor SD card: filename-addressed via the EVE filesystem (no LittleFS resolution) */
		switch (resourceInfo->Compressed)
		{
		case ESD_RESOURCE_RAW:
			loaded = (EVE_CoCmd_fsRead(phost, addr, resourceInfo->File) == 0); /* CMD_FSREAD */
			break;
		case ESD_RESOURCE_DEFLATE:
			loaded = (EVE_CoCmd_inflate_fs(phost, addr, resourceInfo->File, 0) == 0); /* CMD_FSSOURCE + CMD_INFLATE2 */
			break;
		case ESD_RESOURCE_IMAGE:
			loaded = (EVE_CoCmd_loadImage_fs(phost, addr, resourceInfo->File, 0, imageFormat, NULL, NULL, NULL, NULL) == 0); /* CMD_FSSOURCE + CMD_LOADIMAGE */
			break;
		case ESD_RESOURCE_ASSET:
			loaded = (EVE_CoCmd_loadAsset_fs(phost, addr, resourceInfo->File, 0) == 0); /* CMD_FSSOURCE + CMD_LOADASSET */
			break;
		}
		break;
	}
	}

	if (!loaded)
	{
		// Load failed. The FIFO was flushed clean before the attempt, so a coprocessor fault here
		// is isolated to this resource; reset to recover so later loads and rendering still work.
		if (phost->CmdFault)
			Esd_ResetCoprocessor(Esd_CurrentContext);
		Esd_GpuAlloc_Free(Esd_GAlloc, resourceInfo->GpuHandle);
		addr = GA_INVALID;
	}
	phost->SuppressErrorOverlay = false; // Load attempt done; re-enable the debug error overlay for the rest of the frame

	// Return address if we found it
	if (addr != GA_INVALID)
	{
		return ESD_DL_RAM_G_ADDRESS(addr);
	}

	/*
	// May be implemented by the calling function on GA_INVALID result
#ifdef EVE_FLASH_AVAILABLE
	// If flash source, we can use directly from flash (if supported)
	if (supportDirectFlash && resourceInfo->Type == ESD_RESOURCE_FLASH)
	{
	    if (flashAddr != FA_INVALID)
	        return ESD_DL_FLASH_ADDRESS(flashAddr);
	}
#endif
	*/

	// Fail to load
	return GA_INVALID;
}

ESD_CORE_EXPORT uint32_t Esd_LoadResource(Esd_ResourceInfo *resourceInfo, uint32_t *imageFormat)
{
	uint8_t metadata[ESD_METADATA_MAX];
	metadata[ESD_METADATA_SIGNATURE] = '\0';
	return Esd_LoadResourceEx(resourceInfo, metadata, imageFormat);
}

ESD_CORE_EXPORT void Esd_FreeResource(Esd_ResourceInfo *resourceInfo)
{
	if (!resourceInfo)
		return;

	Esd_GpuAlloc_Free(Esd_GAlloc, resourceInfo->GpuHandle);
	resourceInfo->GpuHandle.Id = GA_HANDLE_INVALID.Id;
#ifdef ESD_LITTLEFS_FLASH
	resourceInfo->FlashAddress = FA_INVALID;
#endif
}

ESD_CORE_EXPORT void Esd_ResourcePersist(Esd_ResourceInfo *resourceInfo)
{
	Esd_LoadResource(resourceInfo, false);
}

/* end of file */
