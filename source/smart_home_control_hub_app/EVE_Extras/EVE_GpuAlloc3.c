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
 * @file EVE_GpuAlloc3.c
 * @brief GPU memory allocator implementation for EVE1-4.
 *
 * Simple linear first-fit allocator with basic defragmentation.
 * Originally the EVE GPU memory allocator for chips with up to 1MB RAM_G.
 */

#include "EVE_GpuAlloc3.h"


#ifndef GA3_ENABLE_DEFRAG_SAFE
#define GA3_ENABLE_DEFRAG_SAFE 0 /* FIXME: Use memory copy callbacks instead of EVE_GetHost */
#endif

#if GA3_ENABLE_DEFRAG_SAFE
#include "EVE_Context.h"
#endif

/* Allocator-internal entry flag (caller flags occupy the low nibble; the
 * alignment bits of the unified flag word never reach entry Flags): set on
 * LOW-flagged entries that survive a full Update sweep without being used.
 * Pressure eviction only takes LOW+stale+unused entries, which gives the
 * same two-cycle guarantee as the GC sweep: an entry referenced by the
 * currently displayed list had its USED flag set during the sweep after
 * that list's swap, so it cannot be stale yet. */
#define GA3_STALE_FLAG (1 << 8)

/** Insert a free entry at the given index, shifting subsequent entries forward. */
static void insertFree(EVE_GpuAlloc3 *ga, uint32_t atidx, uint32_t size)
{
	uint32_t idx;

	eve_assert(ga->NbAllocEntries >= 1);
	eve_assert(atidx < EVE_GA3_ENTRIES_MAX);

	/* Shift entries forward by one */
	for (idx = (ga->NbAllocEntries - 1); idx >= atidx; --idx)
	{
		int id = ga->AllocEntries[idx].Id;
		if (id < EVE_GA3_ENTRIES_MAX)
		{
			/* Update reference index */
			++ga->AllocRefs[id].Idx;
		}
		ga->AllocEntries[idx + 1] = ga->AllocEntries[idx];
	}

	/* Set the free space entry */
	ga->AllocEntries[atidx].Address = ga->AllocEntries[atidx - 1].Address + ga->AllocEntries[atidx - 1].Length;
	ga->AllocEntries[atidx].Length = size;
	ga->AllocEntries[atidx].Id = EVE_GA3_ENTRIES_MAX;
	ga->AllocEntries[atidx].Flags = 0;
	++ga->NbAllocEntries;
}

/** Collapse adjacent free entries around the given index. */
static void collapseFree(EVE_GpuAlloc3 *ga, uint32_t idxat)
{
	int shift = 0;
	if (idxat + 1 < ga->NbAllocEntries && ga->AllocEntries[idxat + 1].Id == EVE_GA3_ENTRIES_MAX)
	{
		/* Next entry is free, collapse */
		++shift;
		ga->AllocEntries[idxat].Length += ga->AllocEntries[idxat + 1].Length;
	}
	if (idxat > 0 && ga->AllocEntries[idxat - 1].Id == EVE_GA3_ENTRIES_MAX)
	{
		/* Previous entry is free, collapse */
		--idxat;
		++shift;
		ga->AllocEntries[idxat].Length += ga->AllocEntries[idxat + 1].Length;
	}
	if (shift)
	{
		uint32_t idx;
		ga->NbAllocEntries -= shift;
		for (idx = idxat + 1; idx < ga->NbAllocEntries; ++idx)
		{
			int id;
			ga->AllocEntries[idx] = ga->AllocEntries[idx + shift];
			id = ga->AllocEntries[idx].Id;
			if (id < EVE_GA3_ENTRIES_MAX)
			{
				ga->AllocRefs[id].Idx = idx;
			}
		}
	}
}

/** Free allocation by internal Id. */
static void freeId(EVE_GpuAlloc3 *ga, int id)
{

	int idx = ga->AllocRefs[id].Idx;

	/* Invalidate handle reference */
	ga->AllocRefs[id].Idx = EVE_GA3_ENTRIES_MAX;
	++ga->AllocRefs[id].Seq;

	/* Skip seq 0 to simplify invalid values */
	if (ga->AllocRefs[id].Seq == 0)
		ga->AllocRefs[id].Seq = 1;

	/* Mark entry as free */
	ga->AllocEntries[idx].Id = EVE_GA3_ENTRIES_MAX;
	ga->AllocEntries[idx].Flags = 0;

	/* Collapse neighbouring free entries */
	collapseFree(ga, idx);
}

EVE_EXTRAS_EXPORT void EVE_GpuAlloc3_Reset(EVE_GpuAlloc3 *ga)
{
	int id, idx;
	uint32_t availableSize = ga->TotalMemorySize - ga->TotalReserved;


	for (id = 0; id < EVE_GA3_ENTRIES_MAX; ++id)
	{
		ga->AllocRefs[id].Idx = EVE_GA3_ENTRIES_MAX;
		++ga->AllocRefs[id].Seq; // Seq is always cycled, initial value not important

		/* Skip seq 0 to simplify invalid values */
		if (ga->AllocRefs[id].Seq == 0)
			ga->AllocRefs[id].Seq = 1;
	}

	for (idx = 0; idx < EVE_GA3_ENTRIES_MAX; ++idx)
	{
		ga->AllocEntries[idx].Address = availableSize;
		ga->AllocEntries[idx].Length = 0;
		ga->AllocEntries[idx].Id = EVE_GA3_ENTRIES_MAX;
		ga->AllocEntries[idx].Flags = 0;
	}

	/* First allocation entry spans the entire available RAM_G */
	ga->AllocEntries[0].Address = 0;
	ga->AllocEntries[0].Length = availableSize;
	ga->NbAllocEntries = 1;

	ga->AllocFailedCount = 0;
}

/** One allocation attempt: first-fit scan, no failure bookkeeping. */
static EVE_GpuHandle ga3AllocAttempt(EVE_GpuAlloc3 *ga, uint32_t size, uint16_t flags, uint32_t alignment)
{
	uint32_t idx;
	EVE_GpuHandle ret;

	if (ga->NbAllocEntries >= EVE_GA3_ENTRIES_MAX)
	{
		ret = GA_HANDLE_INVALID;
		return ret;
	}

	/* Scan through entries, find first free block that's large enough */
	for (idx = 0; idx < ga->NbAllocEntries; ++idx)
	{
		if (ga->AllocEntries[idx].Id == EVE_GA3_ENTRIES_MAX)
		{
			const uint32_t address = ga->AllocEntries[idx].Address;
			const uint32_t alignedAddress = (address + alignment - 1) & ~(alignment - 1);
			const uint32_t alignmentOffset = alignedAddress - address;
			const uint32_t overSize = size + alignmentOffset;
			if (ga->AllocEntries[idx].Length >= overSize)
			{
				/* Find an unused handle */
				int id;
				for (id = 0; id < EVE_GA3_ENTRIES_MAX; ++id)
				{
					if (ga->AllocRefs[id].Idx == EVE_GA3_ENTRIES_MAX)
					{
						/* Allocate this block */
						const uint32_t remaining = ga->AllocEntries[idx].Length - overSize;
						ga->AllocEntries[idx].Length = size;
						ga->AllocEntries[idx].Id = id;
						flags |= GA_USED_FLAG;
						ga->AllocEntries[idx].Flags = flags;
						if (alignmentOffset)
						{
							/* Apply alignment offset */
							ga->AllocEntries[idx].Address = alignedAddress;
							if (idx)
							{
								ga->AllocEntries[idx - 1].Length += alignmentOffset;
							}
						}
						ga->AllocRefs[id].Idx = idx;
						++ga->AllocRefs[id].Seq;

						/* Skip seq 0 to simplify invalid values */
						if (ga->AllocRefs[id].Seq == 0)
							ga->AllocRefs[id].Seq = 1;

						/* Insert free space entry after allocated block */
						if (remaining)
						{
							insertFree(ga, idx + 1, remaining);
						}


						ret.Id = id;
						ret.Seq = ga->AllocRefs[id].Seq;
						return ret;
					}
				}

				/* No unused handle found */
				ret = GA_HANDLE_INVALID;
				return ret;
			}
		}
	}

	/* No space left */
	ret = GA_HANDLE_INVALID;
	return ret;
}

/** Pressure eviction: free LOW-flagged entries that have been stale across
 * a full Update sweep without being used. The stale requirement gives the
 * two-cycle guarantee: entries referenced by the currently displayed list
 * are never taken. Returns true if anything was freed. */
static bool ga3EvictStale(EVE_GpuAlloc3 *ga)
{
	uint32_t idx;
	bool freedAny = false;
	for (idx = 0; idx < ga->NbAllocEntries; ++idx)
	{
		if (ga->AllocEntries[idx].Id < EVE_GA3_ENTRIES_MAX
		    && (ga->AllocEntries[idx].Flags & GA_LOW_FLAG)
		    && (ga->AllocEntries[idx].Flags & GA3_STALE_FLAG)
		    && !(ga->AllocEntries[idx].Flags & (GA_USED_FLAG | GA_FIXED_FLAG)))
		{
			freeId(ga, ga->AllocEntries[idx].Id);
			freedAny = true;

			/* Due to free collapse, retry current index */
			--idx;
		}
	}
	return freedAny;
}

EVE_EXTRAS_EXPORT EVE_GpuHandle EVE_GpuAlloc3_AlignedAlloc(EVE_GpuAlloc3 *ga, uint32_t size, uint16_t flags, uint32_t alignment)
{
	EVE_GpuHandle ret;

	/* Always align size to 4 bytes */
	size = (size + 3UL) & ~3UL;

	ret = ga3AllocAttempt(ga, size, flags, alignment);

	/* Pressure eviction: discard stale LOW-flagged allocations and retry
	once. (Frees also collapse entries and release handles, so this relieves
	entry and handle exhaustion as well as space exhaustion.) */
	if (ret.Id >= EVE_GA3_ENTRIES_MAX && ga3EvictStale(ga))
	{
		ret = ga3AllocAttempt(ga, size, flags, alignment);
	}

	if (ret.Id >= EVE_GA3_ENTRIES_MAX)
	{
		++ga->AllocFailedCount;

	}

	return ret;
}

EVE_EXTRAS_EXPORT bool EVE_GpuAlloc3_Truncate(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle, uint32_t size)
{
	if (handle.Id >= EVE_GA3_ENTRIES_MAX)
		return false;
	if (ga->AllocRefs[handle.Id].Seq != handle.Seq)
		return false;

	uint16_t id = handle.Id;
	uint16_t idx = ga->AllocRefs[id].Idx;
	ga->AllocEntries[idx].Flags |= GA_USED_FLAG;
	uint32_t oldSize = ga->AllocEntries[idx].Length;

	if (size == oldSize)
		return true;
	if (size > oldSize || size == 0)
		return false;

	uint32_t diffSize = oldSize - size;
	ga->AllocEntries[idx].Length = size;

	/* Try to extend adjacent free entry */
	if ((uint32_t)(idx + 1) < ga->NbAllocEntries
	    && ga->AllocEntries[idx + 1].Id == EVE_GA3_ENTRIES_MAX)
	{
		ga->AllocEntries[idx + 1].Address -= diffSize;
		ga->AllocEntries[idx + 1].Length += diffSize;
	}
	else if (ga->NbAllocEntries < EVE_GA3_ENTRIES_MAX)
	{
		insertFree(ga, idx + 1, diffSize);
	}
	/* else: no room for a new entry, space is lost (minor fragmentation) */

	return true;
}

EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc3_Get(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle)
{
	if (handle.Id < EVE_GA3_ENTRIES_MAX)
	{
		if (ga->AllocRefs[handle.Id].Seq == handle.Seq)
		{
			uint16_t id = handle.Id;
			uint16_t idx = ga->AllocRefs[id].Idx;
			ga->AllocEntries[idx].Flags |= GA_USED_FLAG;
			return ga->AllocEntries[idx].Address;
		}
	}

	return GA_INVALID;
}

EVE_EXTRAS_EXPORT void EVE_GpuAlloc3_Free(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle)
{
	int id = handle.Id;
	if (id < EVE_GA3_ENTRIES_MAX
	    && ga->AllocRefs[id].Seq == handle.Seq)
	{
		freeId(ga, id);
	}
}

EVE_EXTRAS_EXPORT bool EVE_GpuAlloc3_ScopedFree(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle)
{
	/* Flag for GC after the next completed display-list swap.
	 * GA_USED_FLAG is kept set until that sweep so the active list's RAM_G
	 * remains allocated while the GPU scans it. */
	if (handle.Id < EVE_GA3_ENTRIES_MAX
	    && ga->AllocRefs[handle.Id].Seq == handle.Seq)
	{
		uint16_t idx = ga->AllocRefs[handle.Id].Idx;
		ga->AllocEntries[idx].Flags |= GA_GC_FLAG;
		return true;
	}
	return false;
}

EVE_EXTRAS_EXPORT bool EVE_GpuAlloc3_UpdateFlags(EVE_GpuAlloc3 *ga, EVE_GpuHandle handle, uint32_t mask, uint32_t flags)
{
	/* Only user-mutable eviction-tier bits are touchable post-hoc.
	 * GA_USED_FLAG and GA3_STALE_FLAG are sweep-managed; the alignment bits
	 * are an allocation-time hint baked into the chosen address. Out-of-set
	 * bits in @p mask are silently dropped so the call always applies the
	 * legitimate part of the caller's intent without partial-failure modes. */
	const uint32_t allowed = GA_GC_FLAG | GA_LOW_FLAG | GA_FIXED_FLAG;
	mask &= allowed;

	if (handle.Id >= EVE_GA3_ENTRIES_MAX)
		return false;
	if (ga->AllocRefs[handle.Id].Seq != handle.Seq)
		return false;

	uint16_t idx = ga->AllocRefs[handle.Id].Idx;
	uint16_t cur = ga->AllocEntries[idx].Flags;
	ga->AllocEntries[idx].Flags = (uint16_t)((cur & ~mask) | (flags & mask));
	return true;
}

EVE_EXTRAS_EXPORT bool EVE_GpuAlloc3_Update(EVE_GpuAlloc3 *ga)
{
	uint32_t idx;
	bool freedAny = false;
	for (idx = 0; idx < ga->NbAllocEntries; ++idx)
	{
		if (ga->AllocEntries[idx].Id < EVE_GA3_ENTRIES_MAX)
		{
			/* If GC flag is set and used flag is not set, free this memory */
			if (ga->AllocEntries[idx].Flags & GA_GC_FLAG)
			{
				if (!(ga->AllocEntries[idx].Flags & GA_USED_FLAG))
				{
					freeId(ga, ga->AllocEntries[idx].Id);
					freedAny = true;

					/* Due to free collapse, retry current index */
					--idx;
					continue;
				}
			}

			/* Age LOW-flagged entries: stale after one full sweep without
			 * use, fresh again on any use. Stale entries are eviction
			 * candidates when an allocation would otherwise fail. */
			if (ga->AllocEntries[idx].Flags & GA_LOW_FLAG)
			{
				if (ga->AllocEntries[idx].Flags & GA_USED_FLAG)
					ga->AllocEntries[idx].Flags &= (uint16_t)~GA3_STALE_FLAG;
				else
					ga->AllocEntries[idx].Flags |= GA3_STALE_FLAG;
			}
		}
	}

#if GA3_ENABLE_DEFRAG_SAFE
	for (idx = 0; idx < ga->NbAllocEntries; ++idx)
	{
		/* Find the first empty block */
		if (ga->AllocEntries[idx].Id == EVE_GA3_ENTRIES_MAX)
			break;
	}

	/* Memory is fragmented, try to find a small block that can be moved.
	 * This strategy only works if the first open space is larger than the fragmented blocks. */
	if (idx != ga->NbAllocEntries - 1)
	{
		/* The first empty block is the largest space we can fill to cleanly defragment memory */
		uint32_t leftIdx = idx;
		uint32_t leftSpace = ga->AllocEntries[leftIdx].Length;

		uint32_t largestIdx = EVE_GA3_ENTRIES_MAX;
		uint32_t largestSpace = 0;

		for (idx = leftIdx + 1; idx < ga->NbAllocEntries; ++idx)
		{
			if (ga->AllocEntries[idx].Id != EVE_GA3_ENTRIES_MAX
			    && ga->AllocEntries[idx].Length <= leftSpace
			    && (ga->AllocEntries[idx].Flags & GA_USED_FLAG) == 0
			    && (ga->AllocEntries[idx].Flags & GA_FIXED_FLAG) == 0)
			{
				/* This entry can potentially be moved */
				uint32_t space = 0;

				/* Count space that will be emptied */
				if (idx > leftIdx + 1)
					space += ga->AllocEntries[idx].Length;

				/* Count empty space on the left */
				if (ga->AllocEntries[idx - 1].Id == EVE_GA3_ENTRIES_MAX)
					space += ga->AllocEntries[idx - 1].Length;

				/* Count empty space on the right */
				if (idx + 1 < EVE_GA3_ENTRIES_MAX
				    && ga->AllocEntries[idx + 1].Id == EVE_GA3_ENTRIES_MAX)
					space += ga->AllocEntries[idx + 1].Length;

				if (space > largestSpace)
				{
					largestIdx = idx;
					largestSpace = space;
				}
			}
		}

		if (largestIdx != EVE_GA3_ENTRIES_MAX)
		{
			/* Store handle, address, and size */
			uint16_t handle = ga->AllocEntries[largestIdx].Id;
			uint32_t addr = ga->AllocEntries[largestIdx].Address;
			uint32_t size = ga->AllocEntries[largestIdx].Length;

			/* Get new allocation */
			EVE_GpuHandle newHandle = EVE_GpuAlloc3_Alloc(ga, size, ga->AllocEntries[largestIdx].Flags); // FIXME: Disable defragmentation on aligned allocations!
			idx = ga->AllocRefs[handle].Idx;
			uint32_t newIdx = ga->AllocRefs[newHandle.Id].Idx;
			uint32_t newAddr = ga->AllocEntries[newIdx].Address;

			eve_assert(ga->AllocEntries[idx].Id == handle); /* Verify old allocation */
			eve_printf_debug("Defragmenting allocation %i with handle id %i and size %i bytes, leaving a free space of %i bytes. Copy %i to %i\n",
			    (int)largestIdx, handle, size, (int)largestSpace, (int)addr, (int)newAddr);
			EVE_CoCmd_memCpy(EVE_GetHost(), newAddr, addr, size);
			if (!EVE_Cmd_waitFlush(EVE_GetHost()))
			{
				eve_printf_debug("Failed to copy. Defragmentation failed");
			}
			else
			{
				/* Swap the handles */
				ga->AllocEntries[newIdx].Id = handle;
				ga->AllocEntries[idx].Id = newHandle.Id;
				ga->AllocRefs[handle].Idx = newIdx;
				ga->AllocRefs[newHandle.Id].Idx = idx;

				ga->AllocEntries[newIdx].Flags &= ~GA_USED_FLAG; /* Don't flag the new one as used */
				ga->AllocEntries[idx].Flags |= GA_GC_FLAG; /* Force GC on the old address */
			}
		}
	}
#endif
	/* Keep USED set through defragmentation so the displayed list's assets
	 * cannot move. The next render builds a new set of USED entries. */
	for (idx = 0; idx < ga->NbAllocEntries; ++idx)
	{
		if (ga->AllocEntries[idx].Id < EVE_GA3_ENTRIES_MAX)
			ga->AllocEntries[idx].Flags &= ~GA_USED_FLAG;
	}

	return freedAny;
}

EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc3_GetTotalUsed(EVE_GpuAlloc3 *ga)
{
	uint32_t total = 0;
	uint32_t idx;
	for (idx = 0; idx < ga->NbAllocEntries; ++idx)
	{
		if (ga->AllocEntries[idx].Id < EVE_GA3_ENTRIES_MAX)
		{
			total += ga->AllocEntries[idx].Length;
		}
	}
	return total;
}

EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc3_GetTotal(EVE_GpuAlloc3 *ga)
{
	return ga->TotalMemorySize;
}

#ifndef NDEBUG
EVE_EXTRAS_EXPORT void EVE_GpuAlloc3_Print(EVE_GpuAlloc3 *ga)
{
	uint32_t idx;
	eve_printf_debug("GpuAlloc3:\n");
	for (idx = 0; idx < ga->NbAllocEntries; ++idx)
	{
		eve_printf_debug("%i: id: %i, addr: %li, len: %li, flags: %i\n",
		    (int)idx,
		    (int)ga->AllocEntries[idx].Id,
		    (long int)ga->AllocEntries[idx].Address,
		    (long int)ga->AllocEntries[idx].Length,
		    (int)ga->AllocEntries[idx].Flags);
	}
}
#endif


/* end of file */
