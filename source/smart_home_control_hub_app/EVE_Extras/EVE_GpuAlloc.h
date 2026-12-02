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
 * @file EVE_GpuAlloc.h
 * @brief GPU memory allocator dispatch layer.
 *
 * Provides a unified API across allocator implementations:
 *   - EVE_GpuAlloc3: Linear allocator for EVE1-4 (up to 1MB RAM_G, 64 entries)
 *   - EVE_GpuAlloc5: Block-based binning allocator for EVE5 (up to 1GB, 4096 entries)
 *
 * In single-target mode, dispatch is compile-time only (zero overhead inline passthrough).
 * In multi-target mode, dispatch is runtime based on the UseGA5 flag set via
 * EVE_GpuAlloc_SetGen() before the first call to EVE_GpuAlloc_Reset().
 *
 * Defining EVE_GPUALLOC5_ENABLE=0 project-wide compiles GpuAlloc5 out entirely;
 * GpuAlloc3 is then used on EVE5 and multi-target builds as well, with
 * compile-time dispatch (the runtime dispatch layer is not built).
 */

#ifndef EVE_GPUALLOC_H
#define EVE_GPUALLOC_H

#include "EVE_Base.h"

/* GpuAlloc5 can be compiled out project-wide with EVE_GPUALLOC5_ENABLE=0;
 * see EVE_GpuAlloc5.h. GpuAlloc3 is then dispatched on EVE5 targets too. */
#ifndef EVE_GPUALLOC5_ENABLE
#define EVE_GPUALLOC5_ENABLE 1
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Include allocator implementations based on compile-time target */

#include "EVE_GpuAlloc3.h"

/*
 * ============================================================
 * Dispatch Struct
 * ============================================================
 */


/* Single-allocator (single-target, or GpuAlloc5 compiled out): direct
 * typedef, zero overhead */
typedef EVE_GpuAlloc3 EVE_GpuAlloc;

/* No-op in single-allocator mode */
#define EVE_GpuAlloc_SetGen(ga, gen) ((void)(ga), (void)(gen))


/*
 * ============================================================
 * Dispatch API
 * ============================================================
 */


/*
 * Single-allocator: inline passthrough to the selected allocator.
 */


static inline bool EVE_GpuAlloc_Reset(EVE_GpuAlloc *ga)
{
	EVE_GpuAlloc3_Reset(ga);
	return true;
}

static inline bool EVE_GpuAlloc_Update(EVE_GpuAlloc *ga)
{
	return EVE_GpuAlloc3_Update(ga);
}

static inline EVE_GpuHandle EVE_GpuAlloc_Alloc(EVE_GpuAlloc *ga, uint32_t size, uint32_t flags)
{
	return EVE_GpuAlloc3_Alloc(ga, size, flags);
}

static inline EVE_GpuHandle EVE_GpuAlloc_AlignedAlloc(EVE_GpuAlloc *ga, uint32_t size, uint32_t flags, uint32_t alignment)
{
	return EVE_GpuAlloc3_AlignedAlloc(ga, size, (uint16_t)(flags & 0xF), alignment);
}

static inline void EVE_GpuAlloc_Free(EVE_GpuAlloc *ga, EVE_GpuHandle handle)
{
	EVE_GpuAlloc3_Free(ga, handle);
}

static inline uint32_t EVE_GpuAlloc_Get(EVE_GpuAlloc *ga, EVE_GpuHandle handle)
{
	return EVE_GpuAlloc3_Get(ga, handle);
}

static inline bool EVE_GpuAlloc_Truncate(EVE_GpuAlloc *ga, EVE_GpuHandle handle, uint32_t newSize)
{
	return EVE_GpuAlloc3_Truncate(ga, handle, newSize);
}

/** Mutate user-settable eviction-tier flags; see multi-target declaration for full doc. */
static inline bool EVE_GpuAlloc_UpdateFlags(EVE_GpuAlloc *ga, EVE_GpuHandle handle, uint32_t mask, uint32_t flags)
{
	return EVE_GpuAlloc3_UpdateFlags(ga, handle, mask, flags);
}

static inline uint32_t EVE_GpuAlloc_GetTotalUsed(EVE_GpuAlloc *ga)
{
	return EVE_GpuAlloc3_GetTotalUsed(ga);
}

static inline uint32_t EVE_GpuAlloc_GetTotal(EVE_GpuAlloc *ga)
{
	return EVE_GpuAlloc3_GetTotal(ga);
}

/** No-op on EVE1-4; scoped frees are handled by EVE_GpuAlloc_Update(). */
static inline void EVE_GpuAlloc_UpdateFree(EVE_GpuAlloc *ga, uint32_t currentSync)
{
	(void)ga;
	(void)currentSync;
}

/** On EVE1-4: sets the GC flag; the Update sweep's two-cycle rule provides
 *  the equivalent release guarantee. */
static inline bool EVE_GpuAlloc_ScopedFree(EVE_GpuAlloc *ga, EVE_GpuHandle handle)
{
	return EVE_GpuAlloc3_ScopedFree(ga, handle);
}

/** No-op on EVE1-4; usage tracking runs on the Update sweep cycle. */
static inline void EVE_GpuAlloc_OpenScope(EVE_GpuAlloc *ga)
{
	(void)ga;
}

/** No-op on EVE1-4; usage tracking runs on the Update sweep cycle. */
static inline void EVE_GpuAlloc_CloseScope(EVE_GpuAlloc *ga, uint32_t syncValue)
{
	(void)ga;
	(void)syncValue;
}

/** No-op on EVE1-4; there is no sync pipeline to drain. */
static inline void EVE_GpuAlloc_SyncBarrier(EVE_GpuAlloc *ga)
{
	(void)ga;
}

static inline void EVE_GpuAlloc_Print(EVE_GpuAlloc *ga)
{
	EVE_GpuAlloc3_Print(ga);
}

static inline uint32_t EVE_GpuAlloc_GetAllocFailedCount(EVE_GpuAlloc *ga)
{
	return EVE_GpuAlloc3_GetAllocFailedCount(ga);
}

static inline void EVE_GpuAlloc_ClearAllocFailedCount(EVE_GpuAlloc *ga)
{
	EVE_GpuAlloc3_ClearAllocFailedCount(ga);
}



#ifdef __cplusplus
}
#endif

#endif /* EVE_GPUALLOC_H */

/* end of file */
