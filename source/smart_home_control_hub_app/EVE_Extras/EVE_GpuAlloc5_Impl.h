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
#ifndef EVE_GPUALLOC5_IMPL_H
#define EVE_GPUALLOC5_IMPL_H

/**
 * @file EVE_GpuAlloc5_Impl.h
 * @brief Internal declarations for the GPU memory allocator.
 *
 * Shared across the three implementation files:
 *   EVE_GpuAlloc5_Data.c  : Pool allocators, handle validation, linked list primitives (L0-L2)
 *   EVE_GpuAlloc5_Heap.c  : Heap entry operations, block management, utility (L3-L6)
 *   EVE_GpuAlloc5.c       : Tracking, core operations, defragmentation, public API (L7-L10)
 *
 * This header is NOT part of the public API.
 */

#include "EVE_GpuAlloc5.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * ============================================================
 * L0: Pool Allocators
 * ============================================================
 * Simple FIFO free-list management for the three entry pools.
 * Take from front, return to back. No cross-dependencies.
 */

/** Allocate a handle from the free handle pool. Returns EVE_GA5_INVALID_ENTRY if none available. */
uint16_t allocHandle(EVE_GpuAlloc5 *ga5);

/** Free a handle back to the pool. Increments Seq (skipping zero) to invalidate outstanding references. */
void freeHandle(EVE_GpuAlloc5 *ga5, uint16_t handleId);

/** Allocate a heap entry from the unused entries pool. Returns EVE_GA5_INVALID_ENTRY if none available. */
uint16_t allocHeapEntry(EVE_GpuAlloc5 *ga5);

/** Return a heap entry to the unused entries pool. */
void freeHeapEntry(EVE_GpuAlloc5 *ga5, uint16_t entryId);

/** Allocate a tracking entry from the free tracking pool. Returns EVE_GA5_INVALID_ENTRY if none available. */
uint16_t allocTrackingEntry(EVE_GpuAlloc5 *ga5);

/** Return a tracking entry to the free tracking pool. */
void freeTrackingEntry(EVE_GpuAlloc5 *ga5, uint16_t entryId);

/*
 * ============================================================
 * L1: Handle Validation
 * ============================================================
 */

/** Validate a handle: checks Id range, Valid flag, Seq match, Idx validity, and cross-checks HandleIdx. */
bool validateHandle(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle);

/*
 * ============================================================
 * L2: Linked List Primitives: Memory Order
 * ============================================================
 * Doubly-linked list of heap entries per block, ordered by memory address.
 */

/** Insert a heap entry after prevEntryIdx in memory order. Updates block LastEntry if needed. */
void insertHeapEntryAfter(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t prevEntryIdx, uint16_t newEntryIdx);

/** Insert a heap entry at the front of a block's memory order list. */
void insertHeapEntryFront(EVE_GpuAlloc5 *ga5, uint8_t blockIdx, uint16_t newEntryIdx);

/** Remove a heap entry from a block's memory order list. */
void removeHeapEntryFromMemoryOrder(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx);

/*
 * ============================================================
 * L2: Linked List Primitives: Free List
 * ============================================================
 * Singly-linked list of free heap entries per block, for fast free-space traversal.
 */

/** Insert a heap entry at the front of a block's free list. O(1). */
void insertHeapEntryIntoFreeList(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx);

/**
 * Find the free list entry pointing to targetIdx.
 * Returns EVE_GA5_INVALID_ENTRY if targetIdx is the first entry or not found.
 */
uint16_t findPreviousInFreeList(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t targetIdx);

/**
 * Find the free list entry pointing to either target1 or target2.
 * Returns EVE_GA5_INVALID_ENTRY if neither is found or if one of them is the first entry.
 */
uint16_t findPreviousInFreeListDual(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t target1, uint16_t target2);

/**
 * Remove entryIdx from the free list given its known predecessor.
 * prevIdx should be EVE_GA5_INVALID_ENTRY if removing the first entry.
 */
void removeHeapEntryFromFreeListAfter(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t prevIdx, uint16_t entryIdx);

/** Remove a heap entry from a block's free list. Searches for the predecessor internally. */
void removeHeapEntryFromFreeList(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx);

/*
 * ============================================================
 * L2: Linked List Primitives: Block Bin List
 * ============================================================
 * Doubly-linked list of blocks per bin (size class).
 */

/** Insert a block into a bin's list sorted by block ID (lowest first). Used for the EMPTY bin. */
void insertBlockSorted(EVE_GpuAlloc5 *ga5, uint8_t block, uint8_t bin);

/** Insert a block at the front of a bin's list. */
void insertBlockFront(EVE_GpuAlloc5 *ga5, uint8_t block, uint8_t bin);

/*
 * ============================================================
 * L3: Heap Entry Operations
 * ============================================================
 * Split, merge, and cleanup of heap entries within a block.
 * Composes L0 pool and L2 list operations.
 */

/**
 * Split a heap entry into two parts at the given size boundary.
 * The original entry keeps the first `size` bytes; returns the new entry (second half).
 * Updates both memory order and free list. Returns EVE_GA5_INVALID_ENTRY on failure.
 */
uint16_t splitHeapEntry(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx, uint32_t size);

/**
 * Merge two known-adjacent free entries. One is removed and its space added to the other.
 * Returns the index of the surviving merged entry.
 */
uint16_t mergeKnownAdjacentFreeEntries(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t leftEntryIdx, uint16_t rightEntryIdx);

/**
 * Attempt to merge a free entry with its adjacent neighbors.
 * Returns the index of the final merged entry (may differ from input if merged with previous).
 */
uint16_t mergeAdjacentFreeEntries(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t entryIdx);

/**
 * Remove a zero-sized free entry that resulted from split/merge operations.
 * Removes from both memory order and free list, returns to the unused pool.
 */
void removeZeroSizedFreeEntry(EVE_GpuAlloc5 *ga5, uint8_t blockIdx, uint16_t entryIdx);

/*
 * ============================================================
 * L4: Block-Heap Search & Allocation
 * ============================================================
 * Per-block allocation logic: searching for free space and carving out allocations.
 */

/**
 * First-fit search: find the first free entry in a block that can satisfy the requested
 * size and alignment. Promotes the found entry to the front of the free list for locality.
 */
uint16_t findFirstFreeEntryInBlockAndMoveToFront(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint32_t size, uint32_t alignment);

/**
 * Last-fit search: find the last free entry (searching backwards through memory order)
 * that can satisfy the requested size and alignment. Used for back-of-block allocation.
 */
uint16_t findLastFreeEntryInBlock(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint32_t size, uint32_t alignment);

/**
 * Allocate at a specific address within a free heap entry, splitting as necessary.
 * The HandleIdx on the allocated entry is left as EVE_GA5_INVALID_ENTRY; caller must set it.
 * Returns the heap entry index for the allocated area, or EVE_GA5_INVALID_ENTRY on failure.
 */
uint16_t allocateFromBlockEntryAtAddress(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint16_t freeEntryIdx, uint32_t address, uint32_t size, bool fixed);

/**
 * Full single-block allocation: search for free space, allocate at the found address,
 * and handle alignment padding. Skips blocks being defragmented or merged.
 * @param back  If true, allocate from the back of the block (used for VERYLARGE/TOP).
 * @param fixed If true, mark the allocation as unmovable during defragmentation.
 */
uint16_t allocateFromBlock(EVE_GpuAlloc5 *ga5, uint16_t blockIdx, uint32_t size, uint32_t alignment, bool back, bool fixed);

/*
 * ============================================================
 * L5: Block Management
 * ============================================================
 * Block lifecycle: bin transitions, VERYLARGE expansion/shrinking.
 * This layer contains the cross-cutting VERYLARGE special cases that
 * touch both block-level and heap-level state.
 */

/**
 * Expand a block's heap range forward (lower address).
 * If the first entry is free, stretches it; otherwise inserts a new free entry.
 * Used when adding a new block to the VERYLARGE contiguous region.
 * Precondition: the new address must be exactly one block size before the current start.
 */
void expandBlockFront(EVE_GpuAlloc5 *ga5, uint8_t blockIdx, uint32_t address);

/**
 * Remove a block from its current bin's linked list.
 * For VERYLARGE blocks, also restores the removed block's heap entry to full block size
 * and shrinks the managing block's range. This is the heap-restore counterpart to
 * insertBlockSecondExpandFirst.
 */
void removeBlockFromBin(EVE_GpuAlloc5 *ga5, uint8_t block);

/**
 * Insert a block as the second entry in a bin, expanding the first block's heap to
 * cover the new block's address range. Used for VERYLARGE contiguous allocation.
 * If the bin is empty, the block becomes the first entry instead.
 * Precondition: at least one unused heap entry must be available (for expandBlockFront).
 */
void insertBlockSecondExpandFirst(EVE_GpuAlloc5 *ga5, uint8_t block, uint8_t bin);

/** Move a block to the front of its current bin's list. No-op if already at front. */
void moveBlockToFront(EVE_GpuAlloc5 *ga5, uint8_t block);

/**
 * Assign a block to a new bin. Removes from current bin and inserts into the new one.
 * Insert strategy depends on bin type:
 *   EMPTY     : sorted by block ID (prefer allocating from front)
 *   VERYLARGE : as second block (expands the managing block's heap)
 *   Other     : at front (new preferred allocation target)
 * Precondition: block must have a single empty allocation entry.
 */
void assignBlock(EVE_GpuAlloc5 *ga5, uint8_t block, uint8_t bin);

/** Find the first block in a bin. Returns EVE_GA5B_INVALID_IDX if the bin is empty. */
uint8_t findBlock(EVE_GpuAlloc5 *ga5, uint8_t bin);

/**
 * Allocate a new block for a bin from the EMPTY pool.
 * For VERYLARGE, searches from the back and always returns the managing (first) block.
 * Returns EVE_GA5B_INVALID_IDX if no empty blocks are available.
 */
uint8_t allocBlock(EVE_GpuAlloc5 *ga5, uint8_t bin);

/** Find or allocate a block for a bin. Tries findBlock first, then allocBlock. */
uint8_t findOrAllocBlock(EVE_GpuAlloc5 *ga5, uint8_t bin);

/*
 * ============================================================
 * L6: Utility
 * ============================================================
 */

/** Classify an allocation size into a bin: SMALL, MEDIUM, LARGE, or VERYLARGE. */
uint8_t determineBin(uint32_t size);

/** Heuristic check for whether a block is fragmented enough to warrant defragmentation. */
bool isBlockFragmented(const EVE_GpuAlloc5 *ga5, uint16_t blockIdx);

/**
 * Debug validation: walk a block's memory order and free list independently,
 * verify all fragment counts (Used, Free, Fixed, Padding) match the tracked values.
 * Fires asserts on mismatch.
 */
void validateBlockFragmentCounts(EVE_GpuAlloc5 *ga5, uint8_t blockIdx);

/*
 * ============================================================
 * L7: Tracking
 * ============================================================
 * Per-render-target dependency tracking. Records which heap entries
 * are used by which render targets, for GC and debugging.
 */

/**
 * Set the current tracking scope to the given heap entry.
 * Bulk-frees any existing tracking entries linked to it, then resets the list.
 * The tracking list is linked through:
 *   first: ga5->HeapEntries[ga5->CurrentTrackingHeapEntry].FirstTrackingEntry
 *   last (insertion only): ga5->LastTrackingEntry
 */
void setTracking(EVE_GpuAlloc5 *ga5, uint16_t heapEntryIdx);

/** Record a heap entry as actively used by the current tracking scope. */
void trackUsage(EVE_GpuAlloc5 *ga5, uint16_t heapEntryIdx);

#endif /* EVE_GPUALLOC5_IMPL_H */
#endif

/* end of file */
