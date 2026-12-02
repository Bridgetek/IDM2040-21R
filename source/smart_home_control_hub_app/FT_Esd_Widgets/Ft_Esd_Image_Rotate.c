#include "Ft_Esd.h"
#include "Ft_Esd_Image_Rotate.h"
#include "Ft_Esd_Primitives.h"

ESD_METHOD(Ft_Esd_Image_Rotate_Render_Signal, Context = Ft_Esd_Image_Rotate)
void Ft_Esd_Image_Rotate_Render_Signal(Ft_Esd_Image_Rotate *context)
{
	int value =0;
	
	Ft_Esd_BitmapCell bitmapCell = context->BitmapCell(context->Owner);
	if (!bitmapCell.Info)
		return;

	if(context->Degree)
	{
		if(context->RotateAngle > 359 || context->RotateAngle<0)
			value =0;
		else
			value = (context->RotateAngle*182044/1000);
	}
	else
		value = context->RotateAngle;


	if (context->ScaleX != 65536 || context->ScaleY != 65536)
	{
		Ft_Esd_Render_BitmapRotate_Scaled(bitmapCell, context->Color, context->Widget.GlobalRect, value, context->ScaleX, context->ScaleY);
	}
	else
	{
		Ft_Esd_Render_BitmapRotate(bitmapCell, context->Color, context->Widget.GlobalRect, value);
	}
}
