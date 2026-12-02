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

#ifndef ESD_UTILITY__H
#define ESD_UTILITY__H

#include "Esd_Base.h"

#ifdef __cplusplus
extern "C" {
#endif

ESD_CORE_EXPORT void Esd_AttachFlashFast();

ESD_CORE_EXPORT void Esd_ShowLogo();
ESD_CORE_EXPORT void Esd_BeginLogo();
ESD_CORE_EXPORT void Esd_EndLogo();

ESD_CORE_EXPORT bool Esd_Calibrate();

ESD_CORE_EXPORT void Esd_DeferredFree(void *ptr);
ESD_CORE_EXPORT void Esd_ProcessFree();

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ESD_UTILITY__H */

/* end of file */
