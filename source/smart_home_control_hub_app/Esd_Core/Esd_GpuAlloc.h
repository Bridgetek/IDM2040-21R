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

/**
 * @file Esd_GpuAlloc.h
 * @brief Shim mapping legacy Esd_GpuAlloc onto eve_extras' EVE_GpuAlloc.
 */

#ifndef ESD_GPUALLOC_H
#define ESD_GPUALLOC_H

#include "EVE_GpuAlloc.h"
#include "Esd_GpuAlloc3.h"
#include "Esd_GpuAlloc5.h"

/* Shared unified dispatch type */
typedef EVE_GpuAlloc Esd_GpuAlloc;

/* Function names */
#define Esd_GpuAlloc_SetGen                  EVE_GpuAlloc_SetGen
#define Esd_GpuAlloc_Reset                   EVE_GpuAlloc_Reset
#define Esd_GpuAlloc_Update                  EVE_GpuAlloc_Update
#define Esd_GpuAlloc_Alloc                   EVE_GpuAlloc_Alloc
#define Esd_GpuAlloc_AlignedAlloc            EVE_GpuAlloc_AlignedAlloc
#define Esd_GpuAlloc_Free                    EVE_GpuAlloc_Free
#define Esd_GpuAlloc_Get                     EVE_GpuAlloc_Get
#define Esd_GpuAlloc_Truncate                EVE_GpuAlloc_Truncate
#define Esd_GpuAlloc_GetTotalUsed            EVE_GpuAlloc_GetTotalUsed
#define Esd_GpuAlloc_GetTotal                EVE_GpuAlloc_GetTotal
#define Esd_GpuAlloc_UpdateFree              EVE_GpuAlloc_UpdateFree
#define Esd_GpuAlloc_ScopedFree              EVE_GpuAlloc_ScopedFree
#define Esd_GpuAlloc_OpenScope               EVE_GpuAlloc_OpenScope
#define Esd_GpuAlloc_CloseScope              EVE_GpuAlloc_CloseScope
#define Esd_GpuAlloc_SyncBarrier             EVE_GpuAlloc_SyncBarrier
#define Esd_GpuAlloc_Print                   EVE_GpuAlloc_Print
#define Esd_GpuAlloc_GetAllocFailedCount     EVE_GpuAlloc_GetAllocFailedCount
#define Esd_GpuAlloc_ClearAllocFailedCount   EVE_GpuAlloc_ClearAllocFailedCount

#endif /* ESD_GPUALLOC_H */
