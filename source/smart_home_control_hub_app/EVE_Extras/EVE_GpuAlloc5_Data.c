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

/* GpuAlloc5 can be compiled out project-wide; see EVE_GpuAlloc5.h. Defaulted
 * here as well so this file stays self-contained without EVE_Config. */
#ifndef EVE_GPUALLOC5_ENABLE
#define EVE_GPUALLOC5_ENABLE 1
#endif
#if EVE_GPUALLOC5_ENABLE
/**
 * @file EVE_GpuAlloc5_Data.c
 * @brief GPU allocator internals: pool allocators, handle validation, linked list primitives (L0-L2).
 *
 * This is the foundation layer. All functions here operate purely on the allocator's
 * internal data structures (free lists, linked lists) with no knowledge of allocation
 * policy or block semantics.
 */

#include "EVE_GpuAlloc5_Impl.h"

/*
 * ============================================================
 * L0: Pool Allocators
 * ============================================================
 * Simple FIFO free-list management for handles, heap entries,
 * and tracking entries. Take from front, return to back.
 */

/** Allocate a handle from the free handle pool. Returns EVE_GA5_INVALID_ENTRY if none available. */
uint16_t allocHandle(EVE_GpuAlloc5 *ga5)
{
	if (ga5->FirstFreeHandle == EVE_GA5_INVALID_ENTRY)
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	uint16_t handleId = ga5->FirstFreeHandle;

	ga5->FirstFreeHandle = ga5->HandleEntries[handleId].Idx;

	if (ga5->FirstFreeHandle == EVE_GA5_INVALID_ENTRY)
	{
		ga5->LastFreeHandle = EVE_GA5_INVALID_ENTRY;
	}

	ga5->HandleEntries[handleId].Valid = 1;
	ga5->HandleEntries[handleId].Idx = EVE_GA5_INVALID_ENTRY;

	return handleId;
}

/** Free a handle back to the pool. Increments Seq (skipping zero) to invalidate outstanding references. */
void freeHandle(EVE_GpuAlloc5 *ga5, uint16_t handleId)
{
	ga5->HandleEntries[handleId].Valid = 0;

	if (ga5->FirstFreeHandle == EVE_GA5_INVALID_ENTRY)
	{
		ga5->FirstFreeHandle = handleId;
		ga5->LastFreeHandle = handleId;
		ga5->HandleEntries[handleId].Idx = EVE_GA5_INVALID_ENTRY;
	}
	else
	{
		ga5->HandleEntries[ga5->LastFreeHandle].Idx = handleId;
		ga5->HandleEntries[handleId].Idx = EVE_GA5_INVALID_ENTRY;
		ga5->LastFreeHandle = handleId;
	}

	/* Increment sequence number, skip zero to simplify invalid checks */
	do
	{
		ga5->HandleEntries[handleId].Seq++;
	} while (!ga5->HandleEntries[handleId].Seq);
}

/** Allocate a heap entry from the unused entries pool. Returns EVE_GA5_INVALID_ENTRY if none available. */
uint16_t allocHeapEntry(EVE_GpuAlloc5 *ga5)
{
	if (ga5->FirstUnusedEntry == EVE_GA5_INVALID_ENTRY)
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	uint16_t entryId = ga5->FirstUnusedEntry;

	ga5->FirstUnusedEntry = ga5->HeapEntries[entryId].Next;

	if (ga5->FirstUnusedEntry == EVE_GA5_INVALID_ENTRY)
	{
		ga5->LastUnusedEntry = EVE_GA5_INVALID_ENTRY;
	}

	ga5->HeapEntries[entryId].Next = EVE_GA5_INVALID_ENTRY;

	return entryId;
}

/** Return a heap entry to the unused entries pool. */
void freeHeapEntry(EVE_GpuAlloc5 *ga5, uint16_t entryId)
{
	if (ga5->FirstUnusedEntry == EVE_GA5_INVALID_ENTRY)
	{
		ga5->FirstUnusedEntry = entryId;
		ga5->LastUnusedEntry = entryId;
		ga5->HeapEntries[entryId].Next = EVE_GA5_INVALID_ENTRY;
	}
	else
	{
		ga5->HeapEntries[ga5->LastUnusedEntry].Next = entryId;
		ga5->HeapEntries[entryId].Next = EVE_GA5_INVALID_ENTRY;
		ga5->LastUnusedEntry = entryId;
	}
}

/** Allocate a tracking entry from the free tracking pool. Returns EVE_GA5_INVALID_ENTRY if none available. */
uint16_t allocTrackingEntry(EVE_GpuAlloc5 *ga5)
{
	if (ga5->FirstFreeTracking == EVE_GA5_INVALID_ENTRY)
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	uint16_t entryId = ga5->FirstFreeTracking;

	ga5->FirstFreeTracking = ga5->TrackingEntries[entryId].Next;

	if (ga5->FirstFreeTracking == EVE_GA5_INVALID_ENTRY)
	{
		ga5->LastFreeTracking = EVE_GA5_INVALID_ENTRY;
	}

	ga5->TrackingEntries[entryId].Next = EVE_GA5_INVALID_ENTRY;

	return entryId;
}

/** Return a tracking entry to the free tracking pool. */
void freeTrackingEntry(EVE_GpuAlloc5 *ga5, uint16_t entryId)
{
	if (ga5->FirstFreeTracking == EVE_GA5_INVALID_ENTRY)
	{
		ga5->FirstFreeTracking = entryId;
		ga5->LastFreeTracking = entryId;
		ga5->TrackingEntries[entryId].Next = EVE_GA5_INVALID_ENTRY;
	}
	else
	{
		ga5->TrackingEntries[ga5->LastFreeTracking].Next = entryId;
		ga5->TrackingEntries[entryId].Next = EVE_GA5_INVALID_ENTRY;
		ga5->LastFreeTracking = entryId;
	}
}

/*
 * ============================================================
 * L1: Handle Validation
 * ============================================================
 */

/**
 * Validate a handle by checking all consistency invariants:
 *   1. Handle ID within valid range
 *   2. Handle marked as valid
 *   3. Sequence numbers match (detects use-after-free)
 *   4. Handle points to a valid heap entry
 *   5. Heap entry's HandleIdx cross-references back to this handle
 */
bool validateHandle(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle)
{
	return handle.Id < EVE_GA5_HANDLES_MAX
	    && ga5->HandleEntries[handle.Id].Valid
	    && ga5->HandleEntries[handle.Id].Seq == handle.Seq
	    && ga5->HandleEntries[handle.Id].Idx < EVE_GA5_ENTRIES_MAX
	    && ga5->HeapEntries[ga5->HandleEntries[handle.Id].Idx].HandleIdx == handle.Id;
}

/*
 * ============================================================
 * L2: Linked List Primitives: Memory Order
 * ============================================================
 * Doubly-linked list of heap entries per block, ordered by memory address.
 * Each block maintains FirstEntry/LastEntry pointers.
 */

/** Insert a heap entry after prevEntryIdx in memory order. Updates block LastEntry if needed. */
void insertHeapEntryAfter(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t prevEntryIdx, uint16_t newEntryIdx)
{
	EVE_GA5HeapEntry *prevEntry = &ga5->HeapEntries[prevEntryIdx];
	EVE_GA5HeapEntry *newEntry = &ga5->HeapEntries[newEntryIdx];

	newEntry->Prev = prevEntryIdx;
	newEntry->Next = prevEntry->Next;

	prevEntry->Next = newEntryIdx;

	if (newEntry->Next != EVE_GA5_INVALID_ENTRY)
	{
		ga5->HeapEntries[newEntry->Next].Prev = newEntryIdx;
	}
	else
	{
		ga5->Blocks[blockIdx].LastEntry = newEntryIdx;
	}
}

/** Insert a heap entry at the front of a block's memory order list. */
void insertHeapEntryFront(EVE_GpuAlloc5 *ga5, uint8_t blockIdx, uint16_t newEntryIdx)
{
	uint16_t oldFirstIdx = ga5->Blocks[blockIdx].FirstEntry;
	EVE_GA5HeapEntry *newEntry = &ga5->HeapEntries[newEntryIdx];

	newEntry->Prev = EVE_GA5_INVALID_ENTRY;
	newEntry->Next = oldFirstIdx;

	if (oldFirstIdx != EVE_GA5_INVALID_ENTRY)
	{
		ga5->HeapEntries[oldFirstIdx].Prev = newEntryIdx;
	}
	else
	{
		/* Block was empty, new entry is also the last entry */
		ga5->Blocks[blockIdx].LastEntry = newEntryIdx;
	}

	ga5->Blocks[blockIdx].FirstEntry = newEntryIdx;
}

/** Remove a heap entry from a block's memory order list. */
void removeHeapEntryFromMemoryOrder(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx)
{
	EVE_GA5HeapEntry *entry = &ga5->HeapEntries[entryIdx];

	if (entry->Prev != EVE_GA5_INVALID_ENTRY)
	{
		ga5->HeapEntries[entry->Prev].Next = entry->Next;
	}
	else
	{
		ga5->Blocks[blockIdx].FirstEntry = entry->Next;
	}

	if (entry->Next != EVE_GA5_INVALID_ENTRY)
	{
		ga5->HeapEntries[entry->Next].Prev = entry->Prev;
	}
	else
	{
		ga5->Blocks[blockIdx].LastEntry = entry->Prev;
	}
}

/*
 * ============================================================
 * L2: Linked List Primitives: Free List
 * ============================================================
 * Singly-linked list of free heap entries per block (via NextFree).
 * Enables fast traversal of free space without walking the full memory order.
 */

/** Insert a heap entry at the front of a block's free list. O(1). */
void insertHeapEntryIntoFreeList(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx)
{
	ga5->HeapEntries[entryIdx].NextFree = ga5->Blocks[blockIdx].FirstFreeEntry;
	ga5->Blocks[blockIdx].FirstFreeEntry = entryIdx;
}

/**
 * Find the free list entry pointing to targetIdx.
 * Returns EVE_GA5_INVALID_ENTRY if targetIdx is the first entry or not found.
 */
uint16_t findPreviousInFreeList(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t targetIdx)
{
	uint16_t current = ga5->Blocks[blockIdx].FirstFreeEntry;

	if (current == targetIdx)
		return EVE_GA5_INVALID_ENTRY;

	while (current != EVE_GA5_INVALID_ENTRY)
	{
		uint16_t next = ga5->HeapEntries[current].NextFree;
		if (next == targetIdx)
			return current;
		current = next;
	}

	return EVE_GA5_INVALID_ENTRY;
}

/**
 * Find the free list entry pointing to either target1 or target2.
 * Returns EVE_GA5_INVALID_ENTRY if neither is found or if one of them is the first entry.
 */
uint16_t findPreviousInFreeListDual(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t target1, uint16_t target2)
{
	uint16_t current = ga5->Blocks[blockIdx].FirstFreeEntry;

	/* Check if either target is the first entry */
	if (current == target1)
		return EVE_GA5_INVALID_ENTRY;
	if (current == target2)
		return EVE_GA5_INVALID_ENTRY;

	while (current != EVE_GA5_INVALID_ENTRY)
	{
		uint16_t next = ga5->HeapEntries[current].NextFree;
		if (next == target1)
			return current;
		if (next == target2)
			return current;
		current = next;
	}

	return EVE_GA5_INVALID_ENTRY;
}

/**
 * Remove entryIdx from the free list given its known predecessor.
 * prevIdx should be EVE_GA5_INVALID_ENTRY if removing the first entry.
 */
void removeHeapEntryFromFreeListAfter(EVE_GpuAlloc5 *ga5, uint16_t blockIdx,
    uint16_t prevIdx, uint16_t entryIdx)
{
	if (prevIdx == EVE_GA5_INVALID_ENTRY)
	{
		ga5->Blocks[blockIdx].FirstFreeEntry = ga5->HeapEntries[entryIdx].NextFree;
	}
	else
	{
		ga5->HeapEntries[prevIdx].NextFree = ga5->HeapEntries[entryIdx].NextFree;
	}

	ga5->HeapEntries[entryIdx].NextFree = EVE_GA5_INVALID_ENTRY;
}

/** Remove a heap entry from a block's free list. Searches for the predecessor internally. */
void removeHeapEntryFromFreeList(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx)
{
	uint16_t prevIdx = findPreviousInFreeList(ga5, blockIdx, entryIdx);
	removeHeapEntryFromFreeListAfter(ga5, blockIdx, prevIdx, entryIdx);
}

/*
 * ============================================================
 * L2: Linked List Primitives: Block Bin List
 * ============================================================
 * Doubly-linked list of blocks per bin (size class).
 * Each bin maintains a FirstBlockByBin head pointer.
 */

/** Insert a block into a bin's list sorted by block ID (lowest first). Used for the EMPTY bin. */
void insertBlockSorted(EVE_GpuAlloc5 *ga5, uint8_t block, uint8_t bin)
{
	uint8_t prev = EVE_GA5B_INVALID_IDX;
	uint8_t current = ga5->FirstBlockByBin[bin];

	while (current != EVE_GA5B_INVALID_IDX && current < block)
	{
		prev = current;
		current = ga5->Blocks[current].Next;
	}

	ga5->Blocks[block].Prev = prev;
	ga5->Blocks[block].Next = current;

	if (prev != EVE_GA5B_INVALID_IDX)
	{
		ga5->Blocks[prev].Next = block;
	}
	else
	{
		ga5->FirstBlockByBin[bin] = block;
	}

	if (current != EVE_GA5B_INVALID_IDX)
	{
		ga5->Blocks[current].Prev = block;
	}
}

/** Insert a block at the front of a bin's list. */
void insertBlockFront(EVE_GpuAlloc5 *ga5, uint8_t block, uint8_t bin)
{
	uint8_t oldFirst = ga5->FirstBlockByBin[bin];

	ga5->Blocks[block].Prev = EVE_GA5B_INVALID_IDX;
	ga5->Blocks[block].Next = oldFirst;

	if (oldFirst != EVE_GA5B_INVALID_IDX)
	{
		ga5->Blocks[oldFirst].Prev = block;
	}

	ga5->FirstBlockByBin[bin] = block;
}

#endif

/* end of file */
