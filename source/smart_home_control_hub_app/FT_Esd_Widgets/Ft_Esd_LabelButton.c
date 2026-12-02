#include "Ft_Esd.h"
#include "Ft_Esd_LabelButton.h"
#include "Ft_Esd_Text.h"

ESD_METHOD(Ft_Esd_LabelButton_GetOptionUpdatePosition, Context = Ft_Esd_LabelButton, Type = Ft_CoPro_Opt)
ft_uint16_t Ft_Esd_LabelButton_GetOptionUpdatePosition(Ft_Esd_LabelButton *context)
{
	ft_uint16_t op = 0;
	void *owner = context->Owner;

	ft_uint16_t hOps = context->AlignX(owner);
	ft_bool_t isHRight = hOps & OPT_ALIGN_RIGHT;
	ft_bool_t isHCenter = hOps & OPT_ALIGN_CENTER;
	ft_bool_t isHLeft = !isHRight & !isHCenter;

	if (isHLeft)
	{
		context->X = context->Widget.GlobalX;
	}
	else if (isHRight)
	{
		context->X = context->Widget.GlobalX + context->Widget.GlobalWidth;
		op |= OPT_RIGHTX;
	}
	else // if (isHCenter)
	{
		context->X = context->Widget.GlobalX + ((context->Widget.GlobalWidth + 1) >> 1);
		op |= OPT_CENTERX;
	}

	ft_uint16_t vOps = context->AlignY(owner);
	ft_bool_t isVBottom = vOps & OPT_ALIGN_BOTTOM;
	ft_bool_t isVCenter = vOps & OPT_ALIGN_CENTER;
	ft_bool_t isVTop = !isVBottom & !isVCenter;
	if (isVTop)
	{
		context->Y = context->Widget.GlobalY;
	}
	else if (isVBottom)
	{
		context->Y = context->Widget.GlobalY + context->Widget.GlobalHeight;
	}
	else // if (isVCenter)
	{
		context->Y = context->Widget.GlobalY + ((context->Widget.GlobalHeight + 1) >> 1);
		op |= OPT_CENTERY;
	}

	return op;
}

ESD_METHOD(Ft_Esd_LabelButton_RenderText, Context = Ft_Esd_LabelButton)
ESD_PARAMETER(fontInfo, Type = Esd_FontInfo *)
void Ft_Esd_LabelButton_RenderText(Ft_Esd_LabelButton *context, Esd_FontInfo *fontInfo)
{
	// Generated function arguments may be evaluated before the options getter.
	// Update coordinates before reading X/Y rather than relying on that getter's side effect.
	uint16_t options = Ft_Esd_LabelButton_GetOptionUpdatePosition(context);
	bool bottom = (context->AlignY(context->Owner) & OPT_ALIGN_BOTTOM) != 0;
	Ft_Esd_RenderTextCaps(context->X, context->Y, fontInfo, options, bottom, context->Text(context->Owner));
}

ESD_METHOD(Ft_Esd_LabelButton_UpdateWidth, Context = Ft_Esd_LabelButton)
ESD_PARAMETER(fontInfo, Type = Esd_FontInfo *)
void Ft_Esd_LabelButton_UpdateWidth(Ft_Esd_LabelButton *context, Esd_FontInfo *fontInfo)
{
	if (context->AutoResize(context->Owner) & ESD_AUTORESIZE_WIDTH)
	{
		int16_t width = Ft_Esd_TextWidth(fontInfo, context->Text(context->Owner));
		if (width >= 0)
			Ft_Esd_Widget_SetWidth(&context->Widget, width);
	}
}
