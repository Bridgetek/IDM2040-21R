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

#ifndef EVE_GPUALLOC3_H
#define EVE_GPUALLOC3_H

#include "EVE_Base.h"

/**
 * @file EVE_GpuAlloc3.h
 * @brief GPU memory allocator for EVE1-4 (up to 1MB RAM_G).
 *
 * Simple linear allocation with first-fit search and basic defragmentation.
 * Supports up to EVE_GA3_ENTRIES_MAX (64) simultaneous allocations.
 *
 * The regular use pattern is to call EVE_GpuAlloc3_Get using a stored handle
 * during the render stage whenever an image is required. This function may be
 * called with an invalid handle. Valid handles may become invalid between render
 * stages when not in use. Addresses may become invalid between frames, and must
 * not be stored. When the handle is invalid the returned address will be GA_INVALID.
 *
 * EVE_GpuAlloc3_Alloc is then to be used with GA_GC_FLAG to allocate or
 * re-allocate memory space. The new handle must be stored for later use,
 * and EVE_GpuAlloc3_Get must be called again with the new handle to get
 * the new address in graphics memory.
 *
 * When not using the GA_GC_FLAG, you must call EVE_GpuAlloc3_Free manually
 * when the memory is no longer in use. Either allocation option does not
 * guarantee that memory will remain persistently allocated. Graphics memory
 * can be reset whenever necessary.
 *
 * GA_LOW_FLAG marks an allocation as keep-until-pressure: it survives the
 * regular GC sweep even when unused (avoiding reload churn for assets that
 * are expensive to re-upload), but may be discarded when an allocation
 * would otherwise fail. Only entries that went unused across a full Update
 * sweep are taken, so anything referenced by the currently displayed list
 * is never evicted. As with GA_GC_FLAG, the owner must handle
 * EVE_GpuAlloc3_Get returning GA_INVALID by reloading on demand.
 */

#ifdef __cplusplus
extern "C" {
#endif

#define EVE_GA3_ENTRIES_MAX 64

/* Shared definitions, guarded to coexist with EVE_GpuAlloc5.h */

#ifndef GA_INVALID
#define GA_INVALID UINT32_MAX
#endif

#ifndef GA_NO_FLAGS
#define GA_NO_FLAGS (0)
#endif

#ifndef GA_GC_FLAG
#define GA_GC_FLAG (1 << 0)
#endif
#ifndef GA_USED_FLAG
#define GA_USED_FLAG (1 << 1)
#endif
#ifndef GA_LOW_FLAG
#define GA_LOW_FLAG (1 << 2)
#endif
#ifndef GA_FIXED_FLAG
#define GA_FIXED_FLAG (1 << 3)
#endif

/* Alignment encoded in the flag word, mirrored from EVE_GpuAlloc5.h so the
 * unified API has the same flag layout on every chip. The dispatch layer
 * decodes these via GA_ALIGNMENT_FROM_FLAGS and passes the result as the
 * alignment parameter to EVE_GpuAlloc3_AlignedAlloc. */
#ifndef GA_ALIGN_FLAG_OFFSET
#define GA_ALIGN_FLAG_OFFSET (4)
#endif
#ifndef GA_ALIGN_FLAG_MASK
#define GA_ALIGN_FLAG_MASK (0xF)
#endif
#ifndef GA_ALIGN_4
#define GA_ALIGN_4 (0 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_8 (1 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_16 (2 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_32 (3 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_64 (4 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_128 (5 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_256 (6 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_512 (7 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_1024 (8 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_2048 (9 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_4096 (10 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_8192 (11 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_16384 (12 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_32768 (13 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_65536 (14 << GA_ALIGN_FLAG_OFFSET)
#define GA_ALIGN_131072 (15 << GA_ALIGN_FLAG_OFFSET)
#endif
#ifndef GA_ALIGNMENT_FROM_FLAGS
#define GA_ALIGNMENT_FROM_FLAGS(flags) (4 << (((flags) >> GA_ALIGN_FLAG_OFFSET) & GA_ALIGN_FLAG_MASK))
#endif

/* Shared GPU handle type */
#ifndef EVE_GPUHANDLE_DEFINED
#define EVE_GPUHANDLE_DEFINED

typedef struct
{
	uint16_t Id; // Entry in the handle array (0xFFFF = invalid)
	uint16_t Seq; // Should match the actual handle (0 = never valid)
} EVE_GpuHandle;

#define GA_HANDLE_INIT \
	{ 0xFFFF, 0 }
#define GA_HANDLE_INVALID (EVE_GpuHandle) GA_HANDLE_INIT

static inline void *EVE_GpuHandle_ToPtrType(EVE_GpuHandle h)
{
	union
	{
		EVE_GpuHandle parts;
		uint32_t value;
	} u = { .parts = { h.Id, h.Seq } };
	return (void *)(uintptr_t)u.value;
}

static inline EVE_GpuHandle EVE_GpuHandle_FromPtrType(void *ptr)
{
	union
	{
		EVE_GpuHandle parts;
		uint32_t value;
	} u = { .value = (uint32_t)((uintptr_t)ptr & 0xFFFFFFFF) };
	return u.parts;
}

#endif /* EVE_GPUHANDLE_DEFINED */

/* Internal handle reference: maps handle Id to allocation entry index */
typedef struct
{
	uint16_t Idx; /* Index into AllocEntries, or EVE_GA3_ENTRIES_MAX if unused */
	uint16_t Seq; /* Sequence number for validation */
} EVE_GpuAllocRef3;

/* Internal allocation entry */
typedef struct
{
	uint32_t Address;
	uint32_t Length;
	uint16_t Id; /* Handle Id owning this entry, or >= EVE_GA3_ENTRIES_MAX if free */
	uint16_t Flags;
} EVE_GpuAllocEntry3;

typedef struct
{
	/* Reference to an allocation entry, by allocation Id */
	EVE_GpuAllocRef3 AllocRefs[EVE_GA3_ENTRIES_MAX];
	/* Allocation map */
	EVE_GpuAllocEntry3 AllocEntries[EVE_GA3_ENTRIES_MAX];
	/* Number of valid alloc entries (used + free) */
	uint32_t NbAllocEntries;

	uint32_t TotalMemorySize; /* Total memory size */
	uint32_t TotalReserved; /* Total space in the back that's reserved */

	/* Failure counter: incremented on every failed Alloc. Reset by
	 * EVE_GpuAlloc3_Reset; clear explicitly to scope to a frame/scene. */
	uint32_t AllocFailedCount;
} EVE_GpuAlloc3;

/* Initialize or reset the GPU RAM allocation mechanism */
EVE_EXTRAS_EXPORT void EVE_GpuAlloc3_Reset(EVE_GpuAlloc3 *ga);

/* Reclaim allocations absent from the display list after its swap completes.
 * Do not sweep on idle updates: the active list still uses its RAM_G assets.
 * Returns true if any handle was freed by the sweep (signals retry is worth it). */
EVE_EXTRAS_EXPORT bool EVE_GpuAlloc3_Update(EVE_GpuAlloc3 *ga);

/* Allocate a GPU RAM block with a specified alignment requirement (must be a power of two) */
EVE_EXTRAS_EXPORT EVE_GpuHandle EVE_GpuAlloc3_AlignedAlloc(EVE_GpuAlloc3 *ga, uint32_t size, uint16_t flags, uint32_t alignment);

/* Allocate a GPU RAM block. Alignment is encoded in `flags` via the
 * GA_ALIGN_* constants, matching the EVE_GpuAlloc5_Alloc API. The low
 * 4 bits hold the GA3 entry flags (GC/USED/LOW/FIXED). */
static inline EVE_GpuHandle EVE_GpuAlloc3_Alloc(EVE_GpuAlloc3 *ga, uint32_t size, uint32_t flags)
{
	return EVE_GpuAlloc3_AlignedAlloc(ga, size, (uint16_t)(flags & 0xF), GA_ALIGNMENT_FROM_FLAGS(flags));
}

/* Reduce the size of an allocated block */
EVE_EXTRAS_EXPORT bool EVE_GpuAlloc3_Truncate(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle, uint32_t size);

/* Free a GPU RAM block */
EVE_EXTRAS_EXPORT void EVE_GpuAlloc3_Free(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle);

/* Scope-aware free: flags the block for release once nothing displays it
 * anymore (GC flag; freed by the Update sweep's two-cycle rule) */
EVE_EXTRAS_EXPORT bool EVE_GpuAlloc3_ScopedFree(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle);

/* Update flags on a live allocation:
 *   final = (entry->Flags & ~mask) | (flags & mask)
 * Mutable flags: GA_GC_FLAG, GA_LOW_FLAG, GA_FIXED_FLAG.
 * Any other bits in @p mask are ignored.
 * Returns true on success, false if the handle does not validate. */
EVE_EXTRAS_EXPORT bool EVE_GpuAlloc3_UpdateFlags(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle, uint32_t mask, uint32_t flags);

/* Get RAM address from handle. Returns GA_INVALID (~0) when invalid. */
EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc3_Get(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle);

/* Get total used GPU RAM */
EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc3_GetTotalUsed(EVE_GpuAlloc3 *ga);

/* Get total GPU RAM */
EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc3_GetTotal(EVE_GpuAlloc3 *ga);

/* Diagnostics: number of failed Alloc/AlignedAlloc calls since last clear/reset. */
static inline uint32_t EVE_GpuAlloc3_GetAllocFailedCount(EVE_GpuAlloc3 *ga)
{
	return ga->AllocFailedCount;
}

/* Diagnostics: clear the failure counter (e.g. at the start of a frame). */
static inline void EVE_GpuAlloc3_ClearAllocFailedCount(EVE_GpuAlloc3 *ga)
{
	ga->AllocFailedCount = 0;
}

#ifndef NDEBUG
EVE_EXTRAS_EXPORT void EVE_GpuAlloc3_Print(EVE_GpuAlloc3 *ga);
#else
#define EVE_GpuAlloc3_Print(ga) \
	do                          \
	{                           \
	} while (0)
#endif

#ifdef __cplusplus
}
#endif

#endif /* EVE_GPUALLOC3_H */

/* end of file */
