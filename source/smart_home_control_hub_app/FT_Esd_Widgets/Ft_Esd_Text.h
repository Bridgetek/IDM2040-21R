#ifndef FT_ESD_TEXT_H
#define FT_ESD_TEXT_H

#include "Ft_Esd.h"

// The supplied position anchors the capital-height box; descenders may extend below it.
ESD_RENDER(Ft_Esd_RenderTextCaps, Type = void, Include = "Ft_Esd_Text.h", Category = _GroupHidden)
ESD_PARAMETER(x, Type = int16_t, Default = 0)
ESD_PARAMETER(y, Type = int16_t, Default = 0)
ESD_PARAMETER(fontInfo, Type = Esd_FontInfo *)
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(bottom, Type = bool, Default = false)
ESD_PARAMETER(s, Type = const char *, Default = "Text")
void Ft_Esd_RenderTextCaps(int16_t x, int16_t y, Esd_FontInfo *fontInfo, uint16_t options, bool bottom, const char *s);

// Returns the widest line's advance in pixels, or -1 when the font cannot be loaded.
int16_t Ft_Esd_TextWidth(Esd_FontInfo *fontInfo, const char *s);

// Use glyph-space metrics for converted fonts whose JSON uses a different origin.
ESD_FUNCTION(Ft_Esd_GetFontCapsHeight, Type = uint16_t, Include = "Ft_Esd_Text.h", Category = _GroupHidden)
ESD_PARAMETER(fontInfo, Type = Esd_FontInfo *)
uint16_t Ft_Esd_GetFontCapsHeight(Esd_FontInfo *fontInfo);

#endif
