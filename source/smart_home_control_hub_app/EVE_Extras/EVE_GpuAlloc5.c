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
 * @file EVE_GpuAlloc5.c
 * @brief GPU allocator: tracking, core operations, defragmentation, and public API (L7-L10).
 *
 * This is the top-level file. It implements the public API surface and the internal
 * core operations (free path, defragmentation) that orchestrate the lower layers.
 *
 * Implementation is split across three files:
 *   EVE_GpuAlloc5_Data.c  : Pool allocators, handle validation, linked list primitives (L0-L2)
 *   EVE_GpuAlloc5_Heap.c  : Heap entry operations, block management, utility (L3-L6)
 *   EVE_GpuAlloc5.c       : This file: tracking, core ops, defrag, public API (L7-L10)
 */

#include "EVE_GpuAlloc5_Impl.h"

/*
 * ============================================================
 * L7: Tracking
 * ============================================================
 * Per-render-target dependency tracking. Records which heap entries are used
 * by which render targets. The tracking list is a singly-linked chain of
 * EVE_GA5TrackingEntry records, anchored by a heap entry's FirstTrackingEntry.
 *
 * Primary use: when a render target is re-rendered, its tracking list is bulk-freed
 * (via setTracking) and rebuilt as assets are referenced (via trackUsage).
 *
 * NOTE: Without tracking, discarding unused cached assets could cause freezes when
 * touch tag handling triggers re-rendering of render targets that reference those assets.
 * The tracking list allows recursively flagging all heap entries used by a tracked
 * render target as "recently used" even when skipping the rendering stage.
 *
 * (TODO: Also consider reverse tracking, i.e. which heap entries are used by which
 * heap entries (many-to-many), for more precise GC.)
 * (TODO: Revise linking structure: use a dummy tracking entry as first/last pointer
 * to avoid scanning on free.)
 */

/**
 * Set the current tracking scope to the given heap entry.
 * Bulk-frees any existing tracking entries linked to it by appending the entire chain
 * to the free tracking pool in one operation. Then resets the list for new tracking.
 */
void setTracking(EVE_GpuAlloc5 *ga5, uint16_t heapEntryIdx)
{
	uint16_t firstTracking = ga5->HeapEntries[heapEntryIdx].FirstTrackingEntry;

	/* If there are existing tracking entries, bulk-free the entire chain */
	if (firstTracking != EVE_GA5_INVALID_ENTRY)
	{
		/* Find the last entry in the chain */
		uint16_t lastTracking = firstTracking;
		while (ga5->TrackingEntries[lastTracking].Next != EVE_GA5_INVALID_ENTRY)
		{
			lastTracking = ga5->TrackingEntries[lastTracking].Next;
		}

		/* Append the entire chain to the back of the free tracking pool */
		if (ga5->FirstFreeTracking == EVE_GA5_INVALID_ENTRY)
		{
			ga5->FirstFreeTracking = firstTracking;
			ga5->LastFreeTracking = lastTracking;
		}
		else
		{
			ga5->TrackingEntries[ga5->LastFreeTracking].Next = firstTracking;
			ga5->LastFreeTracking = lastTracking;
		}
	}

	/* Reset the tracking list for this heap entry */
	ga5->HeapEntries[heapEntryIdx].FirstTrackingEntry = EVE_GA5_INVALID_ENTRY;

	/* Set as the current tracking scope */
	ga5->CurrentTrackingHeapEntry = heapEntryIdx;
	ga5->LastTrackingEntry = EVE_GA5_INVALID_ENTRY;
}

/** Record a heap entry as actively used by the current tracking scope. */
void trackUsage(EVE_GpuAlloc5 *ga5, uint16_t heapEntryIdx)
{
	uint16_t trackingIdx = allocTrackingEntry(ga5);
	if (trackingIdx == EVE_GA5_INVALID_ENTRY)
	{
		return; /* No tracking entries available */
	}

	ga5->TrackingEntries[trackingIdx].EntryIdx = heapEntryIdx;
	ga5->TrackingEntries[trackingIdx].Next = EVE_GA5_INVALID_ENTRY;

	if (ga5->LastTrackingEntry == EVE_GA5_INVALID_ENTRY)
	{
		/* First entry in the tracking list */
		ga5->HeapEntries[ga5->CurrentTrackingHeapEntry].FirstTrackingEntry = trackingIdx;
		ga5->LastTrackingEntry = trackingIdx;
	}
	else
	{
		/* Append to the end */
		ga5->TrackingEntries[ga5->LastTrackingEntry].Next = trackingIdx;
		ga5->LastTrackingEntry = trackingIdx;
	}
}

/*
 * ============================================================
 * L8: Core Internal Operations
 * ============================================================
 * The full free path: update metrics, return to free list, merge neighbors,
 * handle block reassignment, and VERYLARGE block shrinking.
 */

/**
 * Free an allocation by its handle ID. This is the core free implementation
 * used by both EVE_GpuAlloc5_Free and the scoped free release in UpdateFree.
 *
 * Steps:
/**
 * Release fully-free front blocks of the VERYLARGE contiguous region back to the
 * EMPTY pool. The managing block's heap entry is shrunk forward (front-shifted)
 * by BLOCK_SIZE per release; stops at the first non-block-sized or non-free
 * front entry (typically the next allocated entry, such as the reserved area
 * at the back of memory, or any persisted VL allocation). Safe to call when the
 * VL region is empty (FirstBlockByBin[VL] == INVALID).
 *
 * Called from:
 *   - freeByHandleId after a VL allocation is freed (peels back blocks the freed
 *     entry made fully redundant)
 *   - allocCascade after a multi-block VL grow attempt fails (release the just-
 *     grabbed blocks back to EMPTY instead of leaving them locked in VL)
 */
static void shrinkVeryLargeFront(EVE_GpuAlloc5 *ga5)
{
	uint8_t blockIdx = ga5->FirstBlockByBin[EVE_GA5B_VERYLARGE];
	while (blockIdx != EVE_GA5B_INVALID_IDX
	    && ga5->HeapEntries[ga5->Blocks[blockIdx].FirstEntry].Size >= EVE_GA5_BLOCK_SIZE
	    && ga5->HeapEntries[ga5->Blocks[blockIdx].FirstEntry].HandleIdx == EVE_GA5_INVALID_ENTRY)
	{
		if (ga5->Blocks[blockIdx].Next != EVE_GA5B_INVALID_IDX)
		{
			/* Release the second block (which covers the front of the region) */
			assignBlock(ga5, ga5->Blocks[blockIdx].Next, EVE_GA5B_EMPTY);
		}
		else
		{
			/* Only one block left, release it entirely */
			assignBlock(ga5, blockIdx, EVE_GA5B_EMPTY);
			break;
		}
	}
}

/**
 *   1. Look up heap entry from handle
 *   2. Determine managing block (VERYLARGE uses the first block in the bin)
 *   3. Update block metrics (SpaceUsed, FragmentsUsed, FragmentsFixed)
 *   4. Mark entry as free and add to free list
 *   5. Merge with adjacent free entries
 *   6. For VERYLARGE: shrink contiguous region if front blocks are now empty
 *      For other bins: reassign block to EMPTY if fully freed
 *   7. Free the handle
 */
static void freeByHandleId(EVE_GpuAlloc5 *ga5, uint16_t handleId)
{
	uint16_t heapEntryIdx = ga5->HandleEntries[handleId].Idx;
	EVE_GA5HeapEntry *entry = &ga5->HeapEntries[heapEntryIdx];

	/* Determine the managing block index */
	uint8_t blockIdx = entry->Address / EVE_GA5_BLOCK_SIZE;

	/* For VERYLARGE, use the managing (first) block since the heap spans multiple blocks */
	if (ga5->Blocks[blockIdx].Bin == EVE_GA5B_VERYLARGE)
	{
		blockIdx = ga5->FirstBlockByBin[EVE_GA5B_VERYLARGE];
	}

	/* TODO: Free tracking entries if any */

	/* Update block metrics */
	ga5->Blocks[blockIdx].SpaceUsed -= entry->Size;
	ga5->Blocks[blockIdx].FragmentsUsed--;
	if (entry->Flags & GA_FIXED_FLAG)
		ga5->Blocks[blockIdx].FragmentsFixed--;

	/* Mark entry as free and add to free list */
	entry->HandleIdx = EVE_GA5_INVALID_ENTRY;
	insertHeapEntryIntoFreeList(ga5, blockIdx, heapEntryIdx);
	ga5->Blocks[blockIdx].FragmentsFree++;

	/* Merge with adjacent free entries to reduce fragmentation */
	uint16_t finalEntryIdx = mergeAdjacentFreeEntries(ga5, blockIdx, heapEntryIdx);
	(void)finalEntryIdx;

	/* Check if the block can be reassigned */
	if (ga5->Blocks[blockIdx].Bin == EVE_GA5B_VERYLARGE)
	{
		shrinkVeryLargeFront(ga5);
	}
	else
	{
		/* Non-VERYLARGE: if the block has a single free entry, it's fully empty */
		if (ga5->Blocks[blockIdx].FirstEntry == ga5->Blocks[blockIdx].LastEntry
		    && ga5->HeapEntries[ga5->Blocks[blockIdx].FirstEntry].HandleIdx == EVE_GA5_INVALID_ENTRY)
		{
			assignBlock(ga5, blockIdx, EVE_GA5B_EMPTY);
		}
	}

	freeHandle(ga5, handleId);

#if _DEBUG
	validateBlockFragmentCounts(ga5, blockIdx);
#endif
}

/**
 * Free a heap entry directly by looking up its handle.
 * Used for internal frees of discardable allocations: pressure eviction
 * and defragmentation drops. Per the flag contract (EVE_GpuAlloc5.h),
 * callers must gate on GA_GC_FLAG / GA_LOW_FLAG; unflagged content is
 * never discarded by the allocator, only relocated.
 */
static void freeByEntry(EVE_GpuAlloc5 *ga5, uint16_t entryIdx)
{
	assert(entryIdx < EVE_GA5_ENTRIES_MAX);
	assert(ga5->HeapEntries[entryIdx].HandleIdx < EVE_GA5_HANDLES_MAX);

	uint16_t handleId = ga5->HeapEntries[entryIdx].HandleIdx;
	assert(ga5->HandleEntries[handleId].Valid);
	assert(ga5->HandleEntries[handleId].Idx == entryIdx);

	freeByHandleId(ga5, handleId);
}

/*
 * ============================================================
 * L8.5: Epoch Scope Tracking & Pressure Eviction
 * ============================================================
 * Every render-target DL segment is a scope. Epoch IDs are assigned at scope
 * open (monotonic in open order) and resolved to a close sync value at scope
 * close (close syncs are monotonic in placement order). A live heap entry's
 * LastUsedFrame holds the epoch of the latest-retiring scope that referenced
 * it; an entry is eviction-eligible only once that epoch is closed AND its
 * sync has been completed by the GPU (CoSyncRead).
 *
 * Scopes nest strictly (LIFO stash order), which gives two key properties:
 *   - Among open scopes, the one opened earlier closes later, so the
 *     latest-retiring of two referencing scopes is decidable at Get() time
 *     by keeping the stamp of any still-open scope (it is always outer).
 *   - A nested scope's close sync is always placed before its parent's, so
 *     pinning an entry to an open outer scope covers every inner reference.
 *
 * Deferred-free entries also store a value in LastUsedFrame (their target
 * sync); GA_DEFERRED_FREE_FLAG disambiguates, and such entries can never be
 * re-stamped because their handle has already been invalidated.
 */

/** Epoch that a use right now belongs to: the innermost open scope, or the
 *  next epoch to be minted when no scope is open. The latter protects
 *  out-of-scope allocations (e.g. app-driven preloads) until a full scope
 *  cycle has opened, closed, and retired past them. */
static inline uint32_t currentEpoch(const EVE_GpuAlloc5 *ga5)
{
	return ga5->ScopeDepth ? ga5->ScopeStack[ga5->ScopeDepth - 1] : ga5->EpochCounter;
}

/** True if the epoch is an open scope. Open epochs are exactly the stack
 *  contents (ring slots are only written at scope close). */
static bool epochInStack(const EVE_GpuAlloc5 *ga5, uint32_t epoch)
{
	for (uint8_t i = 0; i < ga5->ScopeDepth; ++i)
	{
		if (ga5->ScopeStack[i] == epoch)
			return true;
	}
	return false;
}

/** Stamp a heap entry as used by the current scope. Keeps the existing stamp
 *  when it belongs to a still-open scope: by LIFO nesting that scope is outer
 *  and retires later, so it dominates the current use. */
static inline void stampEntryUsed(EVE_GpuAlloc5 *ga5, uint16_t entryIdx)
{
	EVE_GA5HeapEntry *entry = &ga5->HeapEntries[entryIdx];
	uint32_t cur = currentEpoch(ga5);
	if (entry->LastUsedFrame != cur && !epochInStack(ga5, entry->LastUsedFrame))
		entry->LastUsedFrame = cur;
}

/** True if the GPU can no longer reference anything stamped with this epoch:
 *  the epoch is closed and its close sync has completed. */
static bool epochRetired(const EVE_GpuAlloc5 *ga5, uint32_t stamp)
{
	uint32_t slot;
	if (GA_SYNC_LE(stamp, ga5->FloorEpoch))
		return true; /* Ancient: at or below the floor */
	if (GA_SYNC_LE(ga5->EpochCounter, stamp))
		return false; /* Future stamp (out-of-scope use): protected until a full cycle passes */
	if (epochInStack(ga5, stamp))
		return false; /* Scope still open */
	slot = stamp & (EVE_GA5_EPOCH_RING - 1);
	if (ga5->EpochRingEpoch[slot] == stamp)
		return GA_SYNC_LE(ga5->EpochRingSync[slot], ga5->CoSyncRead);
	/* Minted epoch missing from the ring: a coprocessor fault prevented
	CloseScope from resolving it. Stay pinned until SyncBarrier recovers. */
	return false;
}

/** Advance the retirement floor over closed epochs whose sync has completed.
 *  The floor stops at the first open or unretired epoch: an open outer
 *  scope correctly blocks it even while younger closed epochs retire (the
 *  ring carries those individually). */
static void advanceFloor(EVE_GpuAlloc5 *ga5)
{
	for (;;)
	{
		uint32_t e = ga5->FloorEpoch + 1;
		uint32_t slot;
		if (e == ga5->EpochCounter)
			break; /* Not minted yet */
		if (epochInStack(ga5, e))
			break; /* Open scope */
		slot = e & (EVE_GA5_EPOCH_RING - 1);
		if (ga5->EpochRingEpoch[slot] != e)
			break; /* Unresolved (coprocessor fault); SyncBarrier recovers */
		if (!GA_SYNC_LE(ga5->EpochRingSync[slot], ga5->CoSyncRead))
			break; /* Close sync not completed yet */
		ga5->FloorEpoch = e;
	}
}

/**
 * Pressure eviction sweep over one block's entry list: free every
 * allocation flagged with @p tierFlag (GA_GC_FLAG or GA_LOW_FLAG) whose
 * epoch stamp has retired. Fixed and already-deferred allocations are
 * never touched. Handles of evicted allocations are invalidated (Seq
 * bump); owners detect this through the standard Get() == GA_INVALID
 * contract and reload on demand.
 *
 * For the VERYLARGE managing block this sweeps the entire contiguous
 * region (its entry list spans every region block). Frees may shrink the
 * region mid-sweep (front blocks released to EMPTY); the iteration stays
 * valid because it only ever resumes at used entries, and shrinking only
 * removes free entries.
 *
 * Returns the number of allocations freed.
 */
static uint32_t evictRetiredInBlock(EVE_GpuAlloc5 *ga5, uint8_t blockIdx, uint16_t tierFlag)
{
	uint32_t freed = 0;
	uint16_t entryIdx = ga5->Blocks[blockIdx].FirstEntry;
	while (entryIdx != EVE_GA5_INVALID_ENTRY)
	{
		EVE_GA5HeapEntry *entry = &ga5->HeapEntries[entryIdx];
		uint16_t nextIdx = entry->Next;
		if (entry->HandleIdx != EVE_GA5_INVALID_ENTRY
		    && (entry->Flags & tierFlag)
		    && !(entry->Flags & (GA_FIXED_FLAG | GA_DEFERRED_FREE_FLAG))
		    && epochRetired(ga5, entry->LastUsedFrame))
		{
			/* Freeing merges adjacent FREE entries, which may consume
			nextIdx if it is free. Skip ahead to the next USED entry
			first; merges never remove used entries. */
			while (nextIdx != EVE_GA5_INVALID_ENTRY
			    && ga5->HeapEntries[nextIdx].HandleIdx == EVE_GA5_INVALID_ENTRY)
				nextIdx = ga5->HeapEntries[nextIdx].Next;
			freeByEntry(ga5, entryIdx);
			++freed;
		}
		entryIdx = nextIdx;
	}
	return freed;
}

/** Global pressure eviction sweep: evictRetiredInBlock across all blocks. */
static uint32_t evictRetired(EVE_GpuAlloc5 *ga5, uint16_t tierFlag)
{
	uint32_t freed = 0;
	for (uint8_t blockIdx = 0; blockIdx < ga5->NbBlocks; ++blockIdx)
	{
		freed += evictRetiredInBlock(ga5, blockIdx, tierFlag);
	}
	return freed;
}

/*
 * ============================================================
 * L9: Defragmentation
 * ============================================================
 * One-allocation-per-tick defrag state machine. Finds fragmented blocks,
 * relocates movable allocations into fresh space, and frees the old location.
 */

/**
 * Copy memory on the GPU. Currently a stub that needs to be hooked up via a callback
 * to perform the actual coprocessor memcpy (e.g., CMD_MEMCPY + sync).
 */
static bool copyMemory(EVE_GpuAlloc5 *ga5, uint32_t dst, uint32_t src, uint32_t size)
{
	/* TODO: Hook up via callback to perform GPU memory copy */
	(void)ga5;
	(void)dst;
	(void)src;
	(void)size;
	/* Fail closed until the copy is hooked up: returning true here would
	let defragmentation "move" an allocation without copying its bytes,
	silently destroying unflagged persistent content (canvases). A false
	return makes updateDefrag release the new slot and skip the entry. */
	return false;
}

/**
 * Tick the defragmentation state machine. Moves at most one allocation per call.
 *
 * If defragmentation is in progress (BlockDefragmenting is set):
 *   - Finds the next movable (non-fixed) allocation in the source block
 *   - Allocates new space via the normal allocation path
 *   - Copies the data and swaps the handle pointers
 *   - Frees the old location
 *   - Returns false (more work to do)
 *
 * If no defragmentation is in progress:
 *   - Scans blocks from the back for fragmented blocks with movable allocations
 *   - Sets BlockDefragmenting and returns false to start on the next tick
 *
 * Returns true when no fragmented blocks remain.
 */
static bool updateDefrag(EVE_GpuAlloc5 *ga5)
{
	if (ga5->BlockDefragmenting != EVE_GA5B_INVALID_IDX)
	{
		/* Defragmentation in progress, find next movable allocation */
		uint8_t sourceBlockIdx = ga5->BlockDefragmenting;

		uint16_t currentEntry = ga5->Blocks[sourceBlockIdx].FirstEntry;
		while (currentEntry != EVE_GA5_INVALID_ENTRY)
		{
			EVE_GA5HeapEntry *entry = &ga5->HeapEntries[currentEntry];

			/* Skip free entries, fixed allocations, and entries already
			queued for scoped free (moving or dropping those would corrupt
			the scoped free list) */
			if (entry->HandleIdx != EVE_GA5_INVALID_ENTRY
			    && !(entry->Flags & (GA_FIXED_FLAG | GA_DEFERRED_FREE_FLAG)))
			{
				/* Discardable content is dropped, not moved: a free is
				cheaper than a GPU copy, and it sidesteps the nested Alloc's
				eviction sweep freeing the very entry being relocated.
				Unretired discardable entries are left for a later tick. */
				if (entry->Flags & (GA_GC_FLAG | GA_LOW_FLAG))
				{
					if (epochRetired(ga5, entry->LastUsedFrame))
					{
						freeByEntry(ga5, currentEntry);
						return false; /* Progress made; continue next tick */
					}
					currentEntry = entry->Next;
					continue;
				}

				uint32_t size = entry->Size;
				uint32_t flags = entry->Flags & GA_FLAGS_PERSIST_MASK;
				uint16_t handleId = entry->HandleIdx;

				/* Attempt to allocate new space (will skip the defragmenting block) */
				EVE_GpuHandle newHandle = EVE_GpuAlloc5_Alloc(ga5, size, flags);

				if (newHandle.Id != GA_HANDLE_INVALID.Id)
				{
					uint32_t oldAddress = entry->Address;
					uint32_t newAddress = EVE_GpuAlloc5_Get(ga5, newHandle);

					if (copyMemory(ga5, newAddress, oldAddress, size))
					{
						/* Swap heap entry indices between old and new handles */
						uint16_t newEntryIdx = ga5->HandleEntries[newHandle.Id].Idx;
						uint16_t oldEntryIdx = currentEntry;

						ga5->HandleEntries[handleId].Idx = newEntryIdx;
						ga5->HandleEntries[newHandle.Id].Idx = oldEntryIdx;

						ga5->HeapEntries[newEntryIdx].HandleIdx = handleId;
						ga5->HeapEntries[oldEntryIdx].HandleIdx = newHandle.Id;

						/* The relocated data inherits the content's usage
						stamp; the Alloc above stamped it as used-now, which
						would wrongly refresh its eviction age. */
						ga5->HeapEntries[newEntryIdx].LastUsedFrame = ga5->HeapEntries[oldEntryIdx].LastUsedFrame;

						/* Free the old location (now accessible via newHandle).
						The queued GPU copy reads the old address, so it counts
						as a use right now: stamp it used-now before the scoped
						free, which then releases it once the next placed close
						sync (FIFO-ordered after the copy) completes. This also
						covers in-flight DLs still sampling the old address. */
						ga5->HeapEntries[oldEntryIdx].LastUsedFrame = currentEpoch(ga5);
						EVE_GpuAlloc5_ScopedFree(ga5, newHandle);

						return false; /* Moved one; continue next tick */
					}
					else
					{
						EVE_GpuAlloc5_Free(ga5, newHandle);
					}
				}

				currentEntry = entry->Next;
				continue;
			}

			currentEntry = entry->Next;
		}

		/* No more movable allocations; defragmentation complete for this block */
		ga5->BlockDefragmenting = EVE_GA5B_INVALID_IDX;
	}

	/* Find a fragmented block to start defragmenting.
	 * Search from the back to prioritize freeing higher-address blocks first. */
	for (int i = ga5->NbBlocks - 1; i >= 0; i--)
	{
		if (ga5->Blocks[i].Bin != EVE_GA5B_EMPTY
		    && ga5->Blocks[i].Bin != EVE_GA5B_VERYLARGE
		    && isBlockFragmented(ga5, i)
		    && ga5->Blocks[i].FragmentsUsed > ga5->Blocks[i].FragmentsFixed)
		{
			ga5->BlockDefragmenting = i;
			return false; /* Start defragmentation next tick */
		}
	}

	return true; /* No fragmented blocks with movable allocations */
}

/*
 * ============================================================
 * L10: Public API
 * ============================================================
 */

/**
 * Initialize the GPU memory allocator.
 *
 * Precondition: ga5->TotalMemorySize and ga5->TotalReserved must be set before calling.
 *
 * Sets up all internal pools (handles, heap entries, tracking entries), creates one
 * heap entry per block covering its full 8MB range, links all blocks into the EMPTY bin,
 * and allocates the reserved area (if any) at the back of memory.
 *
 * The first heap entry (index 0) is always reserved as the default global tracking scope.
 */
bool EVE_GpuAlloc5_Initialize(EVE_GpuAlloc5 *ga5)
{
	int i;

	ga5->AllocFailedCount = 0;

	/* Epoch scope tracking. Epoch 0 is reserved as "ancient"; counting
	starts at 1 so entries allocated before any scope opens carry a future
	stamp and stay protected through the first full scope cycle. */
	ga5->CoSyncRead = GA_SYNC_INVALID;
	ga5->EpochCounter = 1;
	ga5->FloorEpoch = 0;
	ga5->ScopeDepth = 0;
	ga5->ScopeOverflow = 0;
	for (i = 0; i < EVE_GA5_EPOCH_RING; ++i)
	{
		ga5->EpochRingEpoch[i] = 0;
		ga5->EpochRingSync[i] = GA_SYNC_INVALID;
	}

	/* Initialize heap entry pool (linked list of unused entries) */
	for (i = 0; i < EVE_GA5_ENTRIES_MAX; ++i)
	{
		ga5->HeapEntries[i].Next = i + 1;
		ga5->HeapEntries[i].HandleIdx = EVE_GA5_INVALID_ENTRY;
		ga5->HeapEntries[i].Flags = 0; /* TODO: Clear flags when making free areas instead */
	}
	ga5->HeapEntries[EVE_GA5_ENTRIES_MAX - 1].Next = EVE_GA5_INVALID_ENTRY;
	ga5->FirstUnusedEntry = 0;
	ga5->LastUnusedEntry = EVE_GA5_ENTRIES_MAX - 1;

	/* Initialize handle pool (linked list of free handles) */
	for (i = 0; i < EVE_GA5_HANDLES_MAX; ++i)
	{
		ga5->HandleEntries[i].Idx = i + 1;
		ga5->HandleEntries[i].Valid = 0;
		ga5->HandleEntries[i].Seq = 1; /* Never allow 0 as a valid sequence number */
	}
	ga5->HandleEntries[EVE_GA5_HANDLES_MAX - 1].Idx = EVE_GA5_INVALID_ENTRY;
	ga5->FirstFreeHandle = 0;
	ga5->LastFreeHandle = EVE_GA5_HANDLES_MAX - 1;

	/* Reserve heap entry 0 as the default global tracking scope */
	uint16_t defaultTrackingEntry = allocHeapEntry(ga5);
	if (defaultTrackingEntry != 0)
	{
		eve_printf_debug("Heap entries not initialized correctly");
		return false;
	}

	/* Initialize the scoped free list */
	ga5->FirstScopedFreeTracking = EVE_GA5_INVALID_ENTRY;
	ga5->LastScopedFreeTracking = EVE_GA5_INVALID_ENTRY;
	ga5->ScopedSweepSync = GA_SYNC_INVALID;
	ga5->ScopedSweepDirty = false;

	/* Initialize blocks by dividing memory into 8MB blocks */
	int nbBlocks = ga5->TotalMemorySize / EVE_GA5_BLOCK_SIZE;
	ga5->NbBlocks = nbBlocks;
	for (i = 0; i < EVE_GA5_BLOCKS_MAX; ++i)
	{
		ga5->Blocks[i].Bin = EVE_GA5B_EMPTY;
		ga5->Blocks[i].Prev = i - 1;
		ga5->Blocks[i].Next = i + 1;

		ga5->Blocks[i].SpaceUsed = 0;
		ga5->Blocks[i].FragmentsUsed = 0;
		ga5->Blocks[i].FragmentsFixed = 0;
		ga5->Blocks[i].FragmentsPadding = 0;

		if (i < nbBlocks)
		{
			ga5->Blocks[i].FragmentsFree = 1; /* Starts as one big free fragment */
			ga5->Blocks[i].FirstEntry = allocHeapEntry(ga5);
			ga5->Blocks[i].LastEntry = ga5->Blocks[i].FirstEntry;
			ga5->Blocks[i].FirstFreeEntry = ga5->Blocks[i].FirstEntry;
			if (ga5->Blocks[i].FirstEntry == EVE_GA5_INVALID_ENTRY)
			{
				eve_printf_debug("Invalid configuration, not enough heap entries");
				return false;
			}
			/* Configure the block's initial heap entry to span the full block */
			EVE_GA5HeapEntry *heapEntry = &ga5->HeapEntries[ga5->Blocks[i].FirstEntry];
			heapEntry->Prev = EVE_GA5_INVALID_ENTRY;
			heapEntry->Next = EVE_GA5_INVALID_ENTRY;
			heapEntry->NextFree = EVE_GA5_INVALID_ENTRY;
			heapEntry->HandleIdx = EVE_GA5_INVALID_ENTRY; /* Free area */
			heapEntry->Address = i * EVE_GA5_BLOCK_SIZE;
			heapEntry->Size = EVE_GA5_BLOCK_SIZE;
			heapEntry->Flags = GA_NO_FLAGS;
		}
		else
		{
			ga5->Blocks[i].FragmentsFree = 0;
			ga5->Blocks[i].FirstEntry = EVE_GA5_INVALID_ENTRY;
			ga5->Blocks[i].LastEntry = EVE_GA5_INVALID_ENTRY;
			ga5->Blocks[i].FirstFreeEntry = EVE_GA5_INVALID_ENTRY;
		}
	}

	/* Initialize bin head pointers */
	for (i = 0; i < EVE_GA5B_STATE_NB; ++i)
	{
		ga5->FirstBlockByBin[i] = EVE_GA5B_INVALID_IDX;
	}
	ga5->FirstBlockByBin[0] = 0; /* Link all blocks into the EMPTY bin */
	ga5->Blocks[0].Prev = EVE_GA5B_INVALID_IDX;
	ga5->Blocks[nbBlocks - 1].Next = EVE_GA5B_INVALID_IDX;

	ga5->BlockDefragmenting = EVE_GA5B_INVALID_IDX;
	ga5->BlockMerging = EVE_GA5B_INVALID_IDX;

	/* Initialize tracking entry pool */
	for (i = 0; i < EVE_GA5_TRACKING_MAX; ++i)
	{
		ga5->TrackingEntries[i].Next = i + 1;
	}
	ga5->TrackingEntries[EVE_GA5_TRACKING_MAX - 1].Next = EVE_GA5_INVALID_ENTRY;
	ga5->FirstFreeTracking = 0;
	ga5->LastFreeTracking = EVE_GA5_TRACKING_MAX - 1;
	ga5->CurrentTrackingHeapEntry = 0; /* Default tracking scope is entry 0 */

	/* Allocate the reserved area as a single fixed VERYLARGE allocation at the back */
	if (ga5->TotalReserved > 0)
	{
		uint32_t reservedFlags = GA_VERYLARGE_FLAG | GA_TOP_FLAG | GA_FIXED_FLAG;
		EVE_GpuHandle reservedHandle = EVE_GpuAlloc5_Alloc(ga5, ga5->TotalReserved, reservedFlags);

		if (reservedHandle.Id == GA_HANDLE_INVALID.Id)
		{
			eve_printf_debug("Failed to allocate reserved area");
			return false;
		}
	}

	return true;
}

/**
 * One pass of the block allocation cascade: blocks already assigned to the
 * bin, then a freshly assigned block, then any block scanned from the back
 * (wrong-bin fallback, which also covers bins that could not get a block at
 * all). Returns the heap entry index, or EVE_GA5_INVALID_ENTRY.
 */
static uint16_t allocCascade(EVE_GpuAlloc5 *ga5, uint32_t size, uint32_t alignment, uint8_t bin,
    bool allocateFromBack, bool fixed, uint32_t *flags, uint8_t *outBlockIdx)
{
	/* Find or allocate an appropriate block */
	uint8_t blockIdx = findOrAllocBlock(ga5, bin);
	uint16_t heapEntryIdx = EVE_GA5_INVALID_ENTRY;

	if (blockIdx != EVE_GA5B_INVALID_IDX)
	{
		heapEntryIdx = allocateFromBlock(ga5, blockIdx, size, alignment, allocateFromBack, fixed);

		/* Try remaining blocks in the bin */
		while (heapEntryIdx == EVE_GA5_INVALID_ENTRY)
		{
			blockIdx = ga5->Blocks[blockIdx].Next;
			if (blockIdx == EVE_GA5B_INVALID_IDX)
				break;
			heapEntryIdx = allocateFromBlock(ga5, blockIdx, size, alignment, allocateFromBack, fixed);
		}
	}

	/* Try allocating one or more new blocks. For non-VL bins the loop runs at most
	 * once: a non-VL block is single-block-managed, so if a fresh full-block free
	 * entry can't satisfy the request, nothing more here will. For VERYLARGE the
	 * loop keeps grabbing EMPTY blocks (each allocBlock(VL) expands the managing
	 * block's contiguous heap by one block via insertBlockSecondExpandFirst) until
	 * allocateFromBlock succeeds on the grown region. Without this loop, a multi-
	 * block VL request from a clean state (free 32 MB then alloc 32 MB) needs the
	 * eviction tiers in the outer loop to retry the cascade, which only fires when
	 * there's something retired to evict. Fresh in-scope state has nothing, so
	 * the request fails outright.
	 *
	 * Bounded by the request size: at most ceil(size / BLOCK_SIZE) iterations,
	 * the minimum block count any allocation of `size` could possibly need. Caps
	 * the loop so a stuck allocateFromBlock (e.g. alignment that can't be met in
	 * the grown region) can't consume the rest of the EMPTY pool, and matches the
	 * intuition that an N-byte alloc shouldn't ever grab more than N bytes worth
	 * of fresh blocks. In the success path the loop exits early on allocateFromBlock
	 * succeeding, so the cap is only an upper bound, not a typical iteration count. */
	uint32_t maxNewBlocks = (size + EVE_GA5_BLOCK_SIZE - 1) / EVE_GA5_BLOCK_SIZE;
	uint32_t newBlocks = 0;
	while (heapEntryIdx == EVE_GA5_INVALID_ENTRY && newBlocks < maxNewBlocks)
	{
		blockIdx = allocBlock(ga5, bin);
		if (blockIdx == EVE_GA5B_INVALID_IDX)
			break;
		++newBlocks;
		heapEntryIdx = allocateFromBlock(ga5, blockIdx, size, alignment, allocateFromBack, fixed);
		if (bin != EVE_GA5B_VERYLARGE)
			break;
	}

	/* If the VL grow loop above grabbed blocks but couldn't satisfy the request
	 * (the only realistic case is allocBlock returning INVALID mid-loop because
	 * a non-VL non-EMPTY block blocks contiguous growth from the back), the just-
	 * grabbed blocks are sitting in VL as one big free front entry, locked out
	 * of every other bin. Release them back to EMPTY so the wrong-bin fallback
	 * below (and any subsequent non-VL allocation) can use them. Safe no-op
	 * when nothing was grabbed or the loop succeeded. */
	if (heapEntryIdx == EVE_GA5_INVALID_ENTRY && newBlocks > 0 && bin == EVE_GA5B_VERYLARGE)
	{
		shrinkVeryLargeFront(ga5);
	}

	/* Last resort: try any block from the back (wrong-bin fallback) */
	if (heapEntryIdx == EVE_GA5_INVALID_ENTRY)
	{
		for (int i = ga5->NbBlocks - 1; i >= 0; i--)
		{
			blockIdx = (uint8_t)i;
			heapEntryIdx = allocateFromBlock(ga5, blockIdx, size, alignment, allocateFromBack, fixed);
			if (heapEntryIdx != EVE_GA5_INVALID_ENTRY)
			{
				*flags |= GA_WRONGBIN_FLAG;
				break;
			}
		}
	}

	*outBlockIdx = blockIdx;
	return heapEntryIdx;
}

/**
 * Allocate GPU memory.
 *
 * The allocation is placed into a bin based on size (SMALL <64KB, MEDIUM <256KB,
 * LARGE <1MB, VERYLARGE >=1MB) unless GA_VERYLARGE_FLAG is explicitly set.
 *
 * Allocation strategy:
 *   1. Allocate a handle
 *   2. Find or allocate a block in the appropriate bin
 *   3. Try to allocate from existing blocks in the bin
 *   4. If all full, allocate a new block
 *   5. If still no space, fall back to any block with space (flagged GA_WRONGBIN_FLAG)
 *   6. If still no space, evict retired GC-flagged (then LOW-flagged)
 *      allocations and retry the cascade. VERYLARGE requests evict within
 *      the contiguous region first (both tiers) before the global sweeps,
 *      so a blocked or full region self-serves without dumping the
 *      reloadable working set elsewhere in memory
 *
 * GA_TOP_FLAG or implicitly-VERYLARGE allocations are placed at the back of blocks.
 * Alignment is encoded in the flags via GA_ALIGN_* constants.
 *
 * Returns an invalid handle (Id == EVE_GA5_HANDLES_MAX) on failure.
 */
EVE_GpuHandle EVE_GpuAlloc5_Alloc(EVE_GpuAlloc5 *ga5, uint32_t size, uint32_t flags)
{
	uint32_t alignment = GA_ALIGNMENT_FROM_FLAGS(flags);

	uint8_t bin = (flags & GA_VERYLARGE_FLAG) ? EVE_GA5B_VERYLARGE : determineBin(size);

	/* Allocate from the back if explicitly top or implicitly very large from size */
	bool allocateFromBack = (flags & GA_TOP_FLAG) || (!(flags & GA_VERYLARGE_FLAG) && (bin == EVE_GA5B_VERYLARGE));
	bool fixed = (flags & GA_FIXED_FLAG) != 0;

	uint16_t handleId = EVE_GA5_INVALID_ENTRY;
	uint16_t heapEntryIdx = EVE_GA5_INVALID_ENTRY;
	uint8_t blockIdx = EVE_GA5B_INVALID_IDX;

	/* Pressure eviction ladder: when the cascade (or the handle pool) comes
	up empty, discard retired reloadable allocations and retry. GC-flagged
	tier first (declared cheap to reload), LOW-flagged tier as last resort.
	VERYLARGE requests get two region-scoped tiers ahead of the global
	ones: free retired GC/LOW allocations inside the contiguous region
	first, which both opens in-region holes for the back-fit and lets the
	region shrink and regrow over freed front blocks, without dumping the
	reloadable working set in every other block. Anything pinned by an open
	scope or an in-flight sync is never touched; for a stronger attempt the
	caller may drain the pipeline (advancing the completed sync via
	UpdateFree) and retry. */
	int evictTier = 0;
	for (;;)
	{
		if (handleId == EVE_GA5_INVALID_ENTRY)
			handleId = allocHandle(ga5);
		if (handleId != EVE_GA5_INVALID_ENTRY)
		{
			heapEntryIdx = allocCascade(ga5, size, alignment, bin, allocateFromBack, fixed, &flags, &blockIdx);
			if (heapEntryIdx != EVE_GA5_INVALID_ENTRY)
				break;
		}
		if (evictTier == 0)
		{
			evictTier = 1;
			if (bin == EVE_GA5B_VERYLARGE)
			{
				/* Re-fetch per tier: region sweeps can shrink the region
				and move the managing block */
				uint8_t vlBlock = ga5->FirstBlockByBin[EVE_GA5B_VERYLARGE];
				if (vlBlock != EVE_GA5B_INVALID_IDX
				    && evictRetiredInBlock(ga5, vlBlock, GA_GC_FLAG))
					continue;
			}
		}
		if (evictTier == 1)
		{
			evictTier = 2;
			if (bin == EVE_GA5B_VERYLARGE)
			{
				uint8_t vlBlock = ga5->FirstBlockByBin[EVE_GA5B_VERYLARGE];
				if (vlBlock != EVE_GA5B_INVALID_IDX
				    && evictRetiredInBlock(ga5, vlBlock, GA_LOW_FLAG))
					continue;
			}
		}
		if (evictTier == 2)
		{
			evictTier = 3;
			if (evictRetired(ga5, GA_GC_FLAG))
				continue;
		}
		if (evictTier == 3)
		{
			evictTier = 4;
			if (evictRetired(ga5, GA_LOW_FLAG))
				continue;
		}
		break;
	}

	if (heapEntryIdx == EVE_GA5_INVALID_ENTRY)
	{
		/* (An empty block may linger from a failed bin allocation; this is benign) */
		if (handleId != EVE_GA5_INVALID_ENTRY)
			freeHandle(ga5, handleId);
		++ga5->AllocFailedCount;
		{
			EVE_GpuHandle invalid = GA_HANDLE_INIT;
			return invalid;
		}
	}

	/* Link handle to heap entry */
	ga5->HandleEntries[handleId].Idx = heapEntryIdx;
	ga5->HeapEntries[heapEntryIdx].HandleIdx = handleId;

	/* Usage stamp: fresh allocations belong to the current scope (or the
	next epoch when none is open, protecting preloads until first use) */
	ga5->HeapEntries[heapEntryIdx].LastUsedFrame = currentEpoch(ga5);

	/* Set flags (mask out internal-only flags) */
	assert(!(ga5->HeapEntries[heapEntryIdx].Flags & GA_PADDING_FLAG));
	assert(!(flags & GA_PADDING_FLAG));
	ga5->HeapEntries[heapEntryIdx].Flags = (uint16_t)flags & GA_FLAGS_PERSIST_MASK;

	/* Verify alignment was actually achieved */
	assert((ga5->HeapEntries[heapEntryIdx].Address & (alignment - 1)) == 0);

#if _DEBUG
	validateBlockFragmentCounts(ga5, blockIdx);
#endif

	{
		EVE_GpuHandle result = { handleId, ga5->HandleEntries[handleId].Seq };
		return result;
	}
}

/**
 * Allocate GPU memory with explicit alignment.
 * Converts the alignment value to the corresponding GA_ALIGN_* flag and delegates to Alloc.
 */
EVE_GpuHandle EVE_GpuAlloc5_AlignedAlloc(EVE_GpuAlloc5 *ga5, uint32_t size, uint32_t flags, uint32_t alignment)
{
	uint32_t alignmentFlags;
	switch (alignment)
	{
	case 4:
		alignmentFlags = GA_ALIGN_4;
		break;
	case 8:
		alignmentFlags = GA_ALIGN_8;
		break;
	case 16:
		alignmentFlags = GA_ALIGN_16;
		break;
	case 32:
		alignmentFlags = GA_ALIGN_32;
		break;
	case 64:
		alignmentFlags = GA_ALIGN_64;
		break;
	case 128:
		alignmentFlags = GA_ALIGN_128;
		break;
	case 256:
		alignmentFlags = GA_ALIGN_256;
		break;
	case 512:
		alignmentFlags = GA_ALIGN_512;
		break;
	case 1024:
		alignmentFlags = GA_ALIGN_1024;
		break;
	case 2048:
		alignmentFlags = GA_ALIGN_2048;
		break;
	case 4096:
		alignmentFlags = GA_ALIGN_4096;
		break;
	case 8192:
		alignmentFlags = GA_ALIGN_8192;
		break;
	case 16384:
		alignmentFlags = GA_ALIGN_16384;
		break;
	case 32768:
		alignmentFlags = GA_ALIGN_32768;
		break;
	case 65536:
		alignmentFlags = GA_ALIGN_65536;
		break;
	case 131072:
		alignmentFlags = GA_ALIGN_131072;
		break;
	default:
		alignmentFlags = GA_ALIGN_4;
		break;
	}

	uint32_t combinedFlags = (flags & ~(GA_ALIGN_FLAG_MASK << GA_ALIGN_FLAG_OFFSET)) | alignmentFlags;

	return EVE_GpuAlloc5_Alloc(ga5, size, combinedFlags);
}

/** Free a GPU memory allocation. Validates the handle before freeing. */
void EVE_GpuAlloc5_Free(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle)
{
	if (!validateHandle(ga5, handle))
		return;

	freeByHandleId(ga5, handle.Id);
}

/**
 * Get the RAM_G address for a handle. Returns GA_INVALID if the handle is invalid.
 */
uint32_t EVE_GpuAlloc5_Get(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle)
{
	if (!validateHandle(ga5, handle))
	{
		return GA_INVALID;
	}

	uint16_t heapEntryIdx = ga5->HandleEntries[handle.Id].Idx;

	/* Usage stamp: every use resolves the address through Get, so this is a
	complete usage record for epoch-based pressure eviction */
	stampEntryUsed(ga5, heapEntryIdx);

	return ga5->HeapEntries[heapEntryIdx].Address;
}

/** Get total used GPU RAM (sum of SpaceUsed across all blocks). */
uint32_t EVE_GpuAlloc5_GetTotalUsed(EVE_GpuAlloc5 *ga5)
{
	uint32_t totalUsed = 0;

	for (int i = 0; i < ga5->NbBlocks; i++)
	{
		totalUsed += ga5->Blocks[i].SpaceUsed;
	}

	return totalUsed;
}

/** Get total GPU RAM (NbBlocks * BlockSize). */
uint32_t EVE_GpuAlloc5_GetTotal(EVE_GpuAlloc5 *ga5)
{
	return ga5->NbBlocks * EVE_GA5_BLOCK_SIZE;
}

/**
 * Truncate (shrink) an existing allocation. The freed space is either absorbed
 * by the next free entry (if adjacent) or split off as a new free entry.
 * Returns false if the handle is invalid or the new size is not smaller.
 */
bool EVE_GpuAlloc5_Truncate(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle, uint32_t newSize)
{
	if (!validateHandle(ga5, handle))
		return false;

	uint16_t heapEntryIdx = ga5->HandleEntries[handle.Id].Idx;
	EVE_GA5HeapEntry *entry = &ga5->HeapEntries[heapEntryIdx];

	/* Truncation counts as a use */
	stampEntryUsed(ga5, heapEntryIdx);

	if (newSize >= entry->Size || newSize == 0)
		return false;

	uint8_t blockIdx = entry->Address / EVE_GA5_BLOCK_SIZE;
	if (ga5->Blocks[blockIdx].Bin == EVE_GA5B_VERYLARGE)
	{
		blockIdx = ga5->FirstBlockByBin[EVE_GA5B_VERYLARGE];
	}

	uint32_t freedSize = entry->Size - newSize;

	/* Try to extend the next free entry backward (avoids allocating a new heap entry) */
	if (entry->Next != EVE_GA5_INVALID_ENTRY)
	{
		uint16_t nextEntryIdx = entry->Next;
		EVE_GA5HeapEntry *nextEntry = &ga5->HeapEntries[nextEntryIdx];

		if (nextEntry->HandleIdx == EVE_GA5_INVALID_ENTRY && nextEntry->Address == entry->Address + entry->Size)
		{
			nextEntry->Address = entry->Address + newSize;
			nextEntry->Size += freedSize;
			entry->Size = newSize;

			ga5->Blocks[blockIdx].SpaceUsed -= freedSize;

			return true;
		}
	}

	/* No adjacent free space, split off a new free entry */
	uint16_t newFreeEntryIdx = splitHeapEntry(ga5, blockIdx, heapEntryIdx, newSize);
	if (newFreeEntryIdx == EVE_GA5_INVALID_ENTRY)
		return false;

	ga5->Blocks[blockIdx].SpaceUsed -= freedSize;

	return true;
}

bool EVE_GpuAlloc5_UpdateFlags(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle, uint32_t mask, uint32_t flags)
{
	/* Only the user-mutable eviction-tier bits are touchable post-hoc.
	 * Allocator-internal flags (USED/WRONGBIN/PADDING/DEFERRED_FREE) and
	 * allocation-time hints (TOP/VERYLARGE/alignment) would corrupt the
	 * allocator's bookkeeping if mutated here, so any out-of-set bits are
	 * silently dropped from the mask. */
	const uint32_t allowed = GA_GC_FLAG | GA_LOW_FLAG | GA_FIXED_FLAG;
	mask &= allowed;

	if (!validateHandle(ga5, handle))
		return false;

	uint16_t heapEntryIdx = ga5->HandleEntries[handle.Id].Idx;
	EVE_GA5HeapEntry *entry = &ga5->HeapEntries[heapEntryIdx];

	entry->Flags = (entry->Flags & ~mask) | (flags & mask);
	return true;
}

/** Print allocator status for debugging. */
void EVE_GpuAlloc5_Print(EVE_GpuAlloc5 *ga5)
{
	eve_printf_debug("=== GPU Allocator Status ===\n");
	eve_printf_debug("Total Memory: %u bytes (%u MB)\n",
	    EVE_GpuAlloc5_GetTotal(ga5),
	    EVE_GpuAlloc5_GetTotal(ga5) / (1024 * 1024));
	eve_printf_debug("Total Used: %u bytes (%u MB)\n",
	    EVE_GpuAlloc5_GetTotalUsed(ga5),
	    EVE_GpuAlloc5_GetTotalUsed(ga5) / (1024 * 1024));
	eve_printf_debug("Total Reserved: %u bytes\n", ga5->TotalReserved);
	eve_printf_debug("Number of Blocks: %u\n", ga5->NbBlocks);

	eve_printf_debug("\n=== Bin Statistics ===\n");
	const char *binNames[] = { "EMPTY", "SMALL", "MEDIUM", "LARGE", "VERYLARGE" };
	for (int bin = 0; bin < EVE_GA5B_STATE_NB; bin++)
	{
		int blockCount = 0;
		uint8_t blockIdx = ga5->FirstBlockByBin[bin];
		while (blockIdx != EVE_GA5B_INVALID_IDX)
		{
			blockCount++;
			blockIdx = ga5->Blocks[blockIdx].Next;
		}
		eve_printf_debug("%s: %d blocks\n", binNames[bin], blockCount);
	}

	eve_printf_debug("\n=== Block Details ===\n");
	for (int i = 0; i < ga5->NbBlocks; i++)
	{
		const EVE_GA5BlockState *block = &ga5->Blocks[i];
		eve_printf_debug("Block %d: Bin=%s, Used=%u bytes, Fragments(Used=%u, Free=%u)\n",
		    i, binNames[block->Bin], block->SpaceUsed,
		    block->FragmentsUsed, block->FragmentsFree);
	}

	/* Count used handles */
	uint16_t usedHandles = 0;
	for (int i = 0; i < EVE_GA5_HANDLES_MAX; i++)
	{
		if (ga5->HandleEntries[i].Valid)
		{
			usedHandles++;
		}
	}
	eve_printf_debug("\n=== Resource Usage ===\n");
	eve_printf_debug("Handles: %u/%u used\n", usedHandles, EVE_GA5_HANDLES_MAX);

	/* Count used heap entries */
	uint16_t totalFreeEntries = 0;
	uint16_t currentEntry = ga5->FirstUnusedEntry;
	while (currentEntry != EVE_GA5_INVALID_ENTRY)
	{
		totalFreeEntries++;
		currentEntry = ga5->HeapEntries[currentEntry].Next;
	}
	eve_printf_debug("Heap Entries: %u/%u used\n", EVE_GA5_ENTRIES_MAX - totalFreeEntries, EVE_GA5_ENTRIES_MAX);

	/* Count used tracking entries */
	uint16_t totalFreeTracking = 0;
	uint16_t currentTracking = ga5->FirstFreeTracking;
	while (currentTracking != EVE_GA5_INVALID_ENTRY)
	{
		totalFreeTracking++;
		currentTracking = ga5->TrackingEntries[currentTracking].Next;
	}
	eve_printf_debug("Tracking Entries: %u/%u used\n", EVE_GA5_TRACKING_MAX - totalFreeTracking, EVE_GA5_TRACKING_MAX);

	eve_printf_debug("===========================\n");
}

/**
 * Advance the completed sync and release retired scoped frees.
 *
 * This function is typically called from the coprocessor wait callback to
 * incrementally free memory as the GPU completes work.
 */
void EVE_GpuAlloc5_UpdateFree(EVE_GpuAlloc5 *ga5, uint32_t currentSync)
{
	/* Cache the completed sync; epoch retirement and pressure eviction
	compare against it */
	if (GA_SYNC_LE(ga5->CoSyncRead, currentSync))
		ga5->CoSyncRead = currentSync;

	/* Retire epochs whose close sync has now completed */
	advanceFloor(ga5);

	/* Scoped frees: release entries whose referencing scope has retired.
	These are unordered relative to sync values (an epoch resolves to its
	sync only at scope close), so the whole list is walked, bounded by the
	number of outstanding scoped frees. Retirement state only changes when
	the completed sync advances or an epoch resolves (ScopedSweepDirty, set
	by CloseScope and SyncBarrier), so the sweep is gated on those: idle-loop
	UpdateFree polling costs two compares, not a rescan. */
	if (ga5->FirstScopedFreeTracking != EVE_GA5_INVALID_ENTRY
	    && (ga5->ScopedSweepDirty || ga5->ScopedSweepSync != ga5->CoSyncRead))
	{
		ga5->ScopedSweepDirty = false;
		ga5->ScopedSweepSync = ga5->CoSyncRead;
		uint16_t prevIdx = EVE_GA5_INVALID_ENTRY;
		uint16_t curIdx = ga5->FirstScopedFreeTracking;
		while (curIdx != EVE_GA5_INVALID_ENTRY)
		{
			uint16_t nextIdx = ga5->TrackingEntries[curIdx].Next;
			EVE_GA5HeapEntry *entry = &ga5->HeapEntries[ga5->TrackingEntries[curIdx].EntryIdx];

			/* Sanity: entry may have been freed elsewhere */
			bool stale = !(entry->Flags & GA_DEFERRED_FREE_FLAG);
			if (stale || epochRetired(ga5, entry->LastUsedFrame))
			{
				if (!stale)
				{
					entry->Flags &= ~GA_DEFERRED_FREE_FLAG;
					freeByHandleId(ga5, entry->HandleIdx);
				}
				if (prevIdx == EVE_GA5_INVALID_ENTRY)
					ga5->FirstScopedFreeTracking = nextIdx;
				else
					ga5->TrackingEntries[prevIdx].Next = nextIdx;
				if (nextIdx == EVE_GA5_INVALID_ENTRY)
					ga5->LastScopedFreeTracking = prevIdx;
				freeTrackingEntry(ga5, curIdx);
			}
			else
			{
				prevIdx = curIdx;
			}
			curIdx = nextIdx;
		}
	}
}

/*
 * ============================================================
 * Scoped Free (Epoch-Gated Deferred Free)
 * ============================================================
 * Frees an allocation without a sync value: the entry's epoch stamp
 * (maintained by Get) records the latest-retiring scope that referenced
 * it, and the release follows that scope's retirement. Correct under
 * stashed/nested render targets, where the next placed sync does not
 * cover references issued by an outer stashed scope.
 */

/**
 * Scope-aware free: release once the latest-retiring scope that referenced
 * the entry has retired. The entry's epoch stamp IS the release point
 * (Get's keep-open-outer rule maintained it across any stash depth), so no
 * sync value is needed at the call site. See header doc.
 */
bool EVE_GpuAlloc5_ScopedFree(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle)
{
	if (!validateHandle(ga5, handle))
		return false;

	EVE_GA5HandleEntry *handleEntry = &ga5->HandleEntries[handle.Id];
	uint16_t heapEntryIdx = handleEntry->Idx;
	EVE_GA5HeapEntry *entry = &ga5->HeapEntries[heapEntryIdx];

	/* Fast path: nothing in flight references it */
	if (epochRetired(ga5, entry->LastUsedFrame))
	{
		freeByHandleId(ga5, handle.Id);
		return true;
	}

	/* Invalidate the user's handle immediately */
	do
	{
		++handleEntry->Seq;
	} while (handleEntry->Seq == 0);

	/* Should not already be marked for scoped free */
	if (entry->Flags & GA_DEFERRED_FREE_FLAG)
		return false;

	uint16_t trackingIdx = allocTrackingEntry(ga5);
	if (trackingIdx == EVE_GA5_INVALID_ENTRY)
	{
		/* No tracking entries available; fall back to immediate free
		(last-resort safety; the tracking pool outsizes realistic loads) */
		freeByHandleId(ga5, handle.Id);
		return true;
	}

	/* LastUsedFrame is deliberately left untouched: it holds the epoch of
	the latest-retiring referencing scope, which gates the release */
	entry->Flags |= GA_DEFERRED_FREE_FLAG;

	ga5->TrackingEntries[trackingIdx].EntryIdx = heapEntryIdx;
	ga5->TrackingEntries[trackingIdx].Next = EVE_GA5_INVALID_ENTRY;

	if (ga5->LastScopedFreeTracking == EVE_GA5_INVALID_ENTRY)
	{
		ga5->FirstScopedFreeTracking = trackingIdx;
	}
	else
	{
		ga5->TrackingEntries[ga5->LastScopedFreeTracking].Next = trackingIdx;
	}
	ga5->LastScopedFreeTracking = trackingIdx;

	return true;
}

/*
 * ============================================================
 * Epoch Scopes (Public API)
 * ============================================================
 * See the L8.5 section above for the mechanism. Callers bracket every
 * render-target DL segment with OpenScope/CloseScope; the sync passed to
 * CloseScope must be placed after the segment's swap (and graphics finish)
 * so its completion implies the render engine is done sampling.
 */

void EVE_GpuAlloc5_OpenScope(EVE_GpuAlloc5 *ga5)
{
	uint32_t epoch;

	if (ga5->ScopeDepth >= EVE_GA5_SCOPE_DEPTH_MAX)
	{
		/* Stack saturated: merge into the innermost open scope */
		++ga5->ScopeOverflow;
		return;
	}

	if ((uint32_t)(ga5->EpochCounter - ga5->FloorEpoch) > EVE_GA5_EPOCH_RING)
	{
		/* Epoch window outran the ring: minting a new epoch would overwrite
		an unretired ring slot at close. Merge into the enclosing scope
		instead, reopening the most recent epoch when none is open. Merging
		only coarsens pinning (entries retire with the merged scope), it
		never weakens it. */
		epoch = ga5->ScopeDepth ? ga5->ScopeStack[ga5->ScopeDepth - 1] : (ga5->EpochCounter - 1);
	}
	else
	{
		epoch = ga5->EpochCounter++;
	}

	ga5->ScopeStack[ga5->ScopeDepth++] = epoch;
}

void EVE_GpuAlloc5_CloseScope(EVE_GpuAlloc5 *ga5, uint32_t syncValue)
{
	uint32_t epoch;
	uint32_t slot;

	if (ga5->ScopeOverflow)
	{
		/* Closing a scope that was merged into the stack top */
		--ga5->ScopeOverflow;
		return;
	}

	if (!ga5->ScopeDepth)
	{
		assert(false); /* Unbalanced CloseScope */
		return;
	}

	epoch = ga5->ScopeStack[--ga5->ScopeDepth];

	/* Merged scopes push duplicate epochs; resolve only on the last pop */
	if (epochInStack(ga5, epoch))
		return;

	/* An invalid sync occurs when the coprocessor faulted while placing the
	marker. Resolving with it would unpin in-flight work; leave the epoch
	unresolved (pinned) instead. SyncBarrier resolves it during fault
	recovery. */
	if (syncValue == GA_SYNC_INVALID)
		return;

	slot = epoch & (EVE_GA5_EPOCH_RING - 1);
	/* The mint window in OpenScope guarantees the previous occupant retired */
	assert(ga5->EpochRingEpoch[slot] == epoch
	    || GA_SYNC_LE(ga5->EpochRingEpoch[slot], ga5->FloorEpoch));
	ga5->EpochRingEpoch[slot] = epoch;
	ga5->EpochRingSync[slot] = syncValue;

	/* Scoped frees stamped with this epoch may now be releasable */
	ga5->ScopedSweepDirty = true;

	advanceFloor(ga5);
}

void EVE_GpuAlloc5_SyncBarrier(EVE_GpuAlloc5 *ga5)
{
	/* Caller-declared: the GPU has fully completed all queued work (see
	header doc; only valid after a full drain or a coprocessor reset).
	Find the highest placed sync value the allocator knows about: all
	resolved epochs in the ring window. */
	uint32_t maxSync = ga5->CoSyncRead;

	for (uint32_t e = ga5->FloorEpoch + 1; e != ga5->EpochCounter; ++e)
	{
		uint32_t slot = e & (EVE_GA5_EPOCH_RING - 1);
		if (ga5->EpochRingEpoch[slot] == e && !epochInStack(ga5, e)
		    && GA_SYNC_LE(maxSync, ga5->EpochRingSync[slot]))
			maxSync = ga5->EpochRingSync[slot];
	}

	/* Resolve epochs left unresolved by a faulted CloseScope (the marker
	never placed). The barrier guarantees nothing referencing them is in
	flight anymore, so the highest known sync is a safe resolution. Without
	this the floor would stay wedged below them permanently. */
	for (uint32_t e = ga5->FloorEpoch + 1; e != ga5->EpochCounter; ++e)
	{
		uint32_t slot = e & (EVE_GA5_EPOCH_RING - 1);
		if (ga5->EpochRingEpoch[slot] != e && !epochInStack(ga5, e))
		{
			ga5->EpochRingEpoch[slot] = e;
			ga5->EpochRingSync[slot] = maxSync;
		}
	}

	/* Drain everything the barrier resolved. Open scopes remain open
	(their swaps are not yet placed), so scoped frees pinned by them
	correctly survive the barrier. */
	ga5->ScopedSweepDirty = true;
	EVE_GpuAlloc5_UpdateFree(ga5, maxSync);
}

#endif

/* end of file */
