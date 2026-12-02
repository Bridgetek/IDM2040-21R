#include "Ft_Esd_Label.h"
#include "Ft_Esd_Text.h"

ESD_METHOD(Ft_Esd_Label_UpdateWidth, Context = Ft_Esd_Label)
ESD_PARAMETER(fontInfo, Type = Esd_FontInfo *)
void Ft_Esd_Label_UpdateWidth(Ft_Esd_Label *context, Esd_FontInfo *fontInfo)
{
	if (context->AutoResize & ESD_AUTORESIZE_WIDTH)
	{
		int16_t width = Ft_Esd_TextWidth(fontInfo, context->Text(context->Owner));
		if (width >= 0)
			Ft_Esd_Widget_SetWidth(&context->Widget, width);
	}
}
