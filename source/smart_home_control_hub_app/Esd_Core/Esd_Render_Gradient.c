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
#include "Esd_GpuAlloc.h"
#include "Esd_BitmapHandle.h"
#include "Esd_Math.h"

#include "math.h"
#include "string.h"

// Switch to use coprocessor for scaling matrix. Uses more bitmap matrix entries in the display list
#define ESD_MULTIGRADIENT_CO_SCALE 0

// The maximum number of multi gradients that can be on screen at once, multiplied by two
#define ESD_MULTIGRADIENT_MAX_NB (1 << 6)
// Fifteen horizontal samples retain the left, center, and right stops at
// texels 0, 7, and 14. The last column and row duplicate the final edges.
#define ESD_MULTIGRADIENT_BITMAP_WIDTH 16
#define ESD_MULTIGRADIENT_BITMAP_HEIGHT 4
#define ESD_MULTIGRADIENT_HALF_SPAN ((ESD_MULTIGRADIENT_BITMAP_WIDTH - 2) / 2)
#define ESD_MULTIGRADIENT_X_SPAN (ESD_MULTIGRADIENT_HALF_SPAN * 2)
#define ESD_MULTIGRADIENT_CELL_BYTES (ESD_MULTIGRADIENT_BITMAP_WIDTH * ESD_MULTIGRADIENT_BITMAP_HEIGHT * 2)

// Interpolate each packed channel separately so RGB565/ARGB4 values cannot
// carry into neighboring channels. Endpoints remain identical to the cache key.
static uint16_t Esd_MultiGradient_Interpolate(uint16_t a, uint16_t b, int offset, bool alpha)
{
	int inverse = ESD_MULTIGRADIENT_HALF_SPAN - offset;
	int rounding = ESD_MULTIGRADIENT_HALF_SPAN / 2;
	uint16_t result = 0;
	if (alpha)
	{
		for (int shift = 0; shift < 16; shift += 4)
		{
			uint16_t channel = (((a >> shift) & 15) * inverse + ((b >> shift) & 15) * offset + rounding) / ESD_MULTIGRADIENT_HALF_SPAN;
			result |= channel << shift;
		}
	}
	else
	{
		uint16_t red = (((a >> 11) & 31) * inverse + ((b >> 11) & 31) * offset + rounding) / ESD_MULTIGRADIENT_HALF_SPAN;
		uint16_t green = (((a >> 5) & 63) * inverse + ((b >> 5) & 63) * offset + rounding) / ESD_MULTIGRADIENT_HALF_SPAN;
		uint16_t blue = ((a & 31) * inverse + (b & 31) * offset + rounding) / ESD_MULTIGRADIENT_HALF_SPAN;
		result = (red << 11) | (green << 5) | blue;
	}
	return result;
}

static esd_argb32_t Esd_MultiGradient_Average(esd_argb32_t a, esd_argb32_t b)
{
	// Average each ARGB channel independently, without carrying into the next channel.
	return (a & b) + (((a ^ b) & 0xFEFEFEFE) >> 1);
}

static esd_argb32_t Esd_MultiGradient_Mix(esd_argb32_t a, esd_argb32_t b)
{
	// Add neighboring RGB colors, saturating each channel. Average alpha.
	uint32_t red = ((a >> 16) & 255) + ((b >> 16) & 255);
	uint32_t green = ((a >> 8) & 255) + ((b >> 8) & 255);
	uint32_t blue = (a & 255) + (b & 255);
	return (Esd_MultiGradient_Average(a, b) & 0xFF000000)
		| ((red > 255 ? 255 : red) << 16)
		| ((green > 255 ? 255 : green) << 8)
		| (blue > 255 ? 255 : blue);
}

ESD_CORE_EXPORT void Esd_Render_MultiGradient(int16_t x, int16_t y, int16_t width, int16_t height, esd_argb32_t topLeft, esd_argb32_t topRight, esd_argb32_t bottomLeft, esd_argb32_t bottomRight)
{

	Esd_Render_MultiGradient_ex(x, y, width, height, ESD_FOUR_CORNER, topLeft | 0xFF000000, topRight | 0xFF000000, bottomLeft | 0xFF000000, bottomRight | 0xFF000000);
}

ESD_CORE_EXPORT void Esd_Render_MultiGradient_ex(int16_t x, int16_t y, int16_t width, int16_t height, uint8_t type, esd_argb32_t color1, esd_argb32_t color2, esd_argb32_t color3, esd_argb32_t color4)
{
	EVE_HalContext *phost = Esd_GetHost();
	Esd_Context *ec = Esd_CurrentContext;
	uint32_t addr;
	bool alpha;
	// Compact 4x4 control palette remains the cache key for the expanded texture.
	uint16_t color[16];

	esd_argb32_t topLeft;
	esd_argb32_t topRight;
	esd_argb32_t bottomLeft;
	esd_argb32_t bottomRight;
	esd_argb32_t centerTop;
	esd_argb32_t centerRight;
	esd_argb32_t centerBottom;
	esd_argb32_t centerLeft;

	if(type == ESD_SPECTRUM)
	{
		topLeft = Esd_MultiGradient_Mix(color1, color4);
		topRight = Esd_MultiGradient_Mix(color1, color2);
		bottomLeft = Esd_MultiGradient_Mix(color3, color4);
		bottomRight = Esd_MultiGradient_Mix(color3, color2);
		centerTop = color1;
		centerRight = color2;
		centerBottom = color3;
		centerLeft = color4;
	}
	else
	{
		topLeft = color1;
		topRight = color2;
		bottomLeft = color4;
		bottomRight = color3;
		centerTop = Esd_MultiGradient_Average(color1, color2);
		centerRight = Esd_MultiGradient_Average(color2, color3);
		centerBottom = Esd_MultiGradient_Average(color3, color4);
		centerLeft = Esd_MultiGradient_Average(color4, color1);
	}

	esd_argb32_t center = Esd_MultiGradient_Average(Esd_MultiGradient_Average(centerTop, centerRight), Esd_MultiGradient_Average(centerBottom, centerLeft));

	// Don't render empty
	if (width <= 0 || height <= 0)
		return;

	// Get address of RAM_G used for gradient palette
	addr = Esd_GpuAlloc_Get(Esd_GAlloc, ec->MultiGradientGpuHandle);
	if (addr == GA_INVALID)
	{
		// Allocate enough memory for 32 gradients.
		// Two bytes * 16x4 texels * 64 gradients, 32 per frame flip (8 KiB).
		ec->MultiGradientGpuHandle = Esd_GpuAlloc_Alloc(Esd_GAlloc, ESD_MULTIGRADIENT_CELL_BYTES * ESD_MULTIGRADIENT_MAX_NB, GA_GC_FLAG);
		addr = Esd_GpuAlloc_Get(Esd_GAlloc, ec->MultiGradientGpuHandle);
		if (addr == GA_INVALID)
		{
			eve_printf_debug("Unable to allocate RAM_G for MultiGradient\n");
			return;
		}
#ifdef ESD_MULTIGRADIENT_CACHE
		memset(ec->MultiGradientCache, 0, sizeof(ec->MultiGradientCache));
		ec->MultiGradientCacheIdx = 0;
		EVE_CoCmd_memZero(phost, addr + (ec->MultiGradientCell * ESD_MULTIGRADIENT_CELL_BYTES), ESD_MULTIGRADIENT_CELL_BYTES);
		++ec->MultiGradientCell;
		ec->MultiGradientCell &= (ESD_MULTIGRADIENT_MAX_NB - 1);
#endif
	}
	if (addr == GA_INVALID)
	{
		eve_printf_debug("Unable to allocate RAM_G for MultiGradient\n");
		return;
	}

	// Check if the colors have alpha, if so we'll use ARGB4, otherwise RGB565
	alpha = topLeft < 0xFF000000 || topRight < 0xFF000000 || bottomLeft < 0xFF000000 || bottomRight < 0xFF000000
	    || centerTop < 0xFF000000 || centerRight < 0xFF000000 || centerBottom < 0xFF000000 || centerLeft < 0xFF000000;
	if (alpha)
	{
		color[0] = ESD_COLOR_ARGB4(topLeft);
		color[1] = ESD_COLOR_ARGB4(centerTop);
		color[2] = ESD_COLOR_ARGB4(topRight);
		color[3] = color[2];
		color[4] = ESD_COLOR_ARGB4(centerLeft);
		color[5] = ESD_COLOR_ARGB4(center);
		color[6] = ESD_COLOR_ARGB4(centerRight);
		color[7] = color[6];
		color[8] = ESD_COLOR_ARGB4(bottomLeft);
		color[9] = ESD_COLOR_ARGB4(centerBottom);
		color[10] = ESD_COLOR_ARGB4(bottomRight);
		color[11] = color[10];
	}
	else
	{
		color[0] = ESD_COLOR_RGB565(topLeft);
		color[1] = ESD_COLOR_RGB565(centerTop);
		color[2] = ESD_COLOR_RGB565(topRight);
		color[3] = color[2];
		color[4] = ESD_COLOR_RGB565(centerLeft);
		color[5] = ESD_COLOR_RGB565(center);
		color[6] = ESD_COLOR_RGB565(centerRight);
		color[7] = color[6];
		color[8] = ESD_COLOR_RGB565(bottomLeft);
		color[9] = ESD_COLOR_RGB565(centerBottom);
		color[10] = ESD_COLOR_RGB565(bottomRight);
		color[11] = color[10];
	}
	// Pad the compact control palette; expand its horizontal intervals on upload.
	for (int i = 0; i < 4; ++i)
		color[12 + i] = color[8 + i];

	// Select cell address directly
	uint32_t paletteBase = addr;
	addr += (ec->MultiGradientCell * ESD_MULTIGRADIENT_CELL_BYTES);

#ifdef ESD_MULTIGRADIENT_CACHE
	bool cached = false;
	for (int16_t i = 7; i >= 0; --i)
	{
		if (ec->MultiGradientCache[i].Alpha == alpha && memcmp(ec->MultiGradientCache[i].Values, color, sizeof(color)) == 0)
		{
			// If i == (ec->MultiGradientCacheIdx - 1),
			// then the cell will be (ec->MultiGradientCell - 1).
			// Adjust addr accordingly.
			int16_t cellOffset = ec->MultiGradientCacheIdx - i;
			if (cellOffset <= 0)
				cellOffset += 8;
			uint16_t cell = (ec->MultiGradientCell + ESD_MULTIGRADIENT_MAX_NB - cellOffset) & (ESD_MULTIGRADIENT_MAX_NB - 1);
			addr = paletteBase + (cell * ESD_MULTIGRADIENT_CELL_BYTES);
			cached = true;
			break;
		}
	}
	if (!cached)
#endif
	{
		// Write gradient palette to RAM_G
		EVE_CoCmd_memWrite(phost, addr, ESD_MULTIGRADIENT_CELL_BYTES);
		for (int row = 0; row < ESD_MULTIGRADIENT_BITMAP_HEIGHT; ++row)
		{
			for (int column = 0; column < ESD_MULTIGRADIENT_BITMAP_WIDTH; ++column)
			{
				int segment = column > ESD_MULTIGRADIENT_HALF_SPAN ? 1 : 0;
				int offset = column - segment * ESD_MULTIGRADIENT_HALF_SPAN;
				if (offset > ESD_MULTIGRADIENT_HALF_SPAN)
					offset = ESD_MULTIGRADIENT_HALF_SPAN;
				int index = row * 4 + segment;
				EVE_Cmd_wr16(phost, Esd_MultiGradient_Interpolate(color[index], color[index + 1], offset, alpha));
			}
		}
#ifdef ESD_MULTIGRADIENT_CACHE
		memcpy(ec->MultiGradientCache[ec->MultiGradientCacheIdx].Values, color, sizeof(color));
		ec->MultiGradientCache[ec->MultiGradientCacheIdx].Alpha = alpha;
#endif

		// Move to the next cell in the bitmap for next gradient
		++ec->MultiGradientCell;
		ec->MultiGradientCell &= (ESD_MULTIGRADIENT_MAX_NB - 1);
#ifdef ESD_MULTIGRADIENT_CACHE
		++ec->MultiGradientCacheIdx;
		ec->MultiGradientCacheIdx &= 7;
#endif
	}

	// Set required state
	EVE_CoDl_colorArgb_ex(phost, ESD_ARGB_WHITE);

	// Use the scratch handle
	EVE_CoDl_bitmapHandle(phost, ESD_CO_SCRATCH_HANDLE);
	EVE_CoDl_vertexFormat(phost, 0);
	EVE_CoDl_begin(phost, BITMAPS);

	/* ---- */
	/* NOTE: Bypassing CoDl optimizer on purpose inside a SAVE_CONTEXT block */
	/* ---- */

	// Use local rendering context, bypass ESD display list functions.
	// This is useful here, since we're changing bitmap transform matrices, which may use a lot of display list entries.
	EVE_CoCmd_dl(Esd_Host, SAVE_CONTEXT());

	// Initialize the bitmap options
	EVE_CoCmd_dl(Esd_Host, BITMAP_LAYOUT(alpha ? ARGB4 : RGB565, ESD_MULTIGRADIENT_BITMAP_WIDTH * 2, ESD_MULTIGRADIENT_BITMAP_HEIGHT));
	EVE_CoCmd_dl(Esd_Host, BITMAP_SIZE(BILINEAR, REPEAT, REPEAT, width, height));

	EVE_CoCmd_dl(Esd_Host, BITMAP_SOURCE(addr));

	// Small horizontal coefficients lose their fine-coordinate contribution in
	// EVE's split X multiply (A >> 7), producing 16-pixel-wide vertical bands.
	// Expand both horizontal control intervals to seven texels each so A is
	// seven times larger. Keep the original vertical stops at texels 0, 1, 2.
	{
		EVE_CoCmd_dl(Esd_Host, BITMAP_TRANSFORM_A((ESD_MULTIGRADIENT_X_SPAN * 0x0100) / width));
		EVE_CoCmd_dl(Esd_Host, BITMAP_TRANSFORM_E(0x0200 / height));
	}
	// The middle stops remain at half the output size: X=7 and Y=1.
	EVE_CoCmd_dl(Esd_Host, BITMAP_TRANSFORM_B(0));
	EVE_CoCmd_dl(Esd_Host, BITMAP_TRANSFORM_C(0));
	EVE_CoCmd_dl(Esd_Host, BITMAP_TRANSFORM_D(0));
	EVE_CoCmd_dl(Esd_Host, BITMAP_TRANSFORM_F(0));

	{
		EVE_CoCmd_dl(Esd_Host, VERTEX2II(x, y, ESD_CO_SCRATCH_HANDLE, 0));
	}

	// Restore rendering context, ESD display list optimizations functions should be used again after this.
	EVE_CoCmd_dl(Esd_Host, RESTORE_CONTEXT());

	/* ---- */
	/* NOTE: Bypassed CoDl optimizer on purpose inside a SAVE_CONTEXT block */
	/* ---- */

	EVE_CoDl_end(phost);
}

ESD_CORE_EXPORT void Esd_Render_MultiGradient_Rounded(int16_t x, int16_t y, int16_t width, int16_t height, esd_int32_f4_t radius, uint8_t alpha, esd_argb32_t topLeft, esd_argb32_t topRight, esd_argb32_t bottomLeft, esd_argb32_t bottomRight)
{
	Esd_Render_MultiGradient_Rounded_ex(x, y, width, height, radius, alpha, ESD_FOUR_CORNER, topLeft, topRight, bottomLeft, bottomRight);
}

ESD_CORE_EXPORT void Esd_Render_MultiGradient_Rounded_ex(int16_t x, int16_t y, int16_t width, int16_t height, esd_int32_f4_t radius, uint8_t alpha, uint8_t type, esd_argb32_t color1, esd_argb32_t color2, esd_argb32_t color3, esd_argb32_t color4)
{
	EVE_HalContext *phost = Esd_GetHost();

	// EVE_CoDl_saveContext(phost);

	// Set alpha of the target rendering area to 255
	// EVE_CoDl_clear_COLOR_A(255);
	// Esd_Rect16 scissor = Esd_Scissor_Set(globalRect);
	// EVE_CoDl_clear(1, 0, 0);
	// Esd_Scissor_Reset(scissor);
	EVE_CoDl_colorArgb_ex(phost, ESD_ARGB_WHITE);
	EVE_CoDl_colorMask(Esd_Host, 0, 0, 0, 1);
	EVE_CoDl_lineWidth(phost, 16);
	EVE_CoDl_begin(phost, RECTS);
	EVE_CoDl_vertexFormat(phost, 0);
	EVE_CoDl_vertex2f(phost, x, y);
	EVE_CoDl_vertex2f(phost, x + width, y + height);
	EVE_CoDl_end(phost);
	EVE_CoDl_colorMask(Esd_Host, 1, 1, 1, 1);

	// Draw rounded rectangle as masking shape
	EVE_CoDl_blendFunc(Esd_Host, ZERO, ONE_MINUS_SRC_ALPHA);
	Esd_Render_RectF(x << 4, y << 4, width << 4, height << 4, radius, ESD_COMPOSE_RGB_ALPHA(0xFFFFFF, alpha));

	// Draw color using mask alpha
	EVE_CoDl_blendFunc(Esd_Host, ONE_MINUS_DST_ALPHA, ONE);
	Esd_Render_MultiGradient_ex(x, y, width, height, type, color1 | 0xFF000000, color2 | 0xFF000000, color3 | 0xFF000000, color4 | 0xFF000000);

	// Restore context
	// EVE_CoDl_restoreContext(phost);
	EVE_CoDl_blendFunc_default(Esd_Host);
}

ESD_CORE_EXPORT void Esd_Render_RectF_Grad(esd_int32_f4_t x, esd_int32_f4_t y, esd_int32_f4_t w, esd_int32_f4_t h, esd_argb32_t color1, esd_argb32_t color2, int16_t direction, uint8_t style)
{

	EVE_HalContext *phost = Esd_GetHost();

	int16_t x0 = x >> 4;
	int16_t y0 = y >> 4;
	int16_t w1 = w >> 4;
	int16_t h1 = h >> 4;

	// Don't render empty
	if (w1 == 0 || h1 == 0)
		return;

	// FIXME: Use rect for parameters
	Esd_Rect16 rect = {
		.X = x0,
		.Y = y0,
		.Width = w1,
		.Height = h1,
	};

	if (color1 == color2)
	{
		// Not a gradient
		EVE_CoDl_saveContext(phost);
		Esd_Scissor_Set(rect);
		Esd_Render_Rect(x0, y0, w1, h1, 1, color1);
		EVE_CoDl_restoreContext(phost);
		return;
	}

	eve_scope()
	{
		int16_t x1 = x0 + (w1 >> 1);
		int16_t y1 = y0 + (h1 >> 1);
		int16_t dx, dy = 0;

		// FIXME / REGRESSION: needs a non-float (fixed-point) implementation.
		// esd_core is float-free by design (embedded targets have no FPU), but
		// the gradient-direction math below uses double sin/cos/sqrt and M_PI,
		// which drags floating point and a libm dependency into the core (see
		// the TEMPORARY link in esd_core/CMakeLists.txt). To remove it:
		//  - the ESD_PERPENDICULAR_STYLE_* cases are axis-aligned (0/90/180/270),
		//    so sin/cos collapse to 0/±1 (no trig needed at all);
		//  - the arbitrary-angle path needs a fixed-point sin/cos (LUT/CORDIC)
		//    and an integer sqrt.
		double radius, sine, cosine = 0;

		if (style == ESD_PERPENDICULAR_STYLE_OFF)
		{
			// printf("ESD_PERPENDICULAR_STYLE_OFF\n");
			radius = direction * M_PI / 180.0f;
			sine = sin(radius), cosine = cos(radius);

			int32_t wwhh = (int32_t)w1 * w1 + (int32_t)h1 * h1;
			int16_t l = (int16_t)(sqrt((double)wwhh * 0.8)); // use 80% to apply gradient effect
			int16_t half = l >> 1;
			dy = (int16_t)(half * sine);
			dx = (int16_t)(half * cosine);
		}
		else
		{
			// printf("ESD_PERPENDICULAR_STYLE_ON\n");
			switch (style)
			{
			case ESD_PERPENDICULAR_STYLE_0:
				direction = 0;
				break;
			case ESD_PERPENDICULAR_STYLE_90:
				direction = 90;
				break;
			case ESD_PERPENDICULAR_STYLE_180:
				direction = 180;
				break;
			case ESD_PERPENDICULAR_STYLE_270:
				direction = 270;
				break;
			default:
				direction = 0;
				break;
			}

			radius = direction * M_PI / 180.0f;
			sine = sin(radius), cosine = cos(radius);

			dx = (int16_t)(0.4 * w1 * cosine);
			dy = (int16_t)(0.4 * h1 * sine);
		}

		Esd_Rect16 s = Esd_Scissor_Set(rect);
		EVE_CoCmd_gradient(phost, x1 - dx, y1 - dy, color1, x1 + dx, y1 + dy, color2); // original
		Esd_Scissor_Reset(s);
	}
}

ESD_CORE_EXPORT void Esd_Render_Rect_Grad(int32_t x, int32_t y, esd_int32_f4_t w, esd_int32_f4_t h, esd_argb32_t color1, esd_argb32_t color2, int16_t direction, uint8_t style)
{
	Esd_Render_RectF_Grad(x << 4, y << 4, w << 4, h << 4, color1, color2, direction, style);
}

/* end of file */
