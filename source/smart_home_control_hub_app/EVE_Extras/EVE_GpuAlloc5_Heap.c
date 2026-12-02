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
 * @file EVE_GpuAlloc5_Heap.c
 * @brief GPU allocator internals: heap entry operations, block management, utility (L3-L6).
 *
 * This is the allocator engine layer. It handles splitting and merging of heap entries,
 * searching for free space within blocks, carving out allocations, managing block lifecycle
 * and bin transitions, and the VERYLARGE contiguous multi-block special cases.
 */

#include "EVE_GpuAlloc5_Impl.h"

/*
 * ============================================================
 * L3: Heap Entry Operations
 * ============================================================
 * Split, merge, and cleanup of heap entries within a block.
 */

/**
 * Split a heap entry into two parts at the given size boundary.
 * The original entry keeps the first `size` bytes; a new entry is created for the remainder.
 * Both memory order and free list are updated. Block FragmentsFree is incremented.
 * Returns the new entry index (second half), or EVE_GA5_INVALID_ENTRY on failure.
 */
uint16_t splitHeapEntry(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx, uint32_t size)
{
	EVE_GA5HeapEntry *originalEntry = &ga5->HeapEntries[entryIdx];

	if (originalEntry->Size <= size)
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	uint32_t remainingSize = originalEntry->Size - size;
	if (remainingSize == 0)
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	uint16_t newEntryIdx = allocHeapEntry(ga5);
	if (newEntryIdx == EVE_GA5_INVALID_ENTRY)
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	EVE_GA5HeapEntry *newEntry = &ga5->HeapEntries[newEntryIdx];

	/* Set up the new entry (second half) */
	newEntry->Address = originalEntry->Address + size;
	newEntry->Size = remainingSize;
	newEntry->HandleIdx = EVE_GA5_INVALID_ENTRY; /* New entry starts as free */
	newEntry->FirstTrackingEntry = EVE_GA5_INVALID_ENTRY;

	/* Shrink the original entry */
	originalEntry->Size = size;

	/* Insert the new entry into the memory order list after the original */
	insertHeapEntryAfter(ga5, blockIdx, entryIdx, newEntryIdx);

	/* Update free list: if original was free, re-insert both; otherwise just add the new one */
	if (originalEntry->HandleIdx == EVE_GA5_INVALID_ENTRY)
	{
		/* Original was free, remove and re-insert to keep free list consistent */
		/* (this is suboptimal but correct; could be improved with in-place manipulation) */
		removeHeapEntryFromFreeList(ga5, blockIdx, entryIdx);
		insertHeapEntryIntoFreeList(ga5, blockIdx, entryIdx);
		insertHeapEntryIntoFreeList(ga5, blockIdx, newEntryIdx);
	}
	else
	{
		/* Original was allocated, only the new remainder needs to join the free list */
		insertHeapEntryIntoFreeList(ga5, blockIdx, newEntryIdx);
	}

	ga5->Blocks[blockIdx].FragmentsFree++;

	return newEntryIdx;
}

/**
 * Merge two known-adjacent free entries. Uses findPreviousInFreeListDual to locate
 * whichever entry appears first in the free list, removes it, and absorbs its space
 * into the other. Returns the index of the surviving merged entry.
 */
uint16_t mergeKnownAdjacentFreeEntries(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t leftEntryIdx, uint16_t rightEntryIdx)
{
	uint16_t prevEntryIdx = findPreviousInFreeListDual(ga5, blockIdx, leftEntryIdx, rightEntryIdx);
	uint16_t removeEntryIdx = prevEntryIdx == EVE_GA5_INVALID_ENTRY ? ga5->Blocks[blockIdx].FirstFreeEntry : ga5->HeapEntries[prevEntryIdx].NextFree;
	assert(removeEntryIdx == leftEntryIdx || removeEntryIdx == rightEntryIdx);

	removeHeapEntryFromFreeListAfter(ga5, blockIdx, prevEntryIdx, removeEntryIdx);
	removeHeapEntryFromMemoryOrder(ga5, blockIdx, removeEntryIdx);

	EVE_GA5HeapEntry *rightEntry = &ga5->HeapEntries[rightEntryIdx];
	EVE_GA5HeapEntry *leftEntry = &ga5->HeapEntries[leftEntryIdx];
	if (removeEntryIdx == leftEntryIdx)
	{
		/* Absorb left into right: move address back, expand size */
		rightEntry->Address = leftEntry->Address;
		rightEntry->Size += leftEntry->Size;
	}
	else if (removeEntryIdx == rightEntryIdx)
	{
		/* Absorb right into left: just expand size */
		leftEntry->Size += rightEntry->Size;
	}

	freeHeapEntry(ga5, removeEntryIdx);
	ga5->Blocks[blockIdx].FragmentsFree--;
	if (ga5->HeapEntries[removeEntryIdx].Flags & GA_PADDING_FLAG)
	{
		ga5->Blocks[blockIdx].FragmentsPadding--;
		ga5->HeapEntries[removeEntryIdx].Flags &= ~GA_PADDING_FLAG;
	}

	return removeEntryIdx == rightEntryIdx ? leftEntryIdx : rightEntryIdx;
}

/**
 * Attempt to merge a free entry with its adjacent neighbors in memory order.
 * Checks both next and previous entries; merges if they are also free.
 * Returns the index of the final merged entry (may differ from input if merged with previous).
 */
uint16_t mergeAdjacentFreeEntries(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx)
{
	EVE_GA5HeapEntry *entry = &ga5->HeapEntries[entryIdx];
	uint16_t resultEntryIdx = entryIdx;

	/* Only merge free entries */
	if (entry->HandleIdx != EVE_GA5_INVALID_ENTRY)
	{
		return resultEntryIdx;
	}

	/* Try to merge with next entry (if it's free) */
	if (entry->Next != EVE_GA5_INVALID_ENTRY)
	{
		uint16_t nextEntryIdx = entry->Next;
		EVE_GA5HeapEntry *nextEntry = &ga5->HeapEntries[nextEntryIdx];

		if (nextEntry->HandleIdx == EVE_GA5_INVALID_ENTRY)
		{
			resultEntryIdx = mergeKnownAdjacentFreeEntries(ga5, blockIdx, resultEntryIdx, nextEntryIdx);
			entry = &ga5->HeapEntries[resultEntryIdx];
		}
	}

	/* Try to merge with previous entry (if it's free) */
	if (entry->Prev != EVE_GA5_INVALID_ENTRY)
	{
		uint16_t prevEntryIdx = entry->Prev;
		EVE_GA5HeapEntry *prevEntry = &ga5->HeapEntries[prevEntryIdx];

		if (prevEntry->HandleIdx == EVE_GA5_INVALID_ENTRY)
		{
			resultEntryIdx = mergeKnownAdjacentFreeEntries(ga5, blockIdx, prevEntryIdx, resultEntryIdx);
		}
	}

	return resultEntryIdx;
}

/**
 * Remove a zero-sized free entry that resulted from split/merge/expansion operations.
 * Removes from both memory order and free list, returns to the unused pool,
 * and updates block fragment counts.
 */
void removeZeroSizedFreeEntry(EVE_GpuAlloc5 *ga5, uint8_t blockIdx, uint16_t entryIdx)
{
	assert(ga5->HeapEntries[entryIdx].HandleIdx == EVE_GA5_INVALID_ENTRY); /* Must be free */
	assert(ga5->HeapEntries[entryIdx].Size == 0); /* Must be zero-sized */

	removeHeapEntryFromMemoryOrder(ga5, blockIdx, entryIdx);
	removeHeapEntryFromFreeList(ga5, blockIdx, entryIdx);
	freeHeapEntry(ga5, entryIdx);

	assert(ga5->Blocks[blockIdx].FragmentsFree > 0);
	ga5->Blocks[blockIdx].FragmentsFree--;
	if (ga5->HeapEntries[entryIdx].Flags & GA_PADDING_FLAG)
	{
		assert(ga5->Blocks[blockIdx].FragmentsPadding > 0);
		ga5->Blocks[blockIdx].FragmentsPadding--;
		ga5->HeapEntries[entryIdx].Flags &= ~GA_PADDING_FLAG;
	}
}

/*
 * ============================================================
 * L4: Block-Heap Search & Allocation
 * ============================================================
 * Per-block allocation logic: searching for free space and carving out allocations.
 */

/**
 * First-fit search: walk the block's free list to find the first entry that can
 * satisfy the requested size and alignment. If found and not already at the front
 * of the free list, promotes it there for better cache locality on subsequent allocations.
 */
uint16_t findFirstFreeEntryInBlockAndMoveToFront(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint32_t size, uint32_t alignment)
{
	uint16_t currentEntry = ga5->Blocks[blockIdx].FirstFreeEntry;
	uint16_t prevEntry = EVE_GA5_INVALID_ENTRY;

	while (currentEntry != EVE_GA5_INVALID_ENTRY)
	{
		EVE_GA5HeapEntry *entry = &ga5->HeapEntries[currentEntry];

		uint32_t alignedAddress = (entry->Address + alignment - 1) & ~(alignment - 1);

		if (alignedAddress >= entry->Address && alignedAddress + size <= entry->Address + entry->Size)
		{
			/* Move to front of free list if not already there */
			if (prevEntry != EVE_GA5_INVALID_ENTRY)
			{
				ga5->HeapEntries[prevEntry].NextFree = entry->NextFree;
				entry->NextFree = ga5->Blocks[blockIdx].FirstFreeEntry;
				ga5->Blocks[blockIdx].FirstFreeEntry = currentEntry;
			}

			return currentEntry;
		}

		prevEntry = currentEntry;
		currentEntry = entry->NextFree;
	}

	return EVE_GA5_INVALID_ENTRY;
}

/**
 * Last-fit search: walk backwards through the block's memory-ordered list to find
 * the last free entry that can satisfy the requested size and alignment.
 * Used for back-of-block allocation (VERYLARGE, GA_TOP_FLAG).
 */
uint16_t findLastFreeEntryInBlock(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint32_t size, uint32_t alignment)
{
	uint16_t currentEntry = ga5->Blocks[blockIdx].LastEntry;

	while (currentEntry != EVE_GA5_INVALID_ENTRY)
	{
		EVE_GA5HeapEntry *entry = &ga5->HeapEntries[currentEntry];

		if (entry->HandleIdx == EVE_GA5_INVALID_ENTRY)
		{
			/* For back allocation, align the start address downward. Aligning
			the end instead leaves the start unaligned whenever size is not a
			multiple of alignment. */
			if (entry->Size >= size)
			{
				uint32_t entryEnd = entry->Address + entry->Size;
				uint32_t alignedStart = (entryEnd - size) & ~(alignment - 1);

				if (alignedStart >= entry->Address)
				{
					return currentEntry;
				}
			}
		}

		currentEntry = entry->Prev;
	}

	return EVE_GA5_INVALID_ENTRY;
}

/**
 * Allocate at a specific address within a free heap entry, splitting as necessary.
 * Handles three cases:
 *   1. Space before the requested address → split prefix off
 *   2. Exact fit → no split needed
 *   3. Space after the requested region → split suffix off
 * The HandleIdx on the allocated entry is left as EVE_GA5_INVALID_ENTRY; caller must set it.
 * Returns the heap entry index for the allocated area, or EVE_GA5_INVALID_ENTRY on failure.
 */
uint16_t allocateFromBlockEntryAtAddress(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t freeEntryIdx, uint32_t address, uint32_t size, bool fixed)
{
	EVE_GA5HeapEntry *freeEntry = &ga5->HeapEntries[freeEntryIdx];

	if (freeEntry->HandleIdx != EVE_GA5_INVALID_ENTRY)
	{
		return EVE_GA5_INVALID_ENTRY; /* Entry is not free */
	}

	if (address < freeEntry->Address || address + size > freeEntry->Address + freeEntry->Size)
	{
		return EVE_GA5_INVALID_ENTRY; /* Allocation doesn't fit */
	}

	uint16_t allocEntryIdx = freeEntryIdx;

	/* Case 1: Split before the allocation (alignment padding) */
	if (address > freeEntry->Address)
	{
		uint32_t prefixSize = address - freeEntry->Address;

		uint16_t secondHalfIdx = splitHeapEntry(ga5, blockIdx, freeEntryIdx, prefixSize);
		if (secondHalfIdx == EVE_GA5_INVALID_ENTRY)
		{
			return EVE_GA5_INVALID_ENTRY;
		}

		allocEntryIdx = secondHalfIdx;
	}

	/* Case 2: Split after the allocation (remaining free space) */
	EVE_GA5HeapEntry *allocEntry = &ga5->HeapEntries[allocEntryIdx];
	if (allocEntry->Size > size)
	{
		uint16_t remainderIdx = splitHeapEntry(ga5, blockIdx, allocEntryIdx, size);
		if (remainderIdx == EVE_GA5_INVALID_ENTRY)
		{
			return EVE_GA5_INVALID_ENTRY;
		}
		/* Remainder is automatically added to the free list by splitHeapEntry */
	}

	/* Mark the entry as allocated */
	removeHeapEntryFromFreeList(ga5, blockIdx, allocEntryIdx);
	ga5->HeapEntries[allocEntryIdx].HandleIdx = EVE_GA5_INVALID_ENTRY; /* Caller sets the actual handle */

	/* Update block metrics */
	ga5->Blocks[blockIdx].SpaceUsed += size;
	ga5->Blocks[blockIdx].FragmentsFree--;
	if (ga5->HeapEntries[allocEntryIdx].Flags & GA_PADDING_FLAG)
	{
		assert(ga5->Blocks[blockIdx].FragmentsPadding > 0);
		ga5->Blocks[blockIdx].FragmentsPadding--;
		ga5->HeapEntries[allocEntryIdx].Flags &= ~GA_PADDING_FLAG;
	}
	ga5->Blocks[blockIdx].FragmentsUsed++;
	if (fixed)
		ga5->Blocks[blockIdx].FragmentsFixed++;

	return allocEntryIdx;
}

/**
 * Full single-block allocation: search for free space, compute aligned address,
 * allocate, and flag alignment padding entries.
 * Skips blocks being defragmented or merged, and fragmented blocks when another
 * block of the same bin is already being defragmented.
 * @param back  If true, allocate from the back (used for VERYLARGE/TOP).
 * @param fixed If true, mark as unmovable during defragmentation.
 */
uint16_t allocateFromBlock(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint32_t size, uint32_t alignment, bool back, bool fixed)
{
	/* Don't allocate from blocks that are being defragmented or merged */
	if (blockIdx == ga5->BlockDefragmenting || blockIdx == ga5->BlockMerging)
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	/* Skip fragmented blocks while defragmenting another of the same bin */
	if (ga5->BlockDefragmenting != EVE_GA5B_INVALID_IDX
	    && ga5->Blocks[blockIdx].Bin == ga5->Blocks[ga5->BlockDefragmenting].Bin
	    && isBlockFragmented(ga5, blockIdx))
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	/* Find a suitable free entry in the block */
	uint16_t freeEntryIdx;
	if (back)
	{
		freeEntryIdx = findLastFreeEntryInBlock(ga5, blockIdx, size, alignment);
	}
	else
	{
		freeEntryIdx = findFirstFreeEntryInBlockAndMoveToFront(ga5, blockIdx, size, alignment);
	}

	if (freeEntryIdx == EVE_GA5_INVALID_ENTRY)
	{
		return EVE_GA5_INVALID_ENTRY;
	}

	EVE_GA5HeapEntry *freeEntry = &ga5->HeapEntries[freeEntryIdx];

	/* Calculate the aligned target address */
	uint32_t targetAddress;
	if (back)
	{
		/* Align the start down (not the end), so the result stays aligned even
		when size is not a multiple of alignment. */
		uint32_t entryEnd = freeEntry->Address + freeEntry->Size;
		targetAddress = (entryEnd - size) & ~(alignment - 1);
	}
	else
	{
		targetAddress = (freeEntry->Address + alignment - 1) & ~(alignment - 1);
	}

	uint16_t allocEntryIdx = allocateFromBlockEntryAtAddress(ga5, blockIdx, freeEntryIdx, targetAddress, size, fixed);

	/* If previous entry is free and small enough to be alignment padding, flag it */
	if (allocEntryIdx != EVE_GA5_INVALID_ENTRY)
	{
		assert(!(ga5->HeapEntries[allocEntryIdx].Flags & GA_PADDING_FLAG));

		EVE_GA5HeapEntry *allocEntry = &ga5->HeapEntries[allocEntryIdx];
		if (allocEntry->Prev != EVE_GA5_INVALID_ENTRY)
		{
			EVE_GA5HeapEntry *prevEntry = &ga5->HeapEntries[allocEntry->Prev];
			if (prevEntry->HandleIdx == EVE_GA5_INVALID_ENTRY && prevEntry->Size <= alignment)
			{
				if (!(prevEntry->Flags & GA_PADDING_FLAG))
				{
					prevEntry->Flags |= GA_PADDING_FLAG;
					ga5->Blocks[blockIdx].FragmentsPadding++;
				}
			}
		}

		assert(!(ga5->HeapEntries[allocEntryIdx].Flags & GA_PADDING_FLAG));
	}

	return allocEntryIdx;
}

/*
 * ============================================================
 * L5: Block Management
 * ============================================================
 * Block lifecycle: bin transitions, VERYLARGE expansion/shrinking.
 *
 * This layer contains the cross-cutting VERYLARGE special cases that touch both
 * block-level and heap-level state. The VERYLARGE bin uses a contiguous sequence
 * of blocks at the back of memory, managed through a single "managing block"
 * (always the first in the bin list) whose heap entries span multiple physical blocks.
 */

/**
 * Expand a block's heap range forward (to a lower address).
 * If the first entry is free, simply stretches it backward.
 * Otherwise, inserts a new free entry at the front.
 *
 * Used when adding a new block to the VERYLARGE contiguous region:
 * the managing block's heap grows to cover the new block's address range.
 *
 * Precondition: the new address must be exactly one block size before the current start.
 */
void expandBlockFront(EVE_GpuAlloc5 *ga5, uint8_t blockIdx, uint32_t address)
{
	uint16_t firstEntryIdx = ga5->Blocks[blockIdx].FirstEntry;
	EVE_GA5HeapEntry *firstEntry = &ga5->HeapEntries[firstEntryIdx];
	uint32_t currentStartAddr = firstEntry->Address;

	assert(currentStartAddr == address + EVE_GA5_BLOCK_SIZE);

	if (address >= currentStartAddr)
	{
		return; /* Not actually expanding */
	}

	if (firstEntry->HandleIdx == EVE_GA5_INVALID_ENTRY)
	{
		/* First entry is free, simply extend it backward */
		uint32_t additionalSize = currentStartAddr - address;
		firstEntry->Address = address;
		firstEntry->Size += additionalSize;
	}
	else
	{
		/* First entry is allocated, create a new free entry in front */
		uint16_t newEntryIdx = allocHeapEntry(ga5);
		assert(newEntryIdx != EVE_GA5_INVALID_ENTRY);

		EVE_GA5HeapEntry *newEntry = &ga5->HeapEntries[newEntryIdx];
		newEntry->HandleIdx = EVE_GA5_INVALID_ENTRY;
		newEntry->Address = address;
		newEntry->Size = currentStartAddr - address;
		newEntry->FirstTrackingEntry = EVE_GA5_INVALID_ENTRY;

		insertHeapEntryFront(ga5, blockIdx, newEntryIdx);
		insertHeapEntryIntoFreeList(ga5, blockIdx, newEntryIdx);

		ga5->Blocks[blockIdx].FragmentsFree++;
	}
}

/**
 * Remove a block from its current bin's linked list.
 *
 * For VERYLARGE blocks, this also handles heap restoration:
 *   - The removed block's heap entry is restored to full block size
 *   - The managing block's range is shrunk accordingly
 *   - If the managing block's first entry becomes zero-sized, it is removed
 *
 * Preconditions for VERYLARGE removal:
 *   - The block must be either the second block, or the only block in the bin
 *   - The block's heap must contain a single free entry
 */
void removeBlockFromBin(EVE_GpuAlloc5 *ga5, uint8_t block)
{
	uint8_t currentBin = ga5->Blocks[block].Bin;
	uint8_t prev = ga5->Blocks[block].Prev;
	uint8_t next = ga5->Blocks[block].Next;

	if (currentBin == EVE_GA5B_VERYLARGE)
	{
		/*
		 * VERYLARGE heap restore: undo the expansion that insertBlockSecondExpandFirst performed.
		 * Restore this block's entry to its original block size, and shrink the managing block.
		 */
		uint8_t firstBlock = ga5->FirstBlockByBin[currentBin];
		assert(prev == firstBlock || (block == firstBlock && next == EVE_GA5B_INVALID_IDX));

		uint16_t blockEntryIdx = ga5->Blocks[block].FirstEntry;
		assert(blockEntryIdx == ga5->Blocks[block].LastEntry); /* Only one entry */
		assert(ga5->HeapEntries[blockEntryIdx].HandleIdx == EVE_GA5_INVALID_ENTRY); /* Entry is free */

		if (prev == firstBlock)
		{
			/* This is the second block, verify the managing block's expanded state */
			uint16_t firstBlockEntryIdx = ga5->Blocks[firstBlock].FirstEntry;
			assert(ga5->HeapEntries[firstBlockEntryIdx].HandleIdx == EVE_GA5_INVALID_ENTRY);
			assert(ga5->HeapEntries[firstBlockEntryIdx].Address == ga5->HeapEntries[blockEntryIdx].Address);
			assert(ga5->HeapEntries[firstBlockEntryIdx].Size >= EVE_GA5_BLOCK_SIZE);
			assert(ga5->HeapEntries[blockEntryIdx].Size == 0);

			/* Restore this block's heap entry to full block size */
			ga5->HeapEntries[blockEntryIdx].Size = EVE_GA5_BLOCK_SIZE;

			/* Shrink the managing block's range */
			ga5->HeapEntries[firstBlockEntryIdx].Address += EVE_GA5_BLOCK_SIZE;
			ga5->HeapEntries[firstBlockEntryIdx].Size -= EVE_GA5_BLOCK_SIZE;

			if (!ga5->HeapEntries[firstBlockEntryIdx].Size)
			{
				removeZeroSizedFreeEntry(ga5, firstBlock, firstBlockEntryIdx);
			}
		}
		else
		{
			assert(ga5->HeapEntries[blockEntryIdx].Size == EVE_GA5_BLOCK_SIZE);
		}
	}

	/* Standard doubly-linked list removal */
	if (prev != EVE_GA5B_INVALID_IDX)
	{
		ga5->Blocks[prev].Next = next;
	}
	else
	{
		ga5->FirstBlockByBin[currentBin] = next;
	}

	if (next != EVE_GA5B_INVALID_IDX)
	{
		ga5->Blocks[next].Prev = prev;
	}
}

/**
 * Insert a block as the second entry in a bin, expanding the first block's heap
 * to cover the new block's address range. Used for VERYLARGE contiguous allocation.
 *
 * If the bin is empty, the block simply becomes the first (and only) entry.
 * Otherwise, the managing block's heap is expanded forward via expandBlockFront,
 * and the new block's own heap entry is zeroed (it contributes its address range
 * to the managing block's heap but doesn't maintain its own).
 *
 * Precondition: at least one unused heap entry must be available (for expandBlockFront).
 */
void insertBlockSecondExpandFirst(EVE_GpuAlloc5 *ga5, uint8_t block, uint8_t bin)
{
	uint8_t first = ga5->FirstBlockByBin[bin];

	assert(ga5->FirstUnusedEntry != EVE_GA5_INVALID_ENTRY);

	if (first == EVE_GA5B_INVALID_IDX)
	{
		/* Bin is empty, this becomes the first block */
		ga5->FirstBlockByBin[bin] = block;
		ga5->Blocks[block].Prev = EVE_GA5B_INVALID_IDX;
		ga5->Blocks[block].Next = EVE_GA5B_INVALID_IDX;
	}
	else
	{
		/* Insert as second block (after first) */
		ga5->Blocks[block].Prev = first;
		ga5->Blocks[block].Next = ga5->Blocks[first].Next;

		ga5->Blocks[first].Next = block;

		if (ga5->Blocks[block].Next != EVE_GA5B_INVALID_IDX)
		{
			ga5->Blocks[ga5->Blocks[block].Next].Prev = block;
		}

		/* Expand the managing block's heap to cover the new block's address range.
		 * expandBlockFront requires an unused heap entry; the precondition
		 * assert covers it. TODO: Handle failure gracefully instead of
		 * asserting. */
		uint32_t newBlockStartAddr = block * EVE_GA5_BLOCK_SIZE;
		expandBlockFront(ga5, first, newBlockStartAddr);

		/* Zero the new block's own heap entry since its space is now managed by the first block */
		uint16_t newBlockEntryIdx = ga5->Blocks[block].FirstEntry;
		/* (this block should only have one entry that should be an empty entry) */
		ga5->HeapEntries[newBlockEntryIdx].Size = 0;
	}
}

/** Move a block to the front of its current bin's list. No-op if already at front. */
void moveBlockToFront(EVE_GpuAlloc5 *ga5, uint8_t block)
{
	uint8_t bin = ga5->Blocks[block].Bin;

	if (ga5->FirstBlockByBin[bin] == block)
	{
		return;
	}

	removeBlockFromBin(ga5, block);
	insertBlockFront(ga5, block, bin);
}

/**
 * Assign a block to a new bin. Removes from current bin and inserts into the new one.
 * Insert strategy depends on bin type:
 *   EMPTY     : sorted by block ID (prefer allocating from the lowest address)
 *   VERYLARGE : as second block (expands the managing block's contiguous heap)
 *   Other     : at front (this is the new preferred allocation target)
 *
 * Precondition: block must have a single empty allocation entry.
 */
void assignBlock(EVE_GpuAlloc5 *ga5, uint8_t block, uint8_t bin)
{
	/* Sanity check: block should only have a single empty allocation entry */
	assert(ga5->Blocks[block].FirstEntry == ga5->Blocks[block].LastEntry);
	assert(ga5->HeapEntries[ga5->Blocks[block].FirstEntry].HandleIdx == EVE_GA5_INVALID_ENTRY);

	removeBlockFromBin(ga5, block);

	ga5->Blocks[block].Bin = bin;

	if (bin == EVE_GA5B_EMPTY)
	{
		insertBlockSorted(ga5, block, bin);
	}
	else if (bin == EVE_GA5B_VERYLARGE)
	{
		insertBlockSecondExpandFirst(ga5, block, bin);
	}
	else
	{
		insertBlockFront(ga5, block, bin);
	}
}

/** Find the first block in a bin. Returns EVE_GA5B_INVALID_IDX if the bin is empty. */
uint8_t findBlock(EVE_GpuAlloc5 *ga5, uint8_t bin)
{
	return ga5->FirstBlockByBin[bin];
}

/**
 * Allocate a new block for a bin from the EMPTY pool.
 *
 * For VERYLARGE: searches from the back of memory (highest block index) for the
 * nearest EMPTY block. If a non-EMPTY, non-VERYLARGE block is encountered,
 * allocation fails (that block would need to be defragmented first).
 * Always returns the managing (first) block of the VERYLARGE bin.
 *
 * For other bins: takes the first available EMPTY block.
 *
 * Returns EVE_GA5B_INVALID_IDX if no empty blocks are available.
 */
uint8_t allocBlock(EVE_GpuAlloc5 *ga5, uint8_t bin)
{
	if (bin == EVE_GA5B_VERYLARGE)
	{
		/* Required precondition for expandBlockFront (called via insertBlockSecondExpandFirst) */
		if (ga5->FirstUnusedEntry == EVE_GA5_INVALID_ENTRY)
			return EVE_GA5B_INVALID_IDX;

		int block;
		for (block = ga5->NbBlocks - 1; block >= 0; --block)
		{
			uint8_t currentBin = ga5->Blocks[block].Bin;
			if (currentBin == EVE_GA5B_EMPTY)
			{
				assignBlock(ga5, (uint8_t)block, EVE_GA5B_VERYLARGE);
				return ga5->FirstBlockByBin[EVE_GA5B_VERYLARGE];
			}
			if (currentBin != EVE_GA5B_VERYLARGE)
			{
				/* Non-empty, non-VERYLARGE block in the way, can't expand contiguous region.
				 * (If there are empty blocks beyond this, the blocking block should be
				 * defragmented into another block. For critical allocations, a FORCEDEFRAG
				 * flag could bypass this, but only if the render engine has been synced.) */
				return EVE_GA5B_INVALID_IDX;
			}
		}
		return EVE_GA5B_INVALID_IDX;
	}
	else
	{
		uint8_t block = findBlock(ga5, EVE_GA5B_EMPTY);
		if (block != EVE_GA5B_INVALID_IDX)
		{
			assignBlock(ga5, block, bin);
			return block;
		}
		return EVE_GA5B_INVALID_IDX;
	}
}

/** Find or allocate a block for a bin. Tries findBlock first, then allocBlock. */
uint8_t findOrAllocBlock(EVE_GpuAlloc5 *ga5, uint8_t bin)
{
	uint8_t block = findBlock(ga5, bin);
	if (block == EVE_GA5B_INVALID_IDX)
	{
		block = allocBlock(ga5, bin);
	}
	return block;
}

/*
 * ============================================================
 * L6: Utility
 * ============================================================
 */

/** Classify an allocation size into a bin: SMALL (<64KB), MEDIUM (<256KB), LARGE (<1MB), or VERYLARGE. */
uint8_t determineBin(uint32_t size)
{
	if (size < EVE_GA5_SMALL_SIZE)
		return EVE_GA5B_SMALL;
	if (size < EVE_GA5_MEDIUM_SIZE)
		return EVE_GA5B_MEDIUM;
	if (size < EVE_GA5_LARGE_SIZE)
		return EVE_GA5B_LARGE;
	return EVE_GA5B_VERYLARGE;
}

/**
 * Heuristic check for whether a block is fragmented enough to warrant defragmentation.
 * Considers multiple criteria:
 *   - Number of free fragments (excluding fixed and padding)
 *   - Space utilization (less than 50% used)
 *   - Ratio of free to used fragments
 * Returns false for empty blocks or blocks with only one effective fragment.
 */
bool isBlockFragmented(const EVE_GpuAlloc5 *ga5, uint16_t blockIdx)
{
	assert(ga5 && blockIdx < ga5->NbBlocks);

	const EVE_GA5BlockState *block = &ga5->Blocks[blockIdx];

	if (block->Bin == EVE_GA5B_EMPTY || (block->FragmentsFree + block->FragmentsUsed - block->FragmentsFixed - block->FragmentsPadding) <= 1)
		return false;

	bool tooManyFreeFragments = block->FragmentsFree > (2 + block->FragmentsFixed + block->FragmentsPadding);
	bool lowUtilization = block->SpaceUsed < (EVE_GA5_BLOCK_SIZE / 2);
	bool highFragmentRatio = block->FragmentsFree > (block->FragmentsUsed / 2) + block->FragmentsFixed + block->FragmentsPadding;

	return (tooManyFreeFragments && lowUtilization) || (highFragmentRatio && block->FragmentsFree > (1 + block->FragmentsFixed + block->FragmentsPadding));
}

/**
 * Debug validation: walk a block's memory order and free list independently,
 * count all fragment types, and assert that the counts match the block's tracked values.
 *
 * Validates:
 *   - FragmentsUsed, FragmentsFree, FragmentsPadding, FragmentsFixed
 *   - Free list count matches memory order free count
 *   - Used + Free = total fragments
 *   - Every entry in the free list is actually marked as free
 */
void validateBlockFragmentCounts(EVE_GpuAlloc5 *ga5, uint8_t blockIdx)
{
	if (blockIdx >= ga5->NbBlocks)
	{
		assert(false && "Invalid block index");
		return;
	}

	EVE_GA5BlockState *block = &ga5->Blocks[blockIdx];

	/* Count fragments by walking memory order */
	uint16_t memoryOrderUsed = 0;
	uint16_t memoryOrderFree = 0;
	uint16_t memoryOrderPadding = 0;
	uint16_t memoryOrderFixed = 0;
	uint16_t totalFragments = 0;

	uint16_t currentEntry = block->FirstEntry;
	while (currentEntry != EVE_GA5_INVALID_ENTRY)
	{
		totalFragments++;

		EVE_GA5HeapEntry *entry = &ga5->HeapEntries[currentEntry];
		if (entry->HandleIdx == EVE_GA5_INVALID_ENTRY)
		{
			memoryOrderFree++;
			if (entry->Flags & GA_PADDING_FLAG)
			{
				memoryOrderPadding++;
			}
		}
		else
		{
			memoryOrderUsed++;
			if (entry->Flags & GA_FIXED_FLAG)
			{
				memoryOrderFixed++;
			}
		}

		currentEntry = entry->Next;
	}

	/* Count free fragments by walking free list */
	uint16_t freeListCount = 0;
	uint16_t freeListPadding = 0;
	uint16_t currentFree = block->FirstFreeEntry;
	while (currentFree != EVE_GA5_INVALID_ENTRY)
	{
		freeListCount++;

		assert(ga5->HeapEntries[currentFree].HandleIdx == EVE_GA5_INVALID_ENTRY && "Entry in free list is not marked as free");

		if (ga5->HeapEntries[currentFree].Flags & GA_PADDING_FLAG)
		{
			freeListPadding++;
		}

		currentFree = ga5->HeapEntries[currentFree].NextFree;
	}

	/* Validate all counts match */
	assert(memoryOrderUsed == block->FragmentsUsed && "Memory order used count doesn't match tracked FragmentsUsed");
	assert(memoryOrderFree == block->FragmentsFree && "Memory order free count doesn't match tracked FragmentsFree");
	assert(memoryOrderPadding == block->FragmentsPadding && "Memory order padding count doesn't match tracked FragmentsPadding");
	assert(memoryOrderFixed == block->FragmentsFixed && "Memory order fixed count doesn't match tracked FragmentsFixed");
	assert(freeListCount == block->FragmentsFree && "Free list count doesn't match tracked FragmentsFree");
	assert(freeListPadding == block->FragmentsPadding && "Free list padding count doesn't match tracked FragmentsPadding");
	assert(memoryOrderFree == freeListCount && "Memory order free count doesn't match free list count");
	assert(memoryOrderPadding == freeListPadding && "Memory order padding count doesn't match free list padding count");
	assert(memoryOrderUsed + memoryOrderFree == totalFragments && "Used + Free doesn't equal total fragments");

	/* Additional validation: verify block is empty iff it has exactly one free fragment.
	 * (This assertion may be too strict depending on when blocks get reassigned;
	 * uncomment if blocks are immediately reassigned to EMPTY when emptied.) */
	/*
	bool blockShouldBeEmpty = (block->FragmentsUsed == 0 && block->FragmentsFree == 1);
	bool blockMarkedEmpty = (block->Bin == EVE_GA5B_EMPTY);
	assert(blockShouldBeEmpty == blockMarkedEmpty && "Block empty state doesn't match fragment counts");
	*/
}

#endif

/* end of file */
