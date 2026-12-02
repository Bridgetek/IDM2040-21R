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
 * @file Esd_GpuAlloc3.h
 * @brief Shim mapping legacy Esd_GpuAlloc3 onto eve_extras' EVE_GpuAlloc3.
 */

#ifndef ESD_GPUALLOC3_H
#define ESD_GPUALLOC3_H

#include "EVE_GpuAlloc3.h"

/* Shared types */
typedef EVE_GpuHandle Esd_GpuHandle;
typedef EVE_GpuAlloc3 Esd_GpuAlloc3;
typedef EVE_GpuAllocRef3 Esd_GpuAllocRef3;
typedef EVE_GpuAllocEntry3 Esd_GpuAllocEntry3;

/* Size constant */
#ifndef ESD_GA3_ENTRIES_MAX
#define ESD_GA3_ENTRIES_MAX EVE_GA3_ENTRIES_MAX
#endif

/* Function names */
#define Esd_GpuAlloc3_Reset                  EVE_GpuAlloc3_Reset
#define Esd_GpuAlloc3_Update                 EVE_GpuAlloc3_Update
#define Esd_GpuAlloc3_Alloc                  EVE_GpuAlloc3_Alloc
#define Esd_GpuAlloc3_AlignedAlloc           EVE_GpuAlloc3_AlignedAlloc
#define Esd_GpuAlloc3_Truncate               EVE_GpuAlloc3_Truncate
#define Esd_GpuAlloc3_Free                   EVE_GpuAlloc3_Free
#define Esd_GpuAlloc3_ScopedFree             EVE_GpuAlloc3_ScopedFree
#define Esd_GpuAlloc3_Get                    EVE_GpuAlloc3_Get
#define Esd_GpuAlloc3_GetTotalUsed           EVE_GpuAlloc3_GetTotalUsed
#define Esd_GpuAlloc3_GetTotal               EVE_GpuAlloc3_GetTotal
#define Esd_GpuAlloc3_GetAllocFailedCount    EVE_GpuAlloc3_GetAllocFailedCount
#define Esd_GpuAlloc3_ClearAllocFailedCount  EVE_GpuAlloc3_ClearAllocFailedCount
#define Esd_GpuAlloc3_Print                  EVE_GpuAlloc3_Print

#endif /* ESD_GPUALLOC3_H */
