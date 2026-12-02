/**
 * @file EVE_CoDl.h
 * @brief EVE's co-processor command
 *
 * The purpose of this header is to provide a simplified interface to display list instructions.
 * The functions do not match 1:1 with the display list instructions. Some instructions are combined
 * to simplify compatibility between platforms. (For example, BITMAP_SIZE and BITMAP_SIZE_H.)
 * All functions write to the display list through EVE_CoCmd_dl.
 *
 * If EVE_DL_OPTIMIZE is set to 1 in EVE_Config, these functions will ignore duplicate calls.
 * To bypass optmization, call `EVE_CoCmd_dl` directly (within a subroutine or saved context.)
 *
 * If ESD_DL_END_PRIMITIVE is set to 0 in EVE_Config, the END() instruction will be avoided.
 *
 * Compatibility:
 * - EVE_CoDl_vertexFormat and EVE_CoDl_vertex2f implement fallback functionality for
 *   VERTEX_FORMAT, VERTEX_TRANSLATE_X, and VERTEX_TRANSLATE_Y on FT80X series.
 * - EVE_CoDl_bitmapSize calls BITMAP_SIZE_H on FT81X series and higher.
 * - EVE_CoDl_bitmapLayout calls BITMAP_LAYOUT_H on FT81X series and higher.
 * - EVE_CoDl_bitmapTransform{A,B,D,E}_ex emit BITMAP_TRANSFORM_*_EXT on BT81X and higher.
 *   On FT81X and earlier (no precision bit), they fall back to BITMAP_TRANSFORM_*; if
 *   p=1 (s1.15) is requested, the value is right-shifted by 7 to s8.8 (lossy).
 *
 * @author Bridgetek
 *
 * @date 2018
 *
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

#ifndef EVE_CO_DL__H
#define EVE_CO_DL__H

#include "EVE_CoCmd.h"

#define EVE_VERTEX2F_MIN -16384L
#define EVE_VERTEX2F_MAX 16383L
#define EVE_VERTEX2II_MIN 0UL
#define EVE_VERTEX2II_MAX 511UL
/**
 * @param phost Pointer to Hal context
 */
EVE_HAL_EXPORT void EVE_CoDlImpl_resetDlState(EVE_HalContext *phost);
/**
 * @param phost Pointer to Hal context
 */
EVE_HAL_EXPORT void EVE_CoDlImpl_resetCoState(EVE_HalContext *phost);

/**
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoDl_display(EVE_HalContext *phost)
{
	EVE_CoCmd_dl(phost, DISPLAY());
}

/* Fixed point vertex with subprecision depending on current vertex format */
ESD_FUNCTION(EVE_CoDl_vertex2f, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t)
ESD_PARAMETER(y, Type = int16_t)
/**
 * @brief Fixed point vertex with subprecision depending on current vertex format
 *
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 */
static inline void EVE_CoDl_vertex2f(EVE_HalContext *phost, int16_t x, int16_t y)
{
	if (EVE_CHIPID < EVE_FT810)
	{
		/* Compatibility */
		x <<= EVE_DL_STATE.VertexFormat; /* 4 - frac */
		y <<= EVE_DL_STATE.VertexFormat; /* 4 - frac */
		x += EVE_DL_STATE.VertexTranslateX;
		y += EVE_DL_STATE.VertexTranslateY;
	}
	EVE_CoCmd_dl(phost, VERTEX2F(x, y));
}

/**
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 * @param handle
 * @param cell
 * @note Compatibility for FT80X series
 */
EVE_HAL_EXPORT void EVE_CoDlImpl_vertex2ii_translate(EVE_HalContext *phost, uint16_t x, uint16_t y, uint8_t handle, uint8_t cell);

ESD_FUNCTION(EVE_CoDl_vertex2ii, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = uint16_t)
ESD_PARAMETER(y, Type = uint16_t)
ESD_PARAMETER(handle, Type = uint8_t)
ESD_PARAMETER(cell, Type = uint8_t)
/**
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 * @param handle
 * @param cell
 */
inline static void EVE_CoDl_vertex2ii(EVE_HalContext *phost, uint16_t x, uint16_t y, uint8_t handle, uint8_t cell)
{
	if (EVE_CHIPID < EVE_FT810 && (EVE_DL_STATE.VertexTranslateX || EVE_DL_STATE.VertexTranslateY))
	{
		/* Compatibility for FT80X series */
		EVE_CoDlImpl_vertex2ii_translate(phost, x, y, handle, cell);
	}
	else
	{
		EVE_CoCmd_dl(phost, VERTEX2II(x, y, handle, cell));
	}
}

/**
 * @param phost Pointer to Hal context
 * @param addr
 */
inline static void EVE_CoDl_bitmapSource(EVE_HalContext *phost, uint32_t addr)
{
	EVE_CoCmd_dl(phost, BITMAP_SOURCE(addr));
}

/**
 * @param phost Pointer to Hal context
 * @param addr
 * @param flash
 */
inline static void EVE_CoDl_bitmapSource_ex(EVE_HalContext *phost, uint32_t addr, bool flash)
{
	    if (!flash)
		EVE_CoDl_bitmapSource(phost, addr);
}

/* Specify clear color RGB */
ESD_FUNCTION(EVE_CoDl_clearColorRgb_ex, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(c, Type = esd_rgb32_t, DisplayName = "Color")
/**
 * @brief Specify clear color RGB
 *
 * @param phost Pointer to Hal context
 * @param c clear color
 */
inline static void EVE_CoDl_clearColorRgb_ex(EVE_HalContext *phost, uint32_t c)
{
	EVE_CoCmd_dl(phost, CLEAR_COLOR_RGB(0, 0, 0) | (c & 0xFFFFFF));
}

/**
 * @brief Specify clear color RGB
 *
 * @param phost Pointer to Hal context
 * @param r
 * @param g
 * @param b
 */
inline static void EVE_CoDl_clearColorRgb(EVE_HalContext *phost, uint8_t r, uint8_t g, uint8_t b)
{
	EVE_CoCmd_dl(phost, CLEAR_COLOR_RGB(r, g, b));
}

/* Specify clear alpha channel */
ESD_FUNCTION(EVE_CoDl_clearColorA, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(alpha, Type = uint8_t, DisplayName = "Alpha", Default = 255, Min = 0, Max = 255)
/**
 * @brief Specify clear alpha channel
 *
 * @param phost Pointer to Hal context
 * @param alpha
 */
inline static void EVE_CoDl_clearColorA(EVE_HalContext *phost, uint8_t alpha)
{
	EVE_CoCmd_dl(phost, CLEAR_COLOR_A(alpha));
}

/* Specify clear color: Alpha (bits 31:24) + RGB (bits 23:0) */
ESD_FUNCTION(EVE_CoDl_clearColorArgb_ex, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(c, Type = esd_argb32_t, DisplayName = "Color")
/**
 * @brief Specify clear color: Alpha (bits 31:24) + RGB (bits 23:0)
 *
 * @param phost Pointer to Hal context
 * @param c clear color
 */
inline static void EVE_CoDl_clearColorArgb_ex(EVE_HalContext *phost, uint32_t c)
{
	EVE_CoDl_clearColorRgb_ex(phost, c);
	EVE_CoDl_clearColorA(phost, c >> 24);
}

/* Set current tag. Must be returned to EVE_TAG_NONE (255) after usage,
to ensure next widgets don't draw with invalid tag. Maximum value is 255 on FT80X, FT81X, BT81X, and BT88X */
ESD_FUNCTION(EVE_CoDl_tag, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(s, Type = eve_tag_t, DisplayName = "Tag", Default = 255, Min = 1, Max = 16777215)
/**
 * @brief Set current tag.
 *
 * @warning: Must be returned to 255 after usage, to ensure next widgets don't draw with invalid tag
 * @param phost Pointer to Hal context
 * @param s
 */
inline static void EVE_CoDl_tag(EVE_HalContext *phost, eve_tag_t s)
{
	EVE_CoCmd_dl(phost, TAG(s));
}

/* Specify color RGB */
ESD_FUNCTION(EVE_CoDl_colorRgb_ex, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(c, Type = esd_rgb32_t, DisplayName = "Color")
/**
 * @brief Specify color RGB
 *
 * @param phost Pointer to Hal context
 * @param c
 */
inline static void EVE_CoDl_colorRgb_ex(EVE_HalContext *phost, uint32_t c)
{
	uint32_t rgb = c & 0xFFFFFF;
#if EVE_DL_OPTIMIZE
	if (rgb != EVE_DL_STATE.ColorRGB)
	{
#endif
		EVE_CoCmd_dl(phost, COLOR_RGB(0, 0, 0) | (c & 0xFFFFFF));
#if EVE_DL_OPTIMIZE
		EVE_DL_STATE.ColorRGB = rgb;
	}
#endif
}

/**
 * @brief Specify color RGB
 *
 * @param phost Pointer to Hal context
 * @param r
 * @param g
 * @param b
 */
inline static void EVE_CoDl_colorRgb(EVE_HalContext *phost, uint8_t r, uint8_t g, uint8_t b)
{
	uint32_t rgb = ((uint32_t)r << 16) | ((uint32_t)g << 8) | ((uint32_t)b);
	EVE_CoDl_colorRgb_ex(phost, rgb);
}

/* Specify alpha channel */
ESD_FUNCTION(EVE_CoDl_colorA, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(alpha, Type = uint8_t, DisplayName = "Alpha", Default = 255, Min = 0, Max = 255)
/**
 * @brief Specify alpha channel
 *
 * @param phost Pointer to Hal context
 * @param alpha
 */
inline static void EVE_CoDl_colorA(EVE_HalContext *phost, uint8_t alpha)
{
#if EVE_DL_OPTIMIZE
	if (alpha != EVE_DL_STATE.ColorA)
	{
#endif
		EVE_CoCmd_dl(phost, COLOR_A(alpha));
#if EVE_DL_OPTIMIZE
		EVE_DL_STATE.ColorA = alpha;
	}
#endif
}

/* Specify color: Alpha (bits 31:24) + RGB (bits 23:0) */
ESD_FUNCTION(EVE_CoDl_colorArgb_ex, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(c, Type = esd_argb32_t, DisplayName = "Color")
/**
 * @brief Specify color: Alpha (bits 31:24) + RGB (bits 23:0)
 *
 * @param phost Pointer to Hal context
 * @param c
 */
inline static void EVE_CoDl_colorArgb_ex(EVE_HalContext *phost, uint32_t c)
{
	EVE_CoDl_colorRgb_ex(phost, c);
	EVE_CoDl_colorA(phost, c >> 24);
}

/* Specify bitmap handle, see BITMAP_HANDLE */
ESD_FUNCTION(EVE_CoDl_bitmapHandle, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(handle, Type = uint8_t, Min = 0, Max = 31)
/**
 * @brief Specify bitmap handle, see BITMAP_HANDLE
 *
 * @param phost Pointer to Hal context
 * @param handle
 */
inline static void EVE_CoDl_bitmapHandle(EVE_HalContext *phost, uint8_t handle)
{
#if EVE_DL_OPTIMIZE
	if (handle != EVE_DL_STATE.Handle)
	{
#endif
		EVE_CoCmd_dl(phost, BITMAP_HANDLE(handle));
#if EVE_DL_OPTIMIZE
		EVE_DL_STATE.Handle = handle;
	}
#endif
}

/* Specify cell number for bitmap, see CELL */
ESD_FUNCTION(EVE_CoDl_cell, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(cell, Type = uint8_t, Min = 0, Max = 255)
/**
 * @brief Specify cell number for bitmap, see CELL
 *
 * @param phost Pointer to Hal context
 * @param cell
 */
inline static void EVE_CoDl_cell(EVE_HalContext *phost, uint8_t cell)
{
#if EVE_DL_OPTIMIZE
	if (cell != EVE_DL_STATE.Cell)
	{
#endif
		EVE_CoCmd_dl(phost, CELL(cell));
#if EVE_DL_OPTIMIZE
		EVE_DL_STATE.Cell = cell;
	}
#endif
}

/**
 * @param phost Pointer to Hal context
 * @param format
 * @param linestride
 * @param height
 */
static inline void EVE_CoDl_bitmapLayout(EVE_HalContext *phost, uint8_t format, uint16_t linestride, uint16_t height)
{
	EVE_CoCmd_dl(phost, BITMAP_LAYOUT(format, linestride, height));
}

/**
 * @param phost Pointer to Hal context
 * @param filter
 * @param wrapx
 * @param wrapy
 * @param width
 * @param height
 */
static inline void EVE_CoDl_bitmapSize(EVE_HalContext *phost, uint8_t filter, uint8_t wrapx, uint8_t wrapy, uint16_t width, uint16_t height)
{
	EVE_CoCmd_dl(phost, BITMAP_SIZE(filter, wrapx, wrapy, width, height));
}

/**
 * @param phost Pointer to Hal context
 * @param func
 * @param ref
 */
static inline void EVE_CoDl_alphaFunc(EVE_HalContext *phost, uint8_t func, uint8_t ref)
{
	EVE_CoCmd_dl(phost, ALPHA_FUNC(func, ref));
}

/**
 * @param phost Pointer to Hal context
 * @param func
 * @param ref
 * @param mask
 */
static inline void EVE_CoDl_stencilFunc(EVE_HalContext *phost, uint8_t func, uint8_t ref, uint8_t mask)
{
	EVE_CoCmd_dl(phost, STENCIL_FUNC(func, ref, mask));
}

/**
 * @param phost Pointer to Hal context
 * @param src
 * @param dst
 */
static inline void EVE_CoDl_blendFunc(EVE_HalContext *phost, uint8_t src, uint8_t dst)
{
	EVE_CoCmd_dl(phost, BLEND_FUNC(src, dst));
}

/**
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoDl_blendFunc_default(EVE_HalContext *phost)
{
	EVE_CoDl_blendFunc(phost, SRC_ALPHA, ONE_MINUS_SRC_ALPHA); /* TODO: Add default calls for all display list state instructions */
}

/**
 * @param phost Pointer to Hal context
 * @param sfail
 * @param spass
 */
static inline void EVE_CoDl_stencilOp(EVE_HalContext *phost, uint8_t sfail, uint8_t spass)
{
	EVE_CoCmd_dl(phost, STENCIL_OP(sfail, spass));
}

ESD_FUNCTION(EVE_CoDl_pointSize, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(size, Type = esd_int16_f4_t)
/**
 * @param phost Pointer to Hal context
 * @param size
 */
inline static void EVE_CoDl_pointSize(EVE_HalContext *phost, int16_t size)
{
#if EVE_DL_OPTIMIZE
	if (size != EVE_DL_STATE.PointSize)
	{
#endif
		EVE_CoCmd_dl(phost, POINT_SIZE(size));
#if EVE_DL_OPTIMIZE
		EVE_DL_STATE.PointSize = size;
	}
#endif
}

ESD_FUNCTION(EVE_CoDl_lineWidth, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(width, Type = esd_int16_f4_t)
/**
 * @param phost Pointer to Hal context
 * @param width
 */
inline static void EVE_CoDl_lineWidth(EVE_HalContext *phost, int16_t width)
{
#if EVE_DL_OPTIMIZE
	if (width != EVE_DL_STATE.LineWidth)
	{
#endif
		EVE_CoCmd_dl(phost, LINE_WIDTH(width));
#if EVE_DL_OPTIMIZE
		EVE_DL_STATE.LineWidth = width;
	}
#endif
}

/**
 * @param phost Pointer to Hal context
 * @param s
 */
static inline void EVE_CoDl_clearStencil(EVE_HalContext *phost, uint8_t s)
{
	EVE_CoCmd_dl(phost, CLEAR_STENCIL(s));
}

/**
 * @param phost Pointer to Hal context
 * @param s
 */
static inline void EVE_CoDl_clearTag(EVE_HalContext *phost, eve_tag_t s)
{
	EVE_CoCmd_dl(phost, CLEAR_TAG(s));
}

/**
 * @param phost Pointer to Hal context
 * @param mask
 */
static inline void EVE_CoDl_stencilMask(EVE_HalContext *phost, uint8_t mask)
{
	EVE_CoCmd_dl(phost, STENCIL_MASK(mask));
}

/**
 * @param phost Pointer to Hal context
 * @param mask
 */
static inline void EVE_CoDl_tagMask(EVE_HalContext *phost, bool mask)
{
	EVE_CoCmd_dl(phost, TAG_MASK(mask));
}

/**
 * Set the A coefficient of the bitmap transform matrix (s8.8 format).
 *
 * A controls horizontal scaling based on local X coordinate.
 * tex_x += A * local_x
 *
 * @param phost Pointer to HAL context
 * @param v     Coefficient in s8.8 fixed-point (256 = 1.0)
 *              17-bit signed value: 1 sign + 8 integer + 8 fraction
 *              Range: -256.0 to +255.996
 *
 * @note For identity transform, set v=256
 * @note For 2x zoom (half-size texture mapping), set v=128
 * @note For horizontal flip, set v=-256 and adjust C offset
 */
static inline void EVE_CoDl_bitmapTransformA(EVE_HalContext *phost, int32_t v)
{
	EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_A((uint32_t)v));
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the A coefficient of the bitmap transform matrix with precision control.
 *
 * A controls horizontal scaling based on local X coordinate.
 * tex_x += A * local_x
 *
 * @param phost Pointer to HAL context
 * @param p     Precision select for 17-bit signed field:
 *              0 = s8.8: [sign(1)][int(8)][frac(8)], unity=256
 *              1 = s1.15: [sign(1)][int(1)][frac(15)], unity=32768
 * @param v     Coefficient in selected fixed-point format
 *              p=0: Range [-256.0, +255.996], 256 = 1.0
 *              p=1: Range [-2.0, +1.99997], 32768 = 1.0
 *
 * @note On FT81X and earlier the precision bit is not supported. p=1 values
 *       are converted to s8.8 by `v >>= 7` (lossy by 7 fractional bits).
 */
static inline void EVE_CoDl_bitmapTransformA_ex(EVE_HalContext *phost, bool p, int32_t v)
{
	{
		/* Compatibility for FT81X and earlier: no precision bit, only s8.8 */
		if (p)
			v >>= 7; /* s1.15 -> s8.8 (lossy) */
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_A((uint32_t)v));
	}
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the B coefficient of the bitmap transform matrix (s8.8 format).
 *
 * B controls horizontal shearing/rotation based on local Y coordinate.
 * tex_x += B * local_y
 *
 * @param phost Pointer to HAL context
 * @param v     Coefficient in s8.8 fixed-point (256 = 1.0)
 *              17-bit signed value: 1 sign + 8 integer + 8 fraction
 *              Range: -256.0 to +255.996
 *
 * @note For identity transform, set v=0
 * @note To map local_y to tex_x (90° rotation), set A=0, B=256
 */
static inline void EVE_CoDl_bitmapTransformB(EVE_HalContext *phost, int32_t v)
{
	EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_B((uint32_t)v));
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the B coefficient of the bitmap transform matrix with precision control.
 *
 * B controls horizontal shearing/rotation based on local Y coordinate.
 * tex_x += B * local_y
 *
 * @param phost Pointer to HAL context
 * @param p     Precision select for 17-bit signed field:
 *              0 = s8.8: [sign(1)][int(8)][frac(8)], unity=256
 *              1 = s1.15: [sign(1)][int(1)][frac(15)], unity=32768
 * @param v     Coefficient in selected fixed-point format
 *              p=0: Range [-256.0, +255.996], 256 = 1.0
 *              p=1: Range [-2.0, +1.99997], 32768 = 1.0
 *
 * @note On FT81X and earlier the precision bit is not supported. p=1 values
 *       are converted to s8.8 by `v >>= 7` (lossy by 7 fractional bits).
 */
static inline void EVE_CoDl_bitmapTransformB_ex(EVE_HalContext *phost, bool p, int32_t v)
{
	{
		/* Compatibility for FT81X and earlier: no precision bit, only s8.8 */
		if (p)
			v >>= 7; /* s1.15 -> s8.8 (lossy) */
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_B((uint32_t)v));
	}
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the C coefficient of the bitmap transform matrix.
 *
 * C is the horizontal translation offset applied after A and B.
 * tex_x = A * local_x + B * local_y + C
 *
 * @param phost Pointer to HAL context
 * @param v     Offset in s15.8 fixed-point (256 = 1.0 pixel)
 *              24-bit signed value: 1 sign + 15 integer + 8 fraction
 *              Range: -32768.0 to +32767.996
 *
 * @note For identity transform, set v=0
 * @note For horizontal flip, set C = (texture_width - 1) * 256
 */
static inline void EVE_CoDl_bitmapTransformC(EVE_HalContext *phost, int32_t v)
{
	EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_C((uint32_t)v));
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the D coefficient of the bitmap transform matrix (s8.8 format).
 *
 * D controls vertical shearing/rotation based on local X coordinate.
 * tex_y += D * local_x
 *
 * @param phost Pointer to HAL context
 * @param v     Coefficient in s8.8 fixed-point (256 = 1.0)
 *              17-bit signed value: 1 sign + 8 integer + 8 fraction
 *              Range: -256.0 to +255.996
 *
 * @note For identity transform, set v=0
 * @note For 90° CW rotation, set D=-256, E=0
 */
static inline void EVE_CoDl_bitmapTransformD(EVE_HalContext *phost, int32_t v)
{
	EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_D((uint32_t)v));
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the D coefficient of the bitmap transform matrix with precision control.
 *
 * D controls vertical shearing/rotation based on local X coordinate.
 * tex_y += D * local_x
 *
 * @param phost Pointer to HAL context
 * @param p     Precision select for 17-bit signed field:
 *              0 = s8.8: [sign(1)][int(8)][frac(8)], unity=256
 *              1 = s1.15: [sign(1)][int(1)][frac(15)], unity=32768
 * @param v     Coefficient in selected fixed-point format
 *              p=0: Range [-256.0, +255.996], 256 = 1.0
 *              p=1: Range [-2.0, +1.99997], 32768 = 1.0
 *
 * @note On FT81X and earlier the precision bit is not supported. p=1 values
 *       are converted to s8.8 by `v >>= 7` (lossy by 7 fractional bits).
 */
static inline void EVE_CoDl_bitmapTransformD_ex(EVE_HalContext *phost, bool p, int32_t v)
{
	{
		/* Compatibility for FT81X and earlier: no precision bit, only s8.8 */
		if (p)
			v >>= 7; /* s1.15 -> s8.8 (lossy) */
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_D((uint32_t)v));
	}
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the E coefficient of the bitmap transform matrix (s8.8 format).
 *
 * E controls vertical scaling based on local Y coordinate.
 * tex_y += E * local_y
 *
 * @param phost Pointer to HAL context
 * @param v     Coefficient in s8.8 fixed-point (256 = 1.0)
 *              17-bit signed value: 1 sign + 8 integer + 8 fraction
 *              Range: -256.0 to +255.996
 *
 * @note For identity transform, set v=256
 * @note For 2x zoom (half-size texture mapping), set v=128
 * @note For vertical flip, set v=-256 and adjust F offset
 */
static inline void EVE_CoDl_bitmapTransformE(EVE_HalContext *phost, int32_t v)
{
	EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_E((uint32_t)v));
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the E coefficient of the bitmap transform matrix with precision control.
 *
 * E controls vertical scaling based on local Y coordinate.
 * tex_y += E * local_y
 *
 * @param phost Pointer to HAL context
 * @param p     Precision select for 17-bit signed field:
 *              0 = s8.8: [sign(1)][int(8)][frac(8)], unity=256
 *              1 = s1.15: [sign(1)][int(1)][frac(15)], unity=32768
 * @param v     Coefficient in selected fixed-point format
 *              p=0: Range [-256.0, +255.996], 256 = 1.0
 *              p=1: Range [-2.0, +1.99997], 32768 = 1.0
 *
 * @note On FT81X and earlier the precision bit is not supported. p=1 values
 *       are converted to s8.8 by `v >>= 7` (lossy by 7 fractional bits).
 */
static inline void EVE_CoDl_bitmapTransformE_ex(EVE_HalContext *phost, bool p, int32_t v)
{
	{
		/* Compatibility for FT81X and earlier: no precision bit, only s8.8 */
		if (p)
			v >>= 7; /* s1.15 -> s8.8 (lossy) */
		EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_E((uint32_t)v));
	}
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set the F coefficient of the bitmap transform matrix.
 *
 * F is the vertical translation offset applied after D and E.
 * tex_y = D * local_x + E * local_y + F
 *
 * @param phost Pointer to HAL context
 * @param v     Offset in s15.8 fixed-point (256 = 1.0 pixel)
 *              24-bit signed value: 1 sign + 15 integer + 8 fraction
 *              Range: -32768.0 to +32767.996
 *
 * @note For identity transform, set v=0
 * @note For vertical flip, set F = (texture_height - 1) * 256
 */
static inline void EVE_CoDl_bitmapTransformF(EVE_HalContext *phost, int32_t v)
{
	EVE_CoCmd_dl(phost, BITMAP_TRANSFORM_F((uint32_t)v));
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * Set all six coefficients of the bitmap transform matrix.
 *
 * Convenience function to set the complete 2x3 affine transform:
 *     tex_x = A * local_x + B * local_y + C
 *     tex_y = D * local_x + E * local_y + F
 *
 * @param phost Pointer to HAL context
 * @param p     Precision select for A/B/D/E (17-bit signed fields):
 *              0 = s8.8: [sign(1)][int(8)][frac(8)], unity=256
 *              1 = s1.15: [sign(1)][int(1)][frac(15)], unity=32768
 * @param a     A coefficient (X scale from local X)
 * @param b     B coefficient (X shear from local Y)
 * @param c     C coefficient (X offset, always s15.8, unity=256)
 * @param d     D coefficient (Y shear from local X)
 * @param e     E coefficient (Y scale from local Y)
 * @param f     F coefficient (Y offset, always s15.8, unity=256)
 *
 * Example - Identity transform (p=0):
 *     EVE_CoDl_bitmapTransform_ex(phost, 0, 256, 0, 0, 0, 256, 0);
 *
 * Example - Scale to 50% (p=0, scale factors = 2.0 = 512):
 *     EVE_CoDl_bitmapTransform_ex(phost, 0, 512, 0, 0, 0, 512, 0);
 *
 * Example - Flip horizontally with 64-pixel wide texture (p=0):
 *     EVE_CoDl_bitmapTransform_ex(phost, 0, -256, 0, 63*256, 0, 256, 0);
 */
static inline void EVE_CoDl_bitmapTransform_ex(EVE_HalContext *phost, bool p, int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f)
{
	EVE_CoDl_bitmapTransformA_ex(phost, p, a);
	EVE_CoDl_bitmapTransformB_ex(phost, p, b);
	EVE_CoDl_bitmapTransformC(phost, c);
	EVE_CoDl_bitmapTransformD_ex(phost, p, d);
	EVE_CoDl_bitmapTransformE_ex(phost, p, e);
	EVE_CoDl_bitmapTransformF(phost, f);
#if EVE_DL_OPTIMIZE
	EVE_DL_STATE.BitmapTransform = true;
#endif
}

/**
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoDl_bitmapTransform_identity(EVE_HalContext *phost)
{
#if EVE_DL_OPTIMIZE
	if (EVE_DL_STATE.BitmapTransform)
	{
		/* Setting matrix can be skipped if already identity, since it's a no-op */
#endif
		EVE_CoDl_bitmapTransformA_ex(phost, 0, 256);
		EVE_CoDl_bitmapTransformB_ex(phost, 0, 0);
		EVE_CoDl_bitmapTransformC(phost, 0);
		EVE_CoDl_bitmapTransformD_ex(phost, 0, 0);
		EVE_CoDl_bitmapTransformE_ex(phost, 0, 256);
		EVE_CoDl_bitmapTransformF(phost, 0);
#if EVE_DL_OPTIMIZE
		EVE_DL_STATE.BitmapTransform = false;
	}
#endif
}

/**
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 */
static inline void EVE_CoDl_scissorXY(EVE_HalContext *phost, uint16_t x, uint16_t y)
{
#if EVE_DL_OPTIMIZE && EVE_DL_CACHE_SCISSOR
	if (EVE_DL_STATE.ScissorX != x || EVE_DL_STATE.ScissorY != y)
#endif
	{
		EVE_CoCmd_dl(phost, SCISSOR_XY(x, y));
#if EVE_DL_CACHE_SCISSOR
		EVE_DL_STATE.ScissorX = x;
		EVE_DL_STATE.ScissorY = y;
#endif
	}
}

/**
 * @param phost Pointer to Hal context
 * @param width
 * @param height
 */
static inline void EVE_CoDl_scissorSize(EVE_HalContext *phost, uint16_t width, uint16_t height)
{
#if EVE_DL_OPTIMIZE && EVE_DL_CACHE_SCISSOR
	if (EVE_DL_STATE.ScissorWidth != width || EVE_DL_STATE.ScissorHeight != height)
#endif
	{
		EVE_CoCmd_dl(phost, SCISSOR_SIZE(width, height));
#if EVE_DL_CACHE_SCISSOR
		EVE_DL_STATE.ScissorWidth = width;
		EVE_DL_STATE.ScissorHeight = height;
#endif
	}
}

/**
 * @param phost Pointer to Hal context
 * @param dest
 */
static inline void EVE_CoDl_call(EVE_HalContext *phost, uint16_t dest)
{
	EVE_CoCmd_dl(phost, CALL(dest));
}

/**
 * @param phost Pointer to Hal context
 * @param dest
 */
static inline void EVE_CoDl_jump(EVE_HalContext *phost, uint16_t dest)
{
	EVE_CoCmd_dl(phost, JUMP(dest));
}

ESD_FUNCTION(EVE_CoDl_begin, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(prim, Type = uint8_t)
/**
 * @param phost Pointer to Hal context
 * @param prim
 */
static inline void EVE_CoDl_begin(EVE_HalContext *phost, uint8_t prim)
{
#if EVE_DL_OPTIMIZE
	/* For continuous primitives, reset the active primitive. */
	uint8_t oldPrim = phost->DlPrimitive;
	switch (oldPrim)
	{
	case LINE_STRIP:
	case EDGE_STRIP_R:
	case EDGE_STRIP_L:
	case EDGE_STRIP_A:
	case EDGE_STRIP_B:
		oldPrim = 0;
		break;
	default:
		break;
	}
	if (prim != oldPrim)
	{
#endif
		EVE_CoCmd_dl(phost, BEGIN(prim));
#if EVE_DL_OPTIMIZE
		phost->DlPrimitive = prim;
	}
#endif
}

/**
 * @param phost Pointer to Hal context
 * @param r
 * @param g
 * @param b
 * @param a
 */
static inline void EVE_CoDl_colorMask(EVE_HalContext *phost, bool r, bool g, bool b, bool a)
{
	EVE_CoCmd_dl(phost, COLOR_MASK(r, g, b, a));
}

ESD_FUNCTION(EVE_CoDl_end, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
/**
 * @param phost Pointer to Hal context
 */
inline static void EVE_CoDl_end(EVE_HalContext *phost)
{
#if EVE_DL_END_PRIMITIVE || !EVE_DL_OPTIMIZE
#if EVE_DL_OPTIMIZE
	if (phost->DlPrimitive != 0)
	{
#endif
		EVE_CoCmd_dl(phost, END());
#if EVE_DL_OPTIMIZE
		phost->DlPrimitive = 0;
	}
#endif
#endif
}

/* Save EVE context, see SAVE_CONTEXT */
ESD_FUNCTION(EVE_CoDl_saveContext, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
/**
 * @brief Save EVE context, see SAVE_CONTEXT
 *
 * @param phost Pointer to Hal context
 */
inline static void EVE_CoDl_saveContext(EVE_HalContext *phost)
{
	EVE_CoCmd_saveContext(phost);
}

/* Restore EVE context, see RESTORE_CONTEXT */
ESD_FUNCTION(EVE_CoDl_restoreContext, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
/**
 * @brief Restore EVE context, see RESTORE_CONTEXT
 *
 * @param phost Pointer to Hal context
 */
inline static void EVE_CoDl_restoreContext(EVE_HalContext *phost)
{
	EVE_CoCmd_restoreContext(phost);
}

/**
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoDl_return(EVE_HalContext *phost)
{
	EVE_CoCmd_dl(phost, RETURN());
}

/**
 * @param phost Pointer to Hal context
 * @param m
 */
static inline void EVE_CoDl_macro(EVE_HalContext *phost, uint16_t m)
{
	EVE_CoCmd_dl(phost, MACRO(m));
}

ESD_FUNCTION(EVE_CoDl_clear, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(c, Type = bool, DisplayName = "Clear Color")
ESD_PARAMETER(s, Type = bool, DisplayName = "Clear Stencil")
ESD_PARAMETER(t, Type = bool, DisplayName = "Clear Tag")
/**
 * @param phost Pointer to Hal context
 * @param c clear color
 * @param s clear stencil
 * @param t clear tag
 */
static inline void EVE_CoDl_clear(EVE_HalContext *phost, bool c, bool s, bool t)
{
	EVE_CoCmd_dl(phost, CLEAR(c, s, t));
}

/**
 * @param phost Pointer to Hal context
 * @param frac
 */
static inline void EVE_CoDl_vertexFormat(EVE_HalContext *phost, uint8_t frac)
{
	{
		/* Compatibility for FT80X series */
		EVE_DL_STATE.VertexFormat = (4 - frac);
	}
}

ESD_FUNCTION(EVE_CoDl_vertex2ii_ex, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t)
ESD_PARAMETER(y, Type = int16_t)
ESD_PARAMETER(handle, Type = uint8_t)
ESD_PARAMETER(cell, Type = uint8_t)
/**
 * Encoding-safe wrapper around VERTEX2II / VERTEX2F. The raw VERTEX2II opcode
 * carries 9-bit unsigned X/Y (0..511) and a 5-bit handle field (0..31). Two
 * cases silently miscompose if forwarded straight through:
 *
 *   - On any FT810+ chip, negative coordinates or coords >= 512 can't be
 *     encoded; the macro masks them, producing wrong-position draws.
 *   - On BT820 the bitmap-handle space is 6 bits (0..63), and handles 32..63
 *     wrap to handles 0..31 in the VERTEX2II encoding, drawing with whichever
 *     bitmap is configured at the wrapped-down slot.
 *
 * When either case applies (and we're not on FT80X where the encoding limits
 * are the only option) the wrapper routes through the equivalent BITMAP_HANDLE
 * + BITMAP_CELL + VERTEX2F sequence, which has full coordinate and handle
 * range. Otherwise it forwards to the cheaper packed VERTEX2II encoding.
 *
 * Does not touch BITMAP_SOURCE. Callers that page a bitmap across multiple
 * source addresses (cell >> 7 paging) must handle that themselves before
 * calling. See Esd_CoDl_Bitmap_Vertex for the paged variant in ESD Core.
 *
 * @param phost Pointer to Hal context
 * @param x signed X coordinate
 * @param y signed Y coordinate
 * @param handle bitmap handle (0..31 on pre-BT820, 0..63 on BT820)
 * @param cell bitmap cell
 */
inline static void EVE_CoDl_vertex2ii_ex(EVE_HalContext *phost, int16_t x, int16_t y, uint8_t handle, uint8_t cell)
{
	{
		EVE_CoDl_vertex2ii(phost, (uint16_t)x, (uint16_t)y, handle, cell);
	}
}

/* Set palette source, see PALETTE_SOURCE command */
ESD_FUNCTION(EVE_CoDl_paletteSource, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(addr, Type = uint32_t, Min = 0)
/**
 * @brief Set palette source, see PALETTE_SOURCE command
 *
 * @param phost Pointer to Hal context
 * @param addr
 */
inline static void EVE_CoDl_paletteSource(EVE_HalContext *phost, uint32_t addr)
{
}

/**
 * @param phost Pointer to Hal context
 * @param x
 */
static inline void EVE_CoDl_vertexTranslateX(EVE_HalContext *phost, int16_t x)
{
	{
		/* Compatibility for FT80X series */
		EVE_DL_STATE.VertexTranslateX = x;
	}
}

/**
 * @param phost Pointer to Hal context
 * @param y
 */
static inline void EVE_CoDl_vertexTranslateY(EVE_HalContext *phost, int16_t y)
{
	{
		/* Compatibility for FT80X series */
		EVE_DL_STATE.VertexTranslateY = y;
	}
}

/**
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoDl_nop(EVE_HalContext *phost)
{
}

/**
 * @param phost Pointer to Hal context
 * @param format
 */
static inline void EVE_CoDl_bitmapExtFormat(EVE_HalContext *phost, uint16_t format)
{
}

/**
 * @param phost Pointer to Hal context
 * @param r
 * @param g
 * @param b
 * @param a
 */
static inline void EVE_CoDl_bitmapSwizzle(EVE_HalContext *phost, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
}

/* Fixed point vertex using 4 bits subprecision */
ESD_FUNCTION(EVE_CoDl_vertex2f_4, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = esd_int16_f4_t)
ESD_PARAMETER(y, Type = esd_int16_f4_t)
/**
 * @brief Fixed point vertex using 4 bits subprecision
 *
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 */
inline static void EVE_CoDl_vertex2f_4(EVE_HalContext *phost, int16_t x, int16_t y)
{
	if (EVE_CHIPID >= EVE_FT810 && (x > EVE_VERTEX2F_MAX || y > EVE_VERTEX2F_MAX)) /* Support display up to 2048 px */
	{
		EVE_CoDl_vertexFormat(phost, 3);
		EVE_CoDl_vertex2f(phost, x >> 1, y >> 1);
	}
	else
	{
		EVE_CoDl_vertexFormat(phost, 4);
		EVE_CoDl_vertex2f(phost, x, y);
	}
}

/**
 * @brief Fixed point vertex using 2 bits subprecision
 *
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 */
inline static void EVE_CoDl_vertex2f_3(EVE_HalContext *phost, int16_t x, int16_t y)
{
	EVE_CoDl_vertexFormat(phost, 3);
	EVE_CoDl_vertex2f(phost, x, y);
}

/* Fixed point vertex using 2 bits subprecision */
ESD_FUNCTION(EVE_CoDl_vertex2f_2, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = esd_int16_f2_t)
ESD_PARAMETER(y, Type = esd_int16_f2_t)
/**
 * @brief Fixed point vertex using 2 bits subprecision
 *
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 */
inline static void EVE_CoDl_vertex2f_2(EVE_HalContext *phost, int16_t x, int16_t y)
{
	EVE_CoDl_vertexFormat(phost, 2);
	EVE_CoDl_vertex2f(phost, x, y);
}

/**
 * @brief Fixed point vertex using 2 bits subprecision
 *
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 */
inline static void EVE_CoDl_vertex2f_1(EVE_HalContext *phost, int16_t x, int16_t y)
{
	EVE_CoDl_vertexFormat(phost, 1);
	EVE_CoDl_vertex2f(phost, x, y);
}

/* Fixed point vertex using 0 bits subprecision, or integer point vertex */
ESD_FUNCTION(EVE_CoDl_vertex2f_0, Type = void, Category = EveRenderFunctions, Inline)
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t)
ESD_PARAMETER(y, Type = int16_t)
/**
 * @brief Fixed point vertex using 0 bits subprecision, or integer point vertex
 *
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 */
inline static void EVE_CoDl_vertex2f_0(EVE_HalContext *phost, int16_t x, int16_t y)
{
	EVE_CoDl_vertexFormat(phost, 0);
	EVE_CoDl_vertex2f(phost, x, y);
}

/**
 * @brief Branch if Y is outside region
 *
 * @param phost Pointer to Hal context
 * @param x
 * @param y
 */
inline static void EVE_CoDl_region(EVE_HalContext *phost, uint16_t y, uint16_t h, uint16_t dest)
{
}

/**
 * @brief Set bitmap z-order permutation for Morton ordering (BT820+)
 *
 * Morton ordering interleaves bits of x and y coordinates to improve
 * cache performance for rotated bitmaps. Each bit in zorder controls
 * whether that output bit comes from x (0) or y (1) coordinate.
 *
 * Common values:
 *   0x00 - no reordering (default linear)
 *   0x02 - 2x2 tiling
 *   0x0A - 2x2 + 4x4 tiling
 *   0x2A - 2x2 + 4x4 + 8x8 tiling
 *   0xAA - full Morton/Z-order for 256x256 blocks
 *
 * @param phost Pointer to Hal context
 * @param zorder Z-order permutation byte
 */
inline static void EVE_CoDl_zorder(EVE_HalContext *phost, uint8_t zorder)
{
}

#endif /* EVE_CO_DL__H */

/* end of file */
