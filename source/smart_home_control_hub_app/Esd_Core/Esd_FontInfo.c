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

#include "Esd_FontInfo.h"

#ifndef NDEBUG
#define ESD_FONTINFO_DEBUG
#endif

#ifdef ESD_FONTINFO_DEBUG
#define esd_resourceinfo_printf(fmt, ...) eve_printf(fmt, ##__VA_ARGS__)
#else
#define esd_resourceinfo_printf(fmt, ...) eve_noop()
#endif

extern ESD_CORE_EXPORT EVE_HalContext *Esd_Host;
extern ESD_CORE_EXPORT Esd_GpuAlloc *Esd_GAlloc;

#define ESD_FONT_EXTENDED2_SIGNATURE 0x0200AAFFUL

// Rewrite the glyph address inside the loaded font block, and refresh the
// font metrics that are read from the block alongside it
static void rewriteGlyphAddr(EVE_HalContext *phost, Esd_FontInfo *fontInfo, uint32_t fontAddr, uint32_t glyphAddr)
{
	switch (fontInfo->Type)
	{
	case ESD_FONT_LEGACY: {
		fontInfo->FontHeight = EVE_Hal_rd32(phost, fontAddr + 140);
		esd_resourceinfo_printf("Set legacy glyph address to %i\n", (int)glyphAddr);
		EVE_Hal_wr32(phost, fontAddr + 144, glyphAddr);
		fontInfo->BitmapHandle = ESD_BITMAPHANDLE_INVALID;
		break;
	}
	case ESD_FONT_EXTENDED: {
		fontInfo->FontHeight = EVE_Hal_rd32(phost, fontAddr + 28);
		uint32_t signature = EVE_Hal_rd32(phost, fontAddr);
		if (signature != ESD_FONT_EXTENDED2_SIGNATURE)
		{
			esd_resourceinfo_printf("Set extended glyph address to %i\n", (int)glyphAddr);
			EVE_Hal_wr32(phost, fontAddr + 32, glyphAddr);
		}
		fontInfo->BitmapHandle = ESD_BITMAPHANDLE_INVALID;
		break;
	}
	}
	if (!fontInfo->BaseLine)
		fontInfo->BaseLine = fontInfo->FontHeight;
	if (!fontInfo->CapsHeight)
		fontInfo->CapsHeight = fontInfo->FontHeight;
	fontInfo->GlyphAddress = glyphAddr;
}

// Load a font that carries its glyph data appended directly after the font
// block in one resource (single-file fonts, used for BT82X custom fonts).
// The resource may be a relocatable asset (ESD_RESOURCE_ASSET, loaded through
// CMD_LOADASSET) or a plain raw or deflated blob; either way this assumes the
// contiguous [font block][glyph data] layout produced by the font converter.
// The glyph pointer inside an extended format 1 or legacy block is verified
// against the loaded address on every call and patched when it does not match,
// so the font survives allocator defragmentation moves. Extended format 2
// carries relocated pointers per glyph and has xPadding and leading at +32.
static uint32_t loadSingleFileFont(Esd_FontInfo *fontInfo)
{
	EVE_HalContext *phost = Esd_Host;
	bool loaded = false;

	uint32_t fontAddr = Esd_GpuAlloc_Get(Esd_GAlloc, fontInfo->FontResource.GpuHandle);
	if (fontAddr == GA_INVALID)
	{
		fontAddr = Esd_LoadResource(&fontInfo->FontResource, NULL);
		if (fontAddr == GA_INVALID)
			return GA_INVALID;
		// The font block header is read back directly below
		EVE_Cmd_waitFlush(phost);
		loaded = true;
	}

	uint32_t fontBlockSize = (fontInfo->Type == ESD_FONT_LEGACY) ? 148 : EVE_Hal_rd32(phost, fontAddr + 4);
	uint32_t glyphAddr = fontAddr + fontBlockSize;
	if (loaded || glyphAddr != fontInfo->GlyphAddress)
		rewriteGlyphAddr(phost, fontInfo, fontAddr, glyphAddr);

	return fontAddr;
}

ESD_CORE_EXPORT uint32_t Esd_LoadFont(Esd_FontInfo *fontInfo)
{
	uint32_t glyphAddr;

	if (fontInfo->Type != ESD_FONT_LEGACY && fontInfo->Type != ESD_FONT_EXTENDED)
	{
		return GA_INVALID;
	}

	// A single-file font carries its glyph data inside FontResource and leaves
	// GlyphResource zero-initialized. Both forms are supported on all chips
	if (!fontInfo->GlyphResource.RawSize && !fontInfo->GlyphResource.StorageSize)
		return loadSingleFileFont(fontInfo);

	// Load glyphs
	glyphAddr = Esd_LoadResource(&fontInfo->GlyphResource, NULL);
	if (glyphAddr != GA_INVALID)
	{
		// Load map
		uint32_t fontAddr;
		bool rewriteAddr;

		fontAddr = Esd_GpuAlloc_Get(Esd_GAlloc, fontInfo->FontResource.GpuHandle);
		if (fontAddr == GA_INVALID)
		{
			fontAddr = Esd_LoadResource(&fontInfo->FontResource, NULL);
			rewriteAddr = true;
		}
		else
		{
			rewriteAddr = (glyphAddr != fontInfo->GlyphAddress);
		}

		if (fontAddr == GA_INVALID)
		{
			// Failed to load font block, unload glyphs
			esd_resourceinfo_printf("Failed to load font block, free glyphs\n");
			Esd_FreeResource(&fontInfo->GlyphResource);
			return GA_INVALID;
		}

		if (rewriteAddr)
		{
			// Rewrite glyph address in the font block
			uint32_t format;
			(void)format;
			format = EVE_Hal_rd32(Esd_Host, fontAddr + ((fontInfo->Type == ESD_FONT_LEGACY) ? 128 : 8));
			rewriteGlyphAddr(Esd_Host, fontInfo, fontAddr, glyphAddr);

		}

		return fontAddr;
	}

	return GA_INVALID;
}

ESD_CORE_EXPORT void Esd_FontPersist(Esd_FontInfo *fontInfo)
{
	Esd_LoadFont(fontInfo);
}

/* end of file */
