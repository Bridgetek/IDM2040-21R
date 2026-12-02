#include "Ft_Esd_Core.h"
#include "Ft_Esd_Dl.h"
#include "Ft_Esd.h"
#include "Ft_Esd_Gradient_Arc_Line.h"

#include <math.h>
#include <string.h>

extern void Ft_Esd_CircleLine_Draw_Point(int x, int y, int radius);
extern void Ft_Esd_ArcLine_GetTanglePoint(float angle, float radius, float *x, float *y, ft_bool_t isClockwise);

typedef enum
{
	TOP_RIGHT,
	BOTTOM_RIGHT,
	BOTTOM_LEFT,
	TOP_LEFT,
	LAST_SECTOR
} SectorName;

typedef enum
{
	START_SECTOR_TYPE,
	END_SECTOR_TYPE,
	LAST_SECTOR_TYPE
} SectorType;

ESD_METHOD(Ft_Esd_Gradient_Arc_Line_Func, Context = Ft_Esd_Gradient_Arc_Line)
ESD_PARAMETER(x, Type = int)
ESD_PARAMETER(y, Type = int)
ESD_PARAMETER(width, Type = int)
ESD_PARAMETER(height, Type = int)
ESD_PARAMETER(radius, Type = int)
ESD_PARAMETER(border, Type = int)
ESD_PARAMETER(startColor, Type = ft_argb32_t)
ESD_PARAMETER(endColor, Type = ft_argb32_t)
ESD_PARAMETER(isClockwise, Type = ft_bool_t)
ESD_PARAMETER(origin, Type = int)
ESD_PARAMETER(value, Type = int)
ESD_PARAMETER(antiAlias, Type = ft_bool_t)

void Ft_Esd_Gradient_Arc_Line_Func(Ft_Esd_Gradient_Arc_Line *context, int x, int y, int width, int height, int radius, int border, ft_argb32_t startColor, ft_argb32_t endColor, ft_bool_t isClockwise, int origin, int value, ft_bool_t antiAlias);

SectorName IndicateSector(int angleValue);

SectorName IndicateSector(int angleValue)
{
	if ((90 > angleValue) && (0 <= angleValue))
	{
		return TOP_RIGHT;
	}
	else if ((180 > angleValue) && (90 <= angleValue))
	{
		return BOTTOM_RIGHT;
	}
	else if ((270 > angleValue) && (180 <= angleValue))
	{
		return BOTTOM_LEFT;
	}
	else if ((360 > angleValue) && (270 <= angleValue))
	{
		return TOP_LEFT;
	}
	else
	{
		eve_printf_debug("Some thing went wrong!");
	}
	
	return -1;
}

SectorName IndicateSectorClock(int angleValue)
{
	if ((90 > angleValue) && (0 <= angleValue))
	{
		return BOTTOM_RIGHT;
	}
	else if ((180 > angleValue) && (90 <= angleValue))
	{
		return TOP_RIGHT;
	}
	else if ((270 > angleValue) && (180 <= angleValue))
	{
		return TOP_LEFT;
	}
	else if ((360 > angleValue) && (270 <= angleValue))
	{
		return BOTTOM_LEFT;
	}
	else
	{
		eve_printf_debug("Some thing went wrong!");
	}
	
	return -1;
}

void Ft_Esd_DrawGradientSector(SectorName sectorID, ft_bool_t isClockwise, int *pSecValue, SectorType secType, int RBig, int CX, int CY)
{
	EVE_HalContext *phost = Esd_GetHost();
	float nX, nY;
	int angleDraw;

	if (pSecValue[sectorID] >= 90) // no need to draw
	{
		return;
	}
	else if (pSecValue[sectorID] == 0)
	{
		switch (sectorID)
		{
		case TOP_RIGHT: {
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_R));
			EVE_CoDl_vertex2f_4(phost,CX, CY);
			EVE_CoDl_vertex2f_4(phost,CX, CY - RBig);
			break;
		}
		case BOTTOM_RIGHT: {
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_R));
			EVE_CoDl_vertex2f_4(phost,CX, CY);
			EVE_CoDl_vertex2f_4(phost,CX, CY + RBig);
			break;
		}
		case BOTTOM_LEFT: {
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_L));
			EVE_CoDl_vertex2f_4(phost,CX, CY);
			EVE_CoDl_vertex2f_4(phost,CX, CY + RBig);
			break;
		}
		case TOP_LEFT: {
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_L));
			EVE_CoDl_vertex2f_4(phost,CX, CY);
			EVE_CoDl_vertex2f_4(phost,CX, CY - RBig);
			break;
		}
		}
		return;
	}

	switch (sectorID)
	{
	case TOP_RIGHT: {
		if (secType == START_SECTOR_TYPE)
		{
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_A));
			angleDraw = 90 - pSecValue[TOP_RIGHT] - 90 * 1;
			CX = CX - 10;
		}
		else
		{
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_R));
			angleDraw = pSecValue[TOP_RIGHT] - 90 * 1;
		}
		nX = (float)CX, nY = (float)CY;
		EVE_CoDl_vertex2f_4(phost,CX, CY);
		Ft_Esd_ArcLine_GetTanglePoint((float)angleDraw, (float)RBig, &nX, &nY, isClockwise);
		EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);
		break;
	}
	case BOTTOM_RIGHT: {
		if (secType == START_SECTOR_TYPE)
		{
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_R));
			angleDraw = 90 - pSecValue[BOTTOM_RIGHT] - 90 * 0;
		}
		else
		{
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_B));
			angleDraw = pSecValue[BOTTOM_RIGHT] - 90 * 0;
			CX = CX - 10;
		}
		nX = (float)CX, nY = (float)CY;
		EVE_CoDl_vertex2f_4(phost,CX, CY);
		Ft_Esd_ArcLine_GetTanglePoint((float)angleDraw, (float)RBig, &nX, &nY, isClockwise);
		EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);
		break;
	}
	case BOTTOM_LEFT: {
		if (secType == START_SECTOR_TYPE)
		{
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_B));
			angleDraw = 90 - pSecValue[BOTTOM_LEFT] - 90 * 3;
			CX = CX - 10;
		}
		else
		{
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_L));
			angleDraw = pSecValue[BOTTOM_LEFT] - 90 * 3;
		}
		nX = (float)CX, nY = (float)CY;
		EVE_CoDl_vertex2f_4(phost,CX, CY);
		Ft_Esd_ArcLine_GetTanglePoint((float)angleDraw, (float)RBig, &nX, &nY, isClockwise);
		EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);
		break;
	}
	case TOP_LEFT: {
		if (secType == START_SECTOR_TYPE)
		{
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_L));
			angleDraw = 90 - pSecValue[TOP_LEFT] - 90 * 2;
		}
		else
		{
			EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_A));
			angleDraw = pSecValue[TOP_LEFT] - 90 * 2;
			CX = CX - 10;
		}
		nX = (float)CX, nY = (float)CY;
		EVE_CoDl_vertex2f_4(phost,CX, CY);
		Ft_Esd_ArcLine_GetTanglePoint((float)angleDraw, (float)RBig, &nX, &nY, isClockwise);
		EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);
		break;
	}
	default: {
		eve_printf_debug("Something went wrong!\n");
		break;
	}
	}
}

void Ft_Esd_GArcLine_DrawArc(Ft_Esd_Gradient_Arc_Line *context, ft_bool_t isClockwise, int origin, int value, int RBig, int RSmall, int CX, int CY)
{
	EVE_HalContext *phost = Esd_GetHost();

	int startAngle = origin % 360;
	int endAngle = (value + (origin % 360)) % 360;
	ft_bool_t __isClockwise = isClockwise;
	int realValue = value % 360;

	int sectorValue[LAST_SECTOR] = { 0, 0, 0, 0 };
	memset(sectorValue, 0x00, sizeof(sectorValue));
	uint8_t startSector = IndicateSector(startAngle);
	uint8_t endSector = IndicateSector(endAngle);
	uint32_t remainAngle = value % 360;

	bool sameSector = (endSector == startSector);

	if (sameSector)
	{
		float nX = (float)CX, nY = (float)CY;

		if (remainAngle <= 270)
		{
			EVE_CoCmd_dl(phost, COLOR_A(0));
			EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
			EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, ZERO));

			switch (startSector)
			{
			case TOP_RIGHT: {
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_A));
				EVE_CoDl_vertex2f_4(phost,CX-10, CY);
				Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);

				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_R));
				EVE_CoDl_vertex2f_4(phost,CX, CY);
				nX = (float)CX, nY = (float)CY;
				Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);
				break;
			}
			case BOTTOM_RIGHT: {
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_R));
				EVE_CoDl_vertex2f_4(phost,CX, CY);
				Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);

				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_B));
				EVE_CoDl_vertex2f_4(phost,CX-10, CY);
				nX = (float)CX, nY = (float)CY;
				Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);
				break;
			}
			case BOTTOM_LEFT: {
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_L));
				EVE_CoDl_vertex2f_4(phost,CX, CY);
				Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);

				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_B));
				EVE_CoDl_vertex2f_4(phost,CX-10, CY);
				nX = (float)CX, nY = (float)CY;
				Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);
				break;
			}
			case TOP_LEFT: {
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_L));
				EVE_CoDl_vertex2f_4(phost,CX, CY);
				Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);

				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_A));
				EVE_CoDl_vertex2f_4(phost,CX-10, CY);
				nX = (float)CX, nY = (float)CY;
				Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY);
				break;
			}

			default: {
				break;
			}
			}

			for (int sectorIdx = 0; sectorIdx < LAST_SECTOR; sectorIdx++)
			{
				if (sectorIdx != startSector)
				{
					Ft_Esd_DrawGradientSector(sectorIdx, isClockwise, sectorValue, START_SECTOR_TYPE, RBig, CX, CY);
				}
			}
		}
		else // Case the value bigger than 270
		{
			for (int sectorIdx = 1; sectorIdx <= LAST_SECTOR; sectorIdx++)
			{
				int secIdx = (sectorIdx + startSector) % LAST_SECTOR;
				sectorValue[secIdx] = 90;
			}

			// Hide all object
			EVE_CoCmd_dl(phost, COLOR_A(0));

			switch (startSector)
			{
			case TOP_RIGHT: {
				EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, ZERO));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_R));
				EVE_CoDl_vertex2f_4(phost,CX, CY); // CENTER
				nX = (float)CX, nY = (float)CY;
				Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY); // Bottom angle

				EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(ZERO, INCR));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_A));
				nX = (float)CX, nY = (float)CY;
				EVE_CoDl_vertex2f_4(phost,CX, CY); // Center
				Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY); // Upper angle

				// This one to reset the outsize of cut part to zero
				// Because the outsize of cutting part have a difference value in stencil buffer
				// This one only change the value of one section
				EVE_CoCmd_dl(phost, STENCIL_FUNC(NOTEQUAL, 11, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, ZERO));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_A));
				EVE_CoDl_vertex2f_4(phost,CX, CY);
				EVE_CoDl_vertex2f_4(phost,CX + RBig, CY + RBig);
				break;
			}
			case BOTTOM_RIGHT: {
				EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, ZERO));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_R));
				EVE_CoDl_vertex2f_4(phost,CX, CY); // CENTER
				nX = (float)CX, nY = (float)CY;
				Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY); // Bottom angle

				EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(ZERO, INCR));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_B));
				nX = (float)CX, nY = (float)CY;
				EVE_CoDl_vertex2f_4(phost,CX, CY); // Center
				Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY); // Upper angle

				// This one to reset the outsize of cut part to zero
				// Because the outsize of cutting part have a difference value in stencil buffer
				// This one only change the value of one section
				EVE_CoCmd_dl(phost, STENCIL_FUNC(NOTEQUAL, 11, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, ZERO));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_B));
				EVE_CoDl_vertex2f_4(phost,CX, CY);
				EVE_CoDl_vertex2f_4(phost,CX + RBig, CY);
				break;
			}
			case BOTTOM_LEFT: {
				EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, ZERO));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_L));
				EVE_CoDl_vertex2f_4(phost,CX, CY); // CENTER
				nX = (float)CX, nY = (float)CY;
				Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY); // Bottom angle

				EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(ZERO, INCR));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_B));
				nX = (float)CX, nY = (float)CY;
				EVE_CoDl_vertex2f_4(phost,CX, CY); // Center
				Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY); // Upper angle

				// This one to reset the outsize of cut part to zero
				// Because the outsize of cutting part have a difference value in stencil buffer
				// This one only change the value of one section
				EVE_CoCmd_dl(phost, STENCIL_FUNC(NOTEQUAL, 11, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, ZERO));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_B));
				EVE_CoDl_vertex2f_4(phost,CX, CY);
				EVE_CoDl_vertex2f_4(phost,CX - RBig, CY);
				break;
			}
			case TOP_LEFT: {
				EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, ZERO));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_L));
				EVE_CoDl_vertex2f_4(phost,CX, CY); // CENTER
				nX = (float)CX, nY = (float)CY;
				Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY); // Bottom angle

				EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(ZERO, INCR));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_A));
				nX = (float)CX, nY = (float)CY;
				EVE_CoDl_vertex2f_4(phost,CX, CY); // Center
				Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig, &nX, &nY, isClockwise);
				EVE_CoDl_vertex2f_4(phost,(int)nX, (int)nY); // Upper angle

				// This one to reset the outsize of cut part to zero
				// Because the outsize of cutting part have a difference value in stencil buffer
				// This one only change the value of one section
				EVE_CoCmd_dl(phost, STENCIL_FUNC(NOTEQUAL, 11, 255));
				EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, ZERO));
				EVE_CoCmd_dl(phost, BEGIN(EDGE_STRIP_A));
				EVE_CoDl_vertex2f_4(phost,CX, CY);
				EVE_CoDl_vertex2f_4(phost,CX - RBig, CY);
				break;
			}

			default: {
				break;
			}
			}
		}
	}
	else // Not same sector and less than 270 degree
	{
		// Hide all object
		EVE_CoCmd_dl(phost, COLOR_A(0));

		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 10, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, ZERO));

		sectorValue[startSector] = 90 - (startAngle % 90);
		remainAngle -= sectorValue[startSector];
		Ft_Esd_DrawGradientSector(startSector, isClockwise, sectorValue, START_SECTOR_TYPE, RBig, CX, CY);

		for (int sectorIdx = 1; sectorIdx < LAST_SECTOR; sectorIdx++)
		{
			// This one is the rounding buffer index
			int secIdx = (sectorIdx + startSector) % LAST_SECTOR;

			if (remainAngle >= 90)
			{
				sectorValue[secIdx] = 90;
				remainAngle -= 90;
			}
			else
			{
				sectorValue[secIdx] = remainAngle;
				remainAngle = 0;
			}
			SectorType secType = (endSector == secIdx) ? END_SECTOR_TYPE : LAST_SECTOR_TYPE;
			Ft_Esd_DrawGradientSector(secIdx, isClockwise, sectorValue, secType, RBig, CX, CY);
		}
	}

	// Draw an end point
	if (context->ShowEndPoint)
	{
		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 0, 0));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, ZERO));
		EVE_CoCmd_dl(phost, BEGIN(POINTS));
		float endPointRadius = (float)(RBig - RSmall) / 2;
		float _x = (float)CX, _y = (float)CY;
		
		EVE_CoCmd_dl(phost, POINT_SIZE((int)endPointRadius));
		Ft_Esd_ArcLine_GetTanglePoint((float)endAngle - 90.0f, (float)RBig - endPointRadius, &_x, &_y, isClockwise);
		
		EVE_CoDl_vertex2f_4(phost,(int)_x, (int)_y);
	}

	// Draw an start point
	if (context->ShowStartPoint)
	{
		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 0, 0));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, ZERO));
		EVE_CoCmd_dl(phost, BEGIN(POINTS));
		float endPointRadius = (float)(RBig - RSmall) / 2;
		float _x = (float)CX, _y = (float)CY;
		EVE_CoCmd_dl(phost, POINT_SIZE((int)endPointRadius));
		Ft_Esd_ArcLine_GetTanglePoint((float)startAngle - 90.0f, (float)RBig - endPointRadius, &_x, &_y, isClockwise);
		EVE_CoDl_vertex2f_4(phost,(int)_x, (int)_y);
	}
	// Draw the ring layer
	// Small ring
	EVE_CoCmd_dl(phost, STENCIL_FUNC(NEVER, 12, 255));
	EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, INCR));
	EVE_CoCmd_dl(phost, BEGIN(POINTS));
	EVE_CoCmd_dl(phost, POINT_SIZE(RSmall));
	EVE_CoDl_vertex2f_4(phost,CX, CY);

	// Big ring
	EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, 0, 255));
	EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, INCR));
	EVE_CoCmd_dl(phost, BEGIN(POINTS));
	EVE_CoCmd_dl(phost, POINT_SIZE(RBig - 16 * 2));
	EVE_CoDl_vertex2f_4(phost,CX, CY);
	// Draw the ring layer - END

	// Reset the color alpha channel to show the object
	EVE_CoCmd_dl(phost, COLOR_A(255));
}

// Keep extended edge-strip coordinates wide until they fit VERTEX2F.
// The HAL's vertex2f_4 takes int16_t, which can wrap before it selects a format.
static void Ft_Esd_Gradient_Arc_Line_Vertex(EVE_HalContext *phost, int32_t x, int32_t y)
{
	EVE_CoDl_vertex2f_4(phost, (int16_t)x, (int16_t)y);
}

// Draw the clockwise half-plane of a radial boundary, or its complement.
// The endpoints extend past the outer circle so the strip covers the widget.
static void Ft_Esd_Gradient_Arc_Line_HalfPlane(EVE_HalContext *phost, int centerX, int centerY, int outerRadius, float angle, bool opposite)
{
	float radians = angle * (3.14159265f / 180.0f);
	float dx = (float)cos(radians) * (float)(outerRadius * 2 + 32);
	float dy = (float)sin(radians) * (float)(outerRadius * 2 + 32);
	int primitive;
	if (fabs(dx) >= fabs(dy))
		primitive = ((dx >= 0) != opposite) ? EDGE_STRIP_B : EDGE_STRIP_A;
	else
		primitive = ((dy >= 0) != opposite) ? EDGE_STRIP_L : EDGE_STRIP_R;

	EVE_CoCmd_dl(phost, BEGIN(primitive));
	Ft_Esd_Gradient_Arc_Line_Vertex(phost, (int)((float)centerX - dx), (int)((float)centerY - dy));
	Ft_Esd_Gradient_Arc_Line_Vertex(phost, (int)((float)centerX + dx), (int)((float)centerY + dy));
}

extern ESD_CORE_EXPORT Esd_GpuAlloc *Esd_GAlloc;

// FT80x has no ramp at 0x200068; BT820 maps that address to RAM_G.
static uint32_t Ft_Esd_Gradient_Arc_Line_UploadedRamp(EVE_HalContext *phost)
{
	static Esd_GpuAlloc *rampAllocator;
	static EVE_HalContext *rampHost;
	static Esd_Context *rampContext;
	static Esd_GpuHandle rampHandle = GA_HANDLE_INIT;
	static uint32_t lastFrame;
	static uint32_t handledResetFrame = UINT32_MAX;
	Esd_GpuAlloc *allocator = Esd_GAlloc;
	Esd_Context *current = Esd_CurrentContext;
	if (!allocator)
		return GA_INVALID;
	bool reset = current && current->HasReset && handledResetFrame != current->Frame;
	if (rampAllocator != allocator || rampHost != phost || rampContext != current
	    || (current && current->Frame < lastFrame) || reset)
	{
		rampAllocator = allocator;
		rampHost = phost;
		rampContext = current;
		rampHandle = GA_HANDLE_INVALID;
		handledResetFrame = reset ? current->Frame : UINT32_MAX;
	}
	if (current)
	{
		lastFrame = current->Frame;
		if (!current->HasReset)
			handledResetFrame = UINT32_MAX;
	}

	uint32_t address = Esd_GpuAlloc_Get(allocator, rampHandle);
	if (address != GA_INVALID)
		return address;

	rampHandle = Esd_GpuAlloc_Alloc(allocator, 512, GA_GC_FLAG);
	address = Esd_GpuAlloc_Get(allocator, rampHandle);
	if (address == GA_INVALID)
		return GA_INVALID;

	uint8_t ramp[512];
	memset(ramp, 0, 128);
	for (int i = 0; i < 256; ++i)
		ramp[128 + i] = (uint8_t)i;
	memset(ramp + 384, 255, 128);
	EVE_Hal_wrMem(phost, address, ramp, sizeof(ramp));
	return address;
}

void Ft_Esd_Gradient_Arc_Line_Func(Ft_Esd_Gradient_Arc_Line *context, int x, int y, int width, int height, int radius, int border, ft_argb32_t startColor, ft_argb32_t endColor, ft_bool_t isClockwise, int origin, int value, ft_bool_t antiAlias)
{
	EVE_HalContext *phost = Esd_GetHost();
	if (width <= 0 || height <= 0 || border <= 0 || value <= 0)
		return;
	if (value >= 360)
		value = 359;

	int outerRadius = ((width < height) ? width : height) * 8;
	int innerRadius = outerRadius - border * 16;
	if (innerRadius < 0)
		innerRadius = 0;
	int strokeRadius = (outerRadius - innerRadius) / 2;
	int pathRadius = innerRadius + strokeRadius;
	int centerX = x * 16 + width * 8;
	int centerY = y * 16 + height * 8;
	if (strokeRadius <= 0)
		return;

	// Match the original clockwise/counterclockwise origin convention.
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
	uint32_t rampSource = 0x200068;
	if (EVE_CHIPID < EVE_FT810 || EVE_CHIPID >= EVE_BT820)
	{
		rampSource = Ft_Esd_Gradient_Arc_Line_UploadedRamp(phost);
		if (rampSource == GA_INVALID)
			return;
	}

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
	// Keep the HAL format cache scoped with the hardware graphics context.
	// The vertex helper selects the precision needed by each coordinate.
	EVE_CoDl_saveContext(phost);
	EVE_CoCmd_dl(phost, SCISSOR_XY(scissor.X, scissor.Y));
	EVE_CoCmd_dl(phost, SCISSOR_SIZE(scissor.Width, scissor.Height));
	EVE_CoDl_vertexFormat(phost, 4);
	/*EVE_CoCmd_dl(phost, VERTEX_TRANSLATE_X(0));
	EVE_CoCmd_dl(phost, VERTEX_TRANSLATE_Y(0));
	EVE_CoCmd_dl(phost, TAG_MASK(0));*/

	int gradientStartX = (width > height) ? x + (width - height) / 2 : x;
	int gradientEndX = gradientStartX + ((width > height) ? height : width);
	int gradientWidth = gradientEndX - gradientStartX;
	int rampScale = (65536 + gradientWidth / 2) / gradientWidth;
	// The BT81x ROM ramp and uploaded RAM_G copy rise over texels 128..384.
	int rampOffset = 128 * 256 - (int)((int64_t)65536 * gradientStartX / gradientWidth);

	// FT80x and FT81x lack the L8 swizzle required by the coverage path.
	if (!antiAlias || EVE_CHIPID < EVE_BT815)
	{
		int sectorStencil = (value <= 180) ? 1 : 0;
		int markedStencil = (value <= 180) ? 1 : 255;
		int paintedStencil = sectorStencil + 1;
		EVE_CoCmd_dl(phost, TAG_MASK(0));
		EVE_CoCmd_dl(phost, COLOR_A(255));
		EVE_CoCmd_dl(phost, ALPHA_FUNC(GREATER, 127));
		EVE_CoCmd_dl(phost, STENCIL_MASK(255));
		EVE_CoCmd_dl(phost, CLEAR_STENCIL(0));
		EVE_CoCmd_dl(phost, COLOR_MASK(0, 0, 0, 0));
		EVE_CoCmd_dl(phost, CLEAR(0, 1, 0));

		// Keep the small arc, or mark the small gap for a larger sweep.
		EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, markedStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, REPLACE));
		Ft_Esd_Gradient_Arc_Line_HalfPlane(phost, centerX, centerY, outerRadius, (float)(value <= 180 ? origin : origin + value), false);
		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, markedStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, ZERO));
		Ft_Esd_Gradient_Arc_Line_HalfPlane(phost, centerX, centerY, outerRadius, (float)(value <= 180 ? origin + value : origin), false);

		EVE_CoCmd_dl(phost, BEGIN(POINTS));
		if (innerRadius > 0)
		{
			EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, 255, 255));
			EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, REPLACE));
			EVE_CoCmd_dl(phost, POINT_SIZE(innerRadius));
			Ft_Esd_Gradient_Arc_Line_Vertex(phost, centerX, centerY);
		}

		// Paint the start color and mark only the visible outer ring.
		EVE_CoCmd_dl(phost, COLOR_MASK(1, 1, 1, 0));
		EVE_CoCmd_dl(phost, COLOR_RGB((startColor >> 16) & 255, (startColor >> 8) & 255, startColor & 255));
		EVE_CoCmd_dl(phost, BLEND_FUNC(ONE, ZERO));
		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, sectorStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, INCR));
		EVE_CoCmd_dl(phost, POINT_SIZE(outerRadius));
		Ft_Esd_Gradient_Arc_Line_Vertex(phost, centerX, centerY);

		EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, paintedStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, REPLACE));
		EVE_CoCmd_dl(phost, POINT_SIZE(strokeRadius));
		if (context->ShowStartPoint)
		{
			float pointX = (float)centerX, pointY = (float)centerY;
			Ft_Esd_ArcLine_GetTanglePoint((float)origin, (float)pathRadius, &pointX, &pointY, true);
			Ft_Esd_Gradient_Arc_Line_Vertex(phost, (int)pointX, (int)pointY);
		}
		if (context->ShowEndPoint)
		{
			float pointX = (float)centerX, pointY = (float)centerY;
			Ft_Esd_ArcLine_GetTanglePoint((float)(origin + value), (float)pathRadius, &pointX, &pointY, true);
			Ft_Esd_Gradient_Arc_Line_Vertex(phost, (int)pointX, (int)pointY);
		}

		// Native L8 supplies the ramp as source alpha for one bitmap draw.
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_A(rampScale));
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_B(0));
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_C(rampOffset));
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_D(0));
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_E(0));
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_F(0));
		EVE_CoCmd_dl(phost, BITMAP_HANDLE(15));
		EVE_CoDl_bitmapSource(phost, rampSource);
		EVE_CoCmd_dl(phost, BITMAP_LAYOUT(L8, 512, 1));
		EVE_CoCmd_dl(phost, BITMAP_SIZE(NEAREST, BORDER, REPEAT, 0, 0));
		EVE_CoCmd_dl(phost, ALPHA_FUNC(ALWAYS, 0));
		EVE_CoCmd_dl(phost, STENCIL_FUNC(EQUAL, paintedStencil, 255));
		EVE_CoCmd_dl(phost, STENCIL_OP(KEEP, KEEP));
		EVE_CoCmd_dl(phost, COLOR_RGB((endColor >> 16) & 255, (endColor >> 8) & 255, endColor & 255));
		EVE_CoCmd_dl(phost, BLEND_FUNC(SRC_ALPHA, ONE_MINUS_SRC_ALPHA));
		EVE_CoCmd_dl(phost, BEGIN(BITMAPS));
		EVE_CoCmd_dl(phost, VERTEX2II(0, 0, 15, 0));
		EVE_CoCmd_dl(phost, CLEAR_STENCIL(0));
		EVE_CoCmd_dl(phost, CLEAR(0, 1, 0));
		EVE_CoDl_restoreContext(phost);
		return;
	}

}
