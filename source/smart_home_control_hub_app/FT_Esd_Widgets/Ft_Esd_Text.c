#include "Ft_Esd_Text.h"

typedef struct
{
	Esd_FontInfo *Info;
	uint32_t Address;
	uint32_t Id;
	uint32_t Seq;
	uint16_t BaseLine;
	uint16_t CapsHeight;
} Ft_Esd_TextMetrics;

static Ft_Esd_TextMetrics s_TextMetrics[8];
static unsigned int s_NextTextMetrics;

uint16_t Ft_Esd_GetFontCapsHeight(Esd_FontInfo *fontInfo)
{
	if (!fontInfo || fontInfo->Type == ESD_FONT_ROM)
		return Esd_GetFontCapsHeight(fontInfo);
	EVE_HalContext *phost = Esd_GetHost();
	uint32_t addr = Esd_LoadFont(fontInfo);
	if (addr == GA_INVALID)
		return Esd_GetFontCapsHeight(fontInfo);
	for (unsigned int i = 0; i < 8; ++i)
	{
		Ft_Esd_TextMetrics *cached = &s_TextMetrics[i];
		if (cached->Info == fontInfo && cached->Address == addr
		    && cached->Id == fontInfo->FontResource.GpuHandle.Id
		    && cached->Seq == fontInfo->FontResource.GpuHandle.Seq)
		{
			fontInfo->BaseLine = cached->BaseLine;
			fontInfo->CapsHeight = cached->CapsHeight;
			return cached->CapsHeight;
		}
	}
	// Read only after any queued resource upload or relocation has completed.
	if (!EVE_Cmd_waitFlush(phost))
		return Esd_GetFontCapsHeight(fontInfo);
	uint32_t signature = EVE_Hal_rd32(phost, addr);
	bool extended = signature == 0x0100AAFFUL;
	uint16_t baseline = Esd_GetFontBaseLine(fontInfo);
	uint16_t capsHeight = Esd_GetFontCapsHeight(fontInfo);
	if (signature == 0x0200AAFFUL)
	{
		// Extended Format 2's native baseline is already in glyph coordinates.
		baseline = EVE_Hal_rd16(phost, addr + 42);
	}
	else
	{
		uint32_t format = EVE_Hal_rd16(phost, addr + (extended ? 8 : 128));
		uint32_t stride = EVE_Hal_rd32(phost, addr + (extended ? 16 : 132));
		uint32_t width = EVE_Hal_rd32(phost, addr + (extended ? 24 : 136));
		uint32_t height = EVE_Hal_rd32(phost, addr + (extended ? 28 : 140));
		unsigned int bits = format == L1 ? 1 : (format == L4 ? 4 : (format == L8 ? 8 : 0));
		// Packed luminance glyphs can be measured directly. Keep converter metrics
		// for compressed/ASTC glyphs, which cannot be scanned as luminance bytes.
		if (bits && width && height && height <= 2047 && width <= 2047
		    && stride >= (width * bits + 7) / 8)
		{
			static const char reference[] = "HXEIMN0123456789";
			uint32_t count = extended ? EVE_Hal_rd32(phost, addr + 36) : 128;
			uint32_t size = extended ? EVE_Hal_rd32(phost, addr + 4) : 148;
			for (unsigned int i = 0; reference[i]; ++i)
			{
				uint32_t cp = (unsigned char)reference[i];
				uint32_t glyph;
				if (cp >= count)
					continue;
				if (extended)
				{
					uint32_t entry = 40 + (count / 128) * 4 + (cp / 128) * 4;
					if (size < 40 || !count || count > 0x110000 || (count & 127) || entry > size - 4)
						break;
					uint32_t offset = EVE_Hal_rd32(phost, addr + entry);
					if (offset >= size || (cp & 127) >= size - offset
					    || !EVE_Hal_rd8(phost, addr + offset + (cp & 127)))
						continue;
					uint32_t page = EVE_Hal_rd32(phost, addr + 40 + (cp / 128) * 4);
					glyph = EVE_Hal_rd32(phost, addr + 32) + page + (cp & 127) * stride * height;
				}
				else
				{
					if (cp < fontInfo->FirstChar || !EVE_Hal_rd8(phost, addr + cp))
						continue;
					glyph = EVE_Hal_rd32(phost, addr + 144) + (cp - fontInfo->FirstChar) * stride * height;
				}
				uint32_t first = height;
				uint32_t last = 0;
				uint32_t bytes = (width * bits + 7) / 8;
				for (uint32_t row = 0; row < height; ++row)
				{
					uint8_t data[64];
					bool ink = false;
					for (uint32_t col = 0; col < bytes && !ink;)
					{
						uint32_t length = bytes - col;
						if (length > sizeof(data))
							length = sizeof(data);
						EVE_Hal_rdMem(phost, data, glyph + row * stride + col, length);
						for (uint32_t j = 0; j < length; ++j)
						{
							uint8_t value = data[j];
							if (col + j == bytes - 1 && ((width * bits) & 7))
								value &= 0xFF << (8 - ((width * bits) & 7));
							ink |= value != 0;
						}
						col += length;
					}
					if (ink)
					{
						if (first == height)
							first = row;
						last = row + 1;
					}
				}
				if (first < last)
				{
					baseline = (uint16_t)last;
					capsHeight = (uint16_t)(last - first);
					break;
				}
			}
		}
	}
	fontInfo->BaseLine = baseline;
	fontInfo->CapsHeight = capsHeight;
	Ft_Esd_TextMetrics *cached = &s_TextMetrics[s_NextTextMetrics++ % 8];
	cached->Info = fontInfo;
	cached->Address = addr;
	cached->Id = fontInfo->FontResource.GpuHandle.Id;
	cached->Seq = fontInfo->FontResource.GpuHandle.Seq;
	cached->BaseLine = baseline;
	cached->CapsHeight = capsHeight;
	return capsHeight;
}

static uint32_t Ft_Esd_TextCodePoint(const unsigned char **text)
{
	const unsigned char *s = *text;
	uint32_t cp = *s++;
	unsigned int extra;
	uint32_t minimum;
	if (cp < 0x80)
	{
		*text = s;
		return cp;
	}
	if (cp >= 0xC2 && cp <= 0xDF)
	{
		extra = 1;
		minimum = 0x80;
		cp &= 0x1F;
	}
	else if (cp >= 0xE0 && cp <= 0xEF)
	{
		extra = 2;
		minimum = 0x800;
		cp &= 0x0F;
	}
	else if (cp >= 0xF0 && cp <= 0xF4)
	{
		extra = 3;
		minimum = 0x10000;
		cp &= 7;
	}
	else
	{
		*text = s;
		return 0xFFFD;
	}
	*text = s;
	while (extra--)
	{
		if ((*s & 0xC0) != 0x80)
			return 0xFFFD;
		cp = (cp << 6) | (*s++ & 0x3F);
	}
	*text = s;
	return cp < minimum || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF) ? 0xFFFD : cp;
}

int16_t Ft_Esd_TextWidth(Esd_FontInfo *fontInfo, const char *s)
{
	EVE_HalContext *phost = Esd_GetHost();
	uint32_t addr;
	if (!fontInfo)
		return -1;
	if (!s || !*s)
		return 0;
	if (fontInfo->Type == ESD_FONT_ROM)
		addr = EVE_Hal_romFontAddress(phost, ((Esd_RomFontInfo *)(void *)fontInfo)->RomFont);
	else
		addr = Esd_LoadFont(fontInfo);
	if (addr == GA_INVALID)
		return -1;

	uint32_t signature = EVE_Hal_rd32(phost, addr);
	bool extended = signature == 0x0100AAFFUL || signature == 0x0200AAFFUL;
	bool extended2 = signature == 0x0200AAFFUL;
	uint32_t count = extended ? EVE_Hal_rd32(phost, addr + 36) : 128;
	uint32_t size = extended ? EVE_Hal_rd32(phost, addr + 4) : 148;
	if (extended && (!count || (count & 127) || count > 0x110000 || size < 40))
		return -1;
	// BT820's BIN flag treats newline as a character. Older targets always split lines.
	bool binary = false;
	const unsigned char *text = (const unsigned char *)s;
	int64_t lineWidth = 0;
	int64_t maxWidth = 0;
	uint32_t previous = 0xFFFFFFFFUL;
	while (*text)
	{
		uint32_t cp = extended ? Ft_Esd_TextCodePoint(&text) : *text++;
		if (cp == '\n' && !binary)
		{
			if (lineWidth > maxWidth)
				maxWidth = lineWidth;
			lineWidth = 0;
			previous = 0xFFFFFFFFUL;
			continue;
		}
		if (cp >= count)
		{
			previous = 0xFFFFFFFFUL;
			continue;
		}
		if (!extended)
			lineWidth += EVE_Hal_rd8(phost, addr + cp);
		else if (!extended2)
		{
			uint32_t entry = 40 + (count / 128) * 4 + (cp / 128) * 4;
			if (entry > size - 4)
				return -1;
			uint32_t offset = EVE_Hal_rd32(phost, addr + entry);
			if (offset >= size || (cp & 127) >= size - offset)
				return -1;
			lineWidth += EVE_Hal_rd8(phost, addr + offset + (cp & 127));
		}
		else
		{
			// Extended Format 2 contains relocated page and character pointers.
			uint32_t entry = 44 + (cp / 128) * 4;
			if (entry > size - 4)
				return -1;
			uint32_t page = EVE_Hal_rd32(phost, addr + entry);
			uint32_t cd = page ? EVE_Hal_rd32(phost, page + (cp & 127) * 4) : 0;
			if (!cd)
			{
				previous = 0xFFFFFFFFUL;
				continue;
			}
			lineWidth += EVE_Hal_rd32(phost, cd + 4);
			if (previous != 0xFFFFFFFFUL)
			{
				// Sorted kerning pairs give a signed adjustment for the preceding code point.
				uint32_t pair = cd + 8;
				uint32_t code = EVE_Hal_rd32(phost, pair);
				while (code < previous)
				{
					pair += 8;
					code = EVE_Hal_rd32(phost, pair);
				}
				if (code == previous)
					lineWidth += (int32_t)EVE_Hal_rd32(phost, pair + 4);
			}
		}
		previous = cp;
	}
	if (lineWidth > maxWidth)
		maxWidth = lineWidth;
	return maxWidth > 32767 ? 32767 : (int16_t)maxWidth;
}

void Ft_Esd_RenderTextCaps(int16_t x, int16_t y, Esd_FontInfo *fontInfo, uint16_t options, bool bottom, const char *s)
{
	EVE_HalContext *phost = Esd_GetHost();
	uint8_t font = Esd_CoDl_SetupFont(fontInfo);
	if (font == ESD_BITMAPHANDLE_INVALID)
		return;

	// ROM font descriptors use the cell height for both metrics. Preserve
	// their existing native alignment, including BT820 ROM-font centering.
	if (fontInfo->Type == ESD_FONT_ROM)
	{
		if (bottom && !(options & OPT_CENTERY))
			y -= Esd_GetFontHeight(fontInfo);
		EVE_CoCmd_text(phost, x, y, font, options, s);
		return;
	}

	// Convert a top/center/bottom capital-height anchor to the text baseline.
	int32_t baselineY = y;
	uint16_t capsHeight = Ft_Esd_GetFontCapsHeight(fontInfo);
	if (options & OPT_CENTERY)
		baselineY += capsHeight - (capsHeight >> 1);
	else if (!bottom)
		baselineY += capsHeight;
	options &= ~OPT_CENTERY;

	// Legacy and Extended Format 1 have no native baseline field.
	EVE_CoCmd_text(phost, x, (int16_t)(baselineY - Esd_GetFontBaseLine(fontInfo)), font, options, s);
}
