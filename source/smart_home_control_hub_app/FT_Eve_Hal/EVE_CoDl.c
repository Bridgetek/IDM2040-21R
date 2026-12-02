/**
 * @file EVE_CoDl.c
 * @brief EVE's co-processor command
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

#include "EVE_CoDl.h"

#if defined(_MSC_VER) && (_MSC_VER < 1800)
#include <stdio.h> /* memset */
#endif

#define EVE_DL_STATE_BASE 0

EVE_HAL_EXPORT void EVE_CoDlImpl_resetDlState(EVE_HalContext *phost)
{
	phost->DlStateIndex = EVE_DL_STATE_BASE;
#if defined(_MSC_VER) && (_MSC_VER < 1800)
	/* Designated initializers not supported in older Visual Studio versions */
	memset(&phost->DlState[EVE_DL_STATE_BASE], 0, sizeof(EVE_HalDlState));
#if (EVE_DL_OPTIMIZE)
	phost->DlState[EVE_DL_STATE_BASE].LineWidth = 16;
	phost->DlState[EVE_DL_STATE_BASE].PointSize = 16;
	phost->DlState[EVE_DL_STATE_BASE].ColorRGB = 0xFFFFFF;
	phost->DlState[EVE_DL_STATE_BASE].ColorA = 0xFF;
	phost->DlState[EVE_DL_STATE_BASE].Handle = 0xFF; /* Invalid value */
#endif
#if (EVE_DL_CACHE_SCISSOR)
	phost->DlState[EVE_DL_STATE_BASE].ScissorWidth = (uint16_t)phost->Width;
	phost->DlState[EVE_DL_STATE_BASE].ScissorHeight = (uint16_t)phost->Height;
#endif
	phost->DlState[EVE_DL_STATE_BASE].VertexFormat = 4;
#else
	phost->DlState[EVE_DL_STATE_BASE] = (EVE_HalDlState)
	{
#if (EVE_DL_OPTIMIZE)
		.LineWidth = 16,
		.PointSize = 16,
		.ColorRGB = 0xFFFFFF,
#endif
#if (EVE_DL_CACHE_SCISSOR)
		.ScissorWidth = (uint16_t)phost->Width,
		.ScissorHeight = (uint16_t)phost->Height,
#endif
#if (EVE_DL_OPTIMIZE)
		.ColorA = 0xFF,
		.Handle = 0xFF, /* Invalid value */
#endif
		    .VertexFormat = 4,
	};
#endif

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

EVE_HAL_EXPORT void EVE_CoDlImpl_resetCoState(EVE_HalContext *phost)
{
#if (EVE_DL_OPTIMIZE)
	phost->CoFgColor = 0x003870;
	phost->CoBgColor = 0x002040;
	phost->CoBitmapTransform = false;
#endif

}


EVE_HAL_EXPORT void EVE_CoDlImpl_vertex2ii_translate(EVE_HalContext *phost, uint16_t x, uint16_t y, uint8_t handle, uint8_t cell)
{
	int16_t xf = (x << 4) + EVE_DL_STATE.VertexTranslateX;
	int16_t yf = (y << 4) + EVE_DL_STATE.VertexTranslateY;
	if (xf < 0 || yf < 0 || xf & 0xF || yf & 0xF)
	{
#if (EVE_DL_OPTIMIZE) || (!EVE_DL_END_PRIMITIVE)
		if (phost->DlPrimitive == BITMAPS
#if (EVE_DL_OPTIMIZE)
		    && (EVE_DL_STATE.Handle != handle || EVE_DL_STATE.Cell != cell)
#endif
		)
#endif
		{
			EVE_CoCmd_dl(phost, SAVE_CONTEXT());
			EVE_CoCmd_dl(phost, BITMAP_HANDLE(handle));
			EVE_CoCmd_dl(phost, CELL(cell));
			EVE_CoCmd_dl(phost, VERTEX2F(xf, yf));
			EVE_CoCmd_dl(phost, RESTORE_CONTEXT());
		}
#if (EVE_DL_OPTIMIZE) || (!EVE_DL_END_PRIMITIVE)
		else
		{
			EVE_CoCmd_dl(phost, VERTEX2F(xf, yf));
		}
#endif
	}
	else
	{
		EVE_CoCmd_dl(phost, VERTEX2II(xf >> 4, yf >> 4, handle, cell));
	}
}


/* Nothing beyond this */
