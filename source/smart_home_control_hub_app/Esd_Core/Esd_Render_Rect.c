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


#include "Esd_Render.h"
#include "Esd_Context.h"

// Rectangle drawing with some logic to convert from radius to line width and width height to positions to simplify usage
ESD_CORE_EXPORT void Esd_Render_RectF(esd_int32_f4_t x, esd_int32_f4_t y, esd_int32_f4_t w, esd_int32_f4_t h, esd_int32_f4_t radius, esd_argb32_t color)
{
	EVE_HalContext *phost = Esd_GetHost();
	int32_t width = radius + 8;
	int32_t x0 = x + radius;
	int32_t y0 = y + radius;
	int32_t x1 = x + w - 16 - radius;
	int32_t y1 = y + h - 16 - radius;
	EVE_CoDl_colorArgb_ex(phost, color);
	EVE_CoDl_lineWidth(phost, width);
	EVE_CoDl_begin(phost, RECTS);
	EVE_CoDl_vertex2f_4(phost, x0, y0);
	EVE_CoDl_vertex2f_4(phost, x1, y1);
	EVE_CoDl_end(phost);
}

ESD_CORE_EXPORT void Esd_Render_Rect_Stroke(
    esd_int32_f4_t x, esd_int32_f4_t y,
    esd_int32_f4_t width, esd_int32_f4_t height,
    esd_int32_f4_t radius, esd_int32_f4_t border,
    uint8_t stroke, esd_argb32_t color)
{
	EVE_HalContext *phost = Esd_GetHost();
	esd_int32_f4_t r = radius;
	esd_int32_f4_t x0 = x + radius;
	esd_int32_f4_t y0 = y + radius;
	esd_int32_f4_t x1 = x + width - 16 - radius;
	esd_int32_f4_t y1 = y + height - 16 - radius;

	esd_int32_f4_t innerRadius; // = r - (border >> 1);
	esd_int32_f4_t outerRadius; // = innerRadius + border;

	if (border <= 0)
	{
		return;
	}

	switch (stroke)
	{
	case ESD_STROKE_INNER:
		innerRadius = r - border;
		outerRadius = r;
		break;
	case ESD_STROKE_OUTER:
		innerRadius = r;
		outerRadius = r + border;
		break;
	case ESD_STROKE_CENTER:
		innerRadius = r - (border >> 1);
		outerRadius = innerRadius + border;
		break;
	default:
		return;
	}

	if (border < 16)
	{
		uint32_t alpha;

		// Expand border centrally to 16 subpixels
		esd_int32_f4_t adjust = (16 - border);
		esd_int32_f4_t innerAdjust = adjust >> 1;
		esd_int32_f4_t outerAdjust = adjust - innerAdjust;
		innerRadius -= innerAdjust;
		outerRadius += outerAdjust;

		// Lessen alpha
		alpha = color >> 24;
		alpha *= border;
		alpha >>= 4; // Divide by 4
		color = (alpha << 24) | (color & 0xFFFFFF);
	}

	if (innerRadius < 16)
	{
		// TODO: Use separate inner and outer XY for hard corners
		esd_int32_f4_t adjust = 16 - innerRadius;
		innerRadius += adjust;
		outerRadius += adjust;
		x0 += adjust;
		y0 += adjust;
		x1 -= adjust;
		y1 -= adjust;
	}

	// Use local rendering context, bypass ESD display list functions.
	EVE_CoDl_begin(phost, RECTS);
	EVE_CoDl_colorArgb_ex(phost, color);
	int vertexFormat = 4;
	while (vertexFormat > 0 && (x0 < EVE_VERTEX2F_MIN || x0 > EVE_VERTEX2F_MAX || x1 < EVE_VERTEX2F_MIN || x1 > EVE_VERTEX2F_MAX || x0 < EVE_VERTEX2F_MIN || x0 > EVE_VERTEX2F_MAX || y1 < EVE_VERTEX2F_MIN || y1 > EVE_VERTEX2F_MAX))
	{
		--vertexFormat;
		x0 >>= 1;
		x1 >>= 1;
		y0 >>= 1;
		y1 >>= 1;
	}
	EVE_CoDl_vertexFormat(phost, vertexFormat);

	/* ---- */
	/* NOTE: Bypassing CoDl optimizer on purpose inside a SAVE_CONTEXT block */
	/* ---- */

	EVE_CoCmd_dl(phost, SAVE_CONTEXT());

	// Outer reset
	EVE_CoCmd_dl(phost, COLOR_MASK(0, 0, 0, 1));
	EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, 0, 1));
	EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, REPLACE));
	EVE_CoCmd_dl(phost, LINE_WIDTH(outerRadius));
	EVE_CoCmd_dl(phost, VERTEX2F(x0, y0));
	EVE_CoCmd_dl(phost, VERTEX2F(x1, y1));

	// Inner alpha quantity
	EVE_CoCmd_dl(phost, BLEND_FUNC(ONE, ZERO));
	EVE_CoCmd_dl(phost, LINE_WIDTH(innerRadius + 32));
	EVE_CoCmd_dl(phost, VERTEX2F(x0, y0));
	EVE_CoCmd_dl(phost, VERTEX2F(x1, y1));

	// Inner alpha edge mask
	EVE_CoCmd_dl(phost, STENCIL_FUNC(ALWAYS, 1, 1));
	EVE_CoCmd_dl(phost, STENCIL_OP(REPLACE, REPLACE));
	EVE_CoCmd_dl(phost, BLEND_FUNC(ZERO, ONE_MINUS_SRC_ALPHA));
	EVE_CoCmd_dl(phost, COLOR_A(255));
	EVE_CoCmd_dl(phost, LINE_WIDTH(innerRadius));
	EVE_CoCmd_dl(phost, VERTEX2F(x0, y0));
	EVE_CoCmd_dl(phost, VERTEX2F(x1, y1));

	// Inner color, outer rect stencil mask
	EVE_CoCmd_dl(phost, COLOR_MASK(1, 1, 1, 1));
	EVE_CoCmd_dl(phost, BLEND_FUNC(DST_ALPHA, ONE_MINUS_DST_ALPHA));
	// EVE_CoCmd_dl(phost, LINE_WIDTH(innerRadius));
	EVE_CoCmd_dl(phost, VERTEX2F(x0, y0));
	EVE_CoCmd_dl(phost, VERTEX2F(x1, y1));

	// Outer rect
	EVE_CoCmd_dl(phost, STENCIL_FUNC(NOTEQUAL, 1, 255));
	EVE_CoCmd_dl(phost, BLEND_FUNC(SRC_ALPHA, ONE_MINUS_SRC_ALPHA));
	EVE_CoCmd_dl(phost, COLOR_A(ESD_DECOMPOSE_ALPHA(color)));
	EVE_CoCmd_dl(phost, LINE_WIDTH(outerRadius));
	EVE_CoCmd_dl(phost, VERTEX2F(x0, y0));
	EVE_CoCmd_dl(phost, VERTEX2F(x1, y1));

	// Restore rendering context, ESD display list optimizations functions should be used again after this.
	EVE_CoCmd_dl(phost, RESTORE_CONTEXT());

	/* ---- */
	/* NOTE: Bypassed CoDl optimizer on purpose inside a SAVE_CONTEXT block */
	/* ---- */

	EVE_CoDl_end(phost);
}

// Rectangle with a single radius and per-corner on/off toggle.
// Draws a fully rounded rectangle, then squares off any corner whose flag is false
// by overdrawing a filled rectangle of the same color on that corner.
ESD_CORE_EXPORT void Esd_Render_MultiRadiusRect(
    int32_t x, int32_t y, int32_t width, int32_t height,
    int32_t radius,
    bool roundTopLeft, bool roundTopRight,
    bool roundBottomRight, bool roundBottomLeft,
    esd_argb32_t color)
{
	// Clamp radius to be non-negative and within half the rectangle dimensions
	if (radius < 0) radius = 0;
	if (radius > (width  >> 1)) radius = width  >> 1;
	if (radius > (height >> 1)) radius = height >> 1;

	// Step 1: Draw a fully rounded rectangle (all four corners use radius)
	Esd_Render_RectF(x << 4, y << 4, width << 4, height << 4, radius << 4, color);

	// Top-left corner
	if (!roundTopLeft)
	{
		Esd_Render_RectF(
		    (esd_int32_f4_t)(x << 4),
		    (esd_int32_f4_t)(y << 4),
		    (esd_int32_f4_t)(radius << 4),
		    (esd_int32_f4_t)(radius << 4),
		    10,
		    color);
	}

	// Top-right corner
	if (!roundTopRight)
	{
		Esd_Render_RectF(
		    (esd_int32_f4_t)((x + width - radius) << 4),
		    (esd_int32_f4_t)(y << 4),
		    (esd_int32_f4_t)(radius << 4),
		    (esd_int32_f4_t)(radius << 4),
		    10,
		    color);
	}

	// Bottom-right corner
	if (!roundBottomRight)
	{
		Esd_Render_RectF(
		    (esd_int32_f4_t)((x + width  - radius) << 4),
		    (esd_int32_f4_t)((y + height - radius) << 4),
		    (esd_int32_f4_t)(radius << 4),
		    (esd_int32_f4_t)(radius << 4),
		    10,
		    color);
	}

	// Bottom-left corner
	if (!roundBottomLeft)
	{
		Esd_Render_RectF(
		    (esd_int32_f4_t)(x << 4),
		    (esd_int32_f4_t)((y + height - radius) << 4),
		    (esd_int32_f4_t)(radius << 4),
		    (esd_int32_f4_t)(radius << 4),
		    10,
		    color);
	}
}

/* end of file */
