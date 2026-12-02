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


#include "Esd_RenderTargetState.h"

#include "Esd_Context.h"

// Persistent state in RAM_G, stored after bitmap buffer
// - Backup of the previous display list (plus CMD_NEWLIST and CMD_ENDLIST)
// - Backup of REG_RE_ROTATE
// - Readout of REG_TOUCH_TAG after render engine completes this render target
#define ESD_RT_STATE_SIZE (EVE_DL_SIZE + 16)
#define ESD_RT_STATE_OFFSET_DL (0)
#define ESD_RT_STATE_OFFSET_ROTATE (EVE_DL_SIZE + 8)
#define ESD_RT_STATE_OFFSET_TAG (EVE_DL_SIZE + 12)

#define ENABLE_TOUCH_TAG_OFFSET 1

/* TODO: If drawing a render target outside of RENDER ESD state, then we can bypass the state backup mechanisms */
/* Then set a special flag or set to RENDER state temporarily */

/* TODO: Add a separate render pass for processing render targets separately without requiring context backups */

ESD_CORE_EXPORT uint32_t Esd_RenderTarget_DlStart(Esd_BitmapInfo *info, Esd_RenderTargetState *state, int16_t offsetX, int16_t offsetY)
{
	return GA_INVALID;
}

ESD_CORE_EXPORT void Esd_RenderTarget_DisplaySwap(Esd_BitmapInfo *info, Esd_RenderTargetState *state)
{
}

ESD_CORE_EXPORT eve_tag_t Esd_RenderTarget_TouchTag(Esd_BitmapInfo *info)
{
	return EVE_TAG_NONE;
}

/* end of file */
