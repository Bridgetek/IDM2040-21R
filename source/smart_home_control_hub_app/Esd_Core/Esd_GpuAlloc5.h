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
 * @file Esd_GpuAlloc5.h
 * @brief Shim mapping legacy Esd_GpuAlloc5 onto eve_extras' EVE_GpuAlloc5.
 */

#ifndef ESD_GPUALLOC5_H
#define ESD_GPUALLOC5_H

#include "EVE_GpuAlloc5.h"

/* Shared types */
typedef EVE_GpuHandle Esd_GpuHandle;
typedef EVE_GpuAlloc5 Esd_GpuAlloc5;
typedef EVE_GA5HeapEntry Esd_GA5HeapEntry;
typedef EVE_GA5HandleEntry Esd_GA5HandleEntry;
typedef EVE_GA5TrackingEntry Esd_GA5TrackingEntry;
typedef EVE_GA5BlockState Esd_GA5BlockState;

/* Size constants */
#ifndef ESD_GA5_ENTRIES_MAX
#define ESD_GA5_ENTRIES_MAX EVE_GA5_ENTRIES_MAX
#endif
#ifndef ESD_GA5_HANDLES_MAX
#define ESD_GA5_HANDLES_MAX EVE_GA5_HANDLES_MAX
#endif
#ifndef ESD_GA5_TRACKING_MAX
#define ESD_GA5_TRACKING_MAX EVE_GA5_TRACKING_MAX
#endif

/* Function names */
#define Esd_GpuAlloc5_Initialize             EVE_GpuAlloc5_Initialize
#define Esd_GpuAlloc5_Alloc                  EVE_GpuAlloc5_Alloc
#define Esd_GpuAlloc5_AlignedAlloc           EVE_GpuAlloc5_AlignedAlloc
#define Esd_GpuAlloc5_Free                   EVE_GpuAlloc5_Free
#define Esd_GpuAlloc5_Get                    EVE_GpuAlloc5_Get
#define Esd_GpuAlloc5_GetTotalUsed           EVE_GpuAlloc5_GetTotalUsed
#define Esd_GpuAlloc5_GetTotal               EVE_GpuAlloc5_GetTotal
#define Esd_GpuAlloc5_Truncate               EVE_GpuAlloc5_Truncate
#define Esd_GpuAlloc5_Print                  EVE_GpuAlloc5_Print
#define Esd_GpuAlloc5_UpdateFree             EVE_GpuAlloc5_UpdateFree
#define Esd_GpuAlloc5_ScopedFree             EVE_GpuAlloc5_ScopedFree
#define Esd_GpuAlloc5_GetAllocFailedCount    EVE_GpuAlloc5_GetAllocFailedCount
#define Esd_GpuAlloc5_ClearAllocFailedCount  EVE_GpuAlloc5_ClearAllocFailedCount

#endif /* ESD_GPUALLOC5_H */
