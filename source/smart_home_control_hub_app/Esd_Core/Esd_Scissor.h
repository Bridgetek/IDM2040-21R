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


#ifndef ESD_SCISSOR__H
#define ESD_SCISSOR__H

#include "Esd_Base.h"
#include "Esd_Math.h"

#ifdef __cplusplus
extern "C" {
#endif

// Returns the current scissor area
ESD_FUNCTION(Esd_Scissor_Get, Type = Esd_Rect16, Attributes = ESD_CORE_EXPORT, Category = EveRenderFunctions, Include = "Esd_Core.h")
ESD_CORE_EXPORT Esd_Rect16 Esd_Scissor_Get();

// Set scissor area. Cropped to the previous scissor area. Returns previous scissor area
ESD_FUNCTION(Esd_Scissor_Set, Type = Esd_Rect16, Attributes = ESD_CORE_EXPORT, Category = EveRenderFunctions, Buffered, Include = "Esd_Core.h")
ESD_PARAMETER(rect, Type = Esd_Rect16)
ESD_CORE_EXPORT Esd_Rect16 Esd_Scissor_Set(Esd_Rect16 rect);

// Set scissor area. Cropped to the previous scissor area which must be passed as an argument
ESD_FUNCTION(Esd_Scissor_Adjust, Attributes = ESD_CORE_EXPORT, Category = EveRenderFunctions, Include = "Esd_Core.h")
ESD_PARAMETER(rect, Type = Esd_Rect16)
ESD_PARAMETER(state, Type = Esd_Rect16)
ESD_CORE_EXPORT void Esd_Scissor_Adjust(Esd_Rect16 rect, Esd_Rect16 state);

// Reset scossor area to the previous state which must be passed as an argument
ESD_FUNCTION(Esd_Scissor_Reset, Attributes = ESD_CORE_EXPORT, Category = EveRenderFunctions, Include = "Esd_Core.h")
ESD_PARAMETER(state, Type = Esd_Rect16)
ESD_CORE_EXPORT void Esd_Scissor_Reset(Esd_Rect16 state);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ESD_SCISSOR__H */

/* end of file */
