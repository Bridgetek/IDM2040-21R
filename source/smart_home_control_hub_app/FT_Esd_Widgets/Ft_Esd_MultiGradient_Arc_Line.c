#include "Ft_Esd_Core.h"
#include "Ft_Esd_Dl.h"
#include "Ft_Esd.h"
#include "Ft_Esd_MultiGradient_Arc_Line.h"
#include "Esd_Render.h"

#include <math.h>

extern void Ft_Esd_ArcLine_GetTanglePoint(float angle, float radius, float *x, float *y, ft_bool_t isClockwise);

ESD_METHOD(Ft_Esd_MultiGradient_Arc_Line_Func, Context = Ft_Esd_MultiGradient_Arc_Line)
ESD_PARAMETER(x, Type = int)
ESD_PARAMETER(y, Type = int)
ESD_PARAMETER(width, Type = int)
ESD_PARAMETER(height, Type = int)
ESD_PARAMETER(radius, Type = int)
ESD_PARAMETER(border, Type = int)
ESD_PARAMETER(centerTop, Type = ft_rgb32_t)
ESD_PARAMETER(centerRight, Type = ft_rgb32_t)
ESD_PARAMETER(centerBottom, Type = ft_rgb32_t)
ESD_PARAMETER(centerLeft, Type = ft_rgb32_t)
ESD_PARAMETER(isClockwise, Type = ft_bool_t)
ESD_PARAMETER(origin, Type = int)
ESD_PARAMETER(value, Type = int)
ESD_PARAMETER(antiAlias, Type = ft_bool_t)
void Ft_Esd_MultiGradient_Arc_Line_Func(Ft_Esd_MultiGradient_Arc_Line *context, int x, int y, int width, int height, int radius, int border,
	ft_rgb32_t centerTop, ft_rgb32_t centerRight, ft_rgb32_t centerBottom, ft_rgb32_t centerLeft,
	ft_bool_t isClockwise, int origin, int value, ft_bool_t antiAlias);

// Keep extended edge-strip coordinates wide until they fit VERTEX2F.
// The HAL's vertex2f_4 takes int16_t, which can wrap before it selects a format.
static void Ft_Esd_MultiGradient_Arc_Line_Vertex(EVE_HalContext *phost, int32_t x, int32_t y)
{
	EVE_CoDl_vertex2f_4(phost, (int16_t)x, (int16_t)y);
}

static void Ft_Esd_MultiGradient_Arc_Line_HalfPlane(EVE_HalContext *phost, int centerX, int centerY, int outerRadius, float angle, bool opposite)
{
	float radians = angle * (3.14159265f / 180.0f);
	float dx = cos(radians) * (float)(outerRadius * 2 + 32);
	float dy = sin(radians) * (float)(outerRadius * 2 + 32);
	int primitive;
	if (fabs(dx) >= fabs(dy))
		primitive = ((dx >= 0) != opposite) ? EDGE_STRIP_B : EDGE_STRIP_A;
	else
		primitive = ((dy >= 0) != opposite) ? EDGE_STRIP_L : EDGE_STRIP_R;

	EVE_CoCmd_dl(phost, BEGIN(primitive));
	Ft_Esd_MultiGradient_Arc_Line_Vertex(phost, (int)(centerX - dx), (int)(centerY - dy));
	Ft_Esd_MultiGradient_Arc_Line_Vertex(phost, (int)(centerX + dx), (int)(centerY + dy));
}

static void Ft_Esd_MultiGradient_Arc_Line_DrawEnds(EVE_HalContext *phost, Ft_Esd_MultiGradient_Arc_Line *context,
	int centerX, int centerY, int pathRadius, int strokeRadius, int origin, int value)
{
	EVE_CoCmd_dl(phost, BEGIN(POINTS));
	EVE_CoCmd_dl(phost, POINT_SIZE(strokeRadius));
	if (context->ShowStartPoint)
	{
		float pointX = (float)centerX, pointY = (float)centerY;
		Ft_Esd_ArcLine_GetTanglePoint((float)origin, (float)pathRadius, &pointX, &pointY, true);
		Ft_Esd_MultiGradient_Arc_Line_Vertex(phost, (int)pointX, (int)pointY);
	}
	if (context->ShowEndPoint)
	{
		float pointX = (float)centerX, pointY = (float)centerY;
		Ft_Esd_ArcLine_GetTanglePoint((float)(origin + value), (float)pathRadius, &pointX, &pointY, true);
		Ft_Esd_MultiGradient_Arc_Line_Vertex(phost, (int)pointX, (int)pointY);
	}
}

void Ft_Esd_MultiGradient_Arc_Line_Func(Ft_Esd_MultiGradient_Arc_Line *context, int x, int y, int width, int height, int radius, int border,
	ft_rgb32_t centerTop, ft_rgb32_t centerRight, ft_rgb32_t centerBottom, ft_rgb32_t centerLeft,
	ft_bool_t isClockwise, int origin, int value, ft_bool_t antiAlias)
{
	EVE_HalContext *phost = Esd_GetHost();
	if (width <= 0 || height <= 0 || border <= 0 || value <= 0)
		return;
	if (value >= 360)
		value = 359;

	int diameter = (width < height) ? width : height;
	int gradientX = x + (width - diameter) / 2;
	int gradientY = y + (height - diameter) / 2;
	int outerRadius = diameter * 8;
	int innerRadius = outerRadius - border * 16;
	if (innerRadius < 0)
		innerRadius = 0;
	int strokeRadius = (outerRadius - innerRadius) / 2;
	int pathRadius = innerRadius + strokeRadius;
	int centerX = x * 16 + width * 8;
	int centerY = y * 16 + height * 8;
	if (strokeRadius <= 0)
		return;

	// Match the Gradient ArcLine origin and direction properties.
	origin = (origin % 360 + 360) % 360;
	if (!isClockwise)
		origin = (360 - ((origin + value) % 360)) % 360;

	Ft_Esd_Rect16 scissor = {
		.X = context->Widget.GlobalX - 1,
		.Y = context->Widget.GlobalY - 1,
		.Width = context->Widget.GlobalWidth + 2,
		.Height = context->Widget.GlobalHeight + 2
	};
	scissor = Ft_Esd_Rect16_Crop(scissor, Ft_Esd_Dl_Scissor_Get());
	if (scissor.Width <= 0 || scissor.Height <= 0)
		return;

#if EVE_DL_OPTIMIZE
	phost->DlPrimitive = 0;
#endif
	// Scope the HAL's cached vertex format along with the hardware state.
	EVE_CoDl_saveContext(phost);
	EVE_CoCmd_dl(phost, SCISSOR_XY(scissor.X, scissor.Y));
	EVE_CoCmd_dl(phost, SCISSOR_SIZE(scissor.Width, scissor.Height));
	// FT80x uses the HAL compatibility state instead of VERTEX_FORMAT.
	EVE_CoDl_vertexFormat(phost, 4);
	EVE_CoCmd_dl(phost, TAG_MASK(0));
	EVE_CoCmd_dl(phost, COLOR_A(255));

	if (!antiAlias)
	{
		int sectorStencil = (value <= 180) ? 1 : 0;
		int markedStencil = (value <= 180) ? 1 : 255;
		int paintedStencil = sectorStencil + 1;
		EVE_CoCmd_dl(phost, ALPHA_FUNC(GREATER, 127));
		EVE_CoCmd_dl(phost, STENCIL_MASK(255));
		EVE_CoCmd_dl(phost, CLEAR_STENCIL(0));
		EVE_CoCmd_dl(phost, COLOR_MASK(0, 0, 0, 0));
		EVE_CoCmd_dl(phost, CLEAR(0, 1, 0));

		EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, markedStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, REPLACE));
		Ft_Esd_MultiGradient_Arc_Line_HalfPlane(phost, centerX, centerY, outerRadius,
			(float)(value <= 180 ? origin : origin + value), false);
		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, markedStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, ZERO));
		Ft_Esd_MultiGradient_Arc_Line_HalfPlane(phost, centerX, centerY, outerRadius,
			(float)(value <= 180 ? origin + value : origin), false);

		EVE_CoCmd_dl(phost, BEGIN(POINTS));
		if (innerRadius > 0)
		{
			EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, 255, 255));
			EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, REPLACE));
			EVE_CoCmd_dl(phost, POINT_SIZE(innerRadius));
			Ft_Esd_MultiGradient_Arc_Line_Vertex(phost, centerX, centerY);
		}

		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, sectorStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, INCR));
		EVE_CoCmd_dl(phost, POINT_SIZE(outerRadius));
		Ft_Esd_MultiGradient_Arc_Line_Vertex(phost, centerX, centerY);
		EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, paintedStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, REPLACE));
		Ft_Esd_MultiGradient_Arc_Line_DrawEnds(phost, context, centerX, centerY, pathRadius, strokeRadius, origin, value);
		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, paintedStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, KEEP));
		EVE_CoCmd_dl(phost, COLOR_MASK(1, 1, 1, 1));
		EVE_CoCmd_dl(phost, ALPHA_FUNC(ALWAYS, 0));
		EVE_CoCmd_dl(phost, BLEND_FUNC(SRC_ALPHA, ONE_MINUS_SRC_ALPHA));
	}
	else
	{
		EVE_CoCmd_dl(phost, ALPHA_FUNC(ALWAYS, 0));
		EVE_CoCmd_dl(phost, STENCIL_MASK(255));
		EVE_CoCmd_dl(phost, CLEAR_STENCIL(0));
		EVE_CoCmd_dl(phost, COLOR_MASK(0, 0, 0, 1));
		EVE_CoCmd_dl(phost, CLEAR_COLOR_A(value <= 180 ? 255 : 0));
		EVE_CoCmd_dl(phost, CLEAR(1, 1, 0));
		EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, 0, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, KEEP));

		if (value <= 180)
		{
			EVE_CoCmd_dl(phost, BLEND_FUNC(ZERO, ONE_MINUS_SRC_ALPHA));
			Ft_Esd_MultiGradient_Arc_Line_HalfPlane(phost, centerX, centerY, outerRadius, (float)origin, true);
			Ft_Esd_MultiGradient_Arc_Line_HalfPlane(phost, centerX, centerY, outerRadius, (float)(origin + value), false);
		}
		else
		{
			EVE_CoCmd_dl(phost, BLEND_FUNC(ONE, ONE_MINUS_SRC_ALPHA));
			Ft_Esd_MultiGradient_Arc_Line_HalfPlane(phost, centerX, centerY, outerRadius, (float)origin, false);
			Ft_Esd_MultiGradient_Arc_Line_HalfPlane(phost, centerX, centerY, outerRadius, (float)(origin + value), true);
		}

		EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, 1, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, REPLACE));
		EVE_CoCmd_dl(phost, BEGIN(POINTS));
		EVE_CoCmd_dl(phost, BLEND_FUNC(ZERO, SRC_ALPHA));
		EVE_CoCmd_dl(phost, POINT_SIZE(outerRadius));
		Ft_Esd_MultiGradient_Arc_Line_Vertex(phost, centerX, centerY);
		if (innerRadius > 0)
		{
			EVE_CoCmd_dl(phost, BLEND_FUNC(ZERO, ONE_MINUS_SRC_ALPHA));
			EVE_CoCmd_dl(phost, POINT_SIZE(innerRadius));
			Ft_Esd_MultiGradient_Arc_Line_Vertex(phost, centerX, centerY);
		}
		EVE_CoCmd_dl(phost, BLEND_FUNC(ONE, ONE_MINUS_SRC_ALPHA));
		Ft_Esd_MultiGradient_Arc_Line_DrawEnds(phost, context, centerX, centerY, pathRadius, strokeRadius, origin, value);
		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 1, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, KEEP));
		EVE_CoCmd_dl(phost, COLOR_MASK(1, 1, 1, 0));
		EVE_CoCmd_dl(phost, BLEND_FUNC(DST_ALPHA, ONE_MINUS_DST_ALPHA));
	}

	// Draw the same eight-color field as the rectangular MultiGradient,
	// cropped to the centered circular arc by the stencil and alpha mask.
	Esd_Render_MultiGradient_ex(gradientX, gradientY, diameter, diameter, ESD_SPECTRUM, centerTop | 0xFF000000, centerRight | 0xFF000000, centerBottom | 0xFF000000, centerLeft | 0xFF000000);

	EVE_CoCmd_dl(phost, CLEAR_STENCIL(0));
	EVE_CoCmd_dl(phost, CLEAR(0, 1, 0));
	EVE_CoDl_restoreContext(phost);
}
