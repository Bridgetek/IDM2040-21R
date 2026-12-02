#include "Ft_Esd.h"
#include "Ft_Esd_Math.h"
#include "Ft_Esd_ScrollingText.h"

ESD_METHOD(Ft_Esd_ScrollingTextCheckValue, Type = int, Context = Ft_Esd_ScrollingText)
ESD_PARAMETER(x, Type = int, Default = 0)
ESD_PARAMETER(fontBaseLine, Type = int, Default = 0)    //  fontBaseLine =  fontBaseLine + fontXoffset
ESD_PARAMETER(fontHeight, Type = int, Default = 0)		//  fontHeight =  fontHeight + fontXoffset
ESD_PARAMETER(widthOffset, Type = int, Default = 0)		//  fontHeight =  fontHeight + fontXoffset
ESD_PARAMETER(str, Type = const char *, Default = "Str")
int Ft_Esd_ScrollingTextCheckValue(Ft_Esd_ScrollingText *context, int x, int fontBaseLine, int fontHeight, int widthOffset, const char * str)
{
	EVE_HalContext *phost = Esd_GetHost();
	int size = 0;
    while (str[size] != '\0') size++;		//  find the string length
	int font = max(fontBaseLine, fontHeight);	  //  find maxmum numbers from fontBaseLine and fontHeight.
	
	int v = font * size * 460;
	v = v/1000;
	v = v + widthOffset;

	int GW = context->GlobalWidth;
	int GX = context->GlobalX;

	if(x+v<GX)
		x = GX+GW;
	else if (x>GX+GW)
		x = GX-v;
	
	//printf("x=%d v=%d GX=%d GW=%d\n", x, v, GX, GW);

	return x;
}