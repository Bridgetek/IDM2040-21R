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

#ifndef EVE_GPUALLOC5_H
#define EVE_GPUALLOC5_H

/* Global switch: define EVE_GPUALLOC5_ENABLE=0 project-wide (as a compiler
 * flag; the allocator implementations do not include EVE_Config) to compile
 * out the GpuAlloc5 implementation. The EVE_GpuAlloc dispatch layer then uses
 * GpuAlloc3 on EVE5 targets as well. The APIs are compatible; GpuAlloc3
 * manages lifetime scopes on the whole-frame Update sweep instead of the
 * sync-driven epoch scopes. Must be consistent across every TU. */
#ifndef EVE_GPUALLOC5_ENABLE
#define EVE_GPUALLOC5_ENABLE 1
#endif

#include "EVE_Base.h"

/**
 * @file EVE_GpuAlloc5.h
 * @brief GPU memory allocator for EVE5 (BT820), up to 1GB RAM_G.
 *
 * Block-based binning allocator: memory is divided into 8MB blocks, each
 * containing its own heap, assigned to size-class bins (see the allocation
 * scheme notes below). Lifetime management is sync-driven: epoch scopes
 * bracket render-target DL segments, scoped frees release when the
 * latest-retiring scope that referenced them retires, and reloadable
 * (GC/LOW-flagged) allocations are evicted under allocation pressure once
 * their epoch stamp has retired.
 */

#ifdef __cplusplus
// extern "C" {
#endif

#define GA_INVALID UINT32_MAX

/*
 * TODO (defragmentation):
 * - Add a parameter or flag to restrict an allocation to a fresh block
 *   (specifically, FragmentsFree - FragmentsPadding == 1). Since the user
 *   can free during defragmentation, the destination block also needs to
 *   be locked up front as the "defragmenting destination".
 * - Top allocation needs a no-fragment/force option that frees conflicting
 *   allocations (freeByEntry) rather than leaving space. Per the flag
 *   contract below, only GC/LOW-flagged (discardable) allocations may be
 *   freed this way; conflicting unflagged allocations must be relocated,
 *   never discarded.
 */

/*
 * Size class rationale, from estimated asset sizes:
 * - RGB565 buffer for 1920x1080 is ~4MB
 * - Compressed buffer for 1280x720 is ~0.5MB
 * - Ordinary 48px icons are ~5kB; anything up to ~16kB is "small"
 * - Ordinary 480p image is ~0.5MB; anything up to ~1MB is "large", above
 *   that "very large"; up to ~128kB sits in between as "medium"
 *
 * That gives three levels plus very large, with an 8MB block size:
 *   small < 16kB <= medium < 128kB <= large < 1MB <= very large
 * Considered alternatives: coarser boundaries with a 64MB block size
 * (small < 32kB <= medium < 512kB <= large < 8MB), or a two-level
 * configuration (small < 32kB <= large < 512kB).
 *
 * The shipping constants below settle on 64kB / 256kB / 1MB boundaries
 * with the 8MB block size.
 */

/*
 * Allocation scheme:
 * - Memory is divided into fixed-size blocks; each block contains its own
 *   heap. Blocks are assigned to small/medium/large/verylarge bins.
 *
 * Special behavior for VERYLARGE allocations:
 * - A sequence of blocks is allocated at the top (back) of graphics RAM
 *   and treated as one continuous range rather than individual blocks: a
 *   single managing block (the first in the bin list, i.e. the last block in
 *   memory order) references the heap entries, and its heap expands to
 *   cover the range. The VERYLARGE blocks are always contiguously
 *   allocated and contain one single heap. Temporary (GC/LOW-flagged,
 *   discardable) large allocations can be made at the front of this range;
 *   once retired they may be discarded to make room for fixed large
 *   allocations that go at the top. Unflagged allocations in the range are
 *   never discarded, only relocated, per the flag contract below.
 *
 * Defragmentation:
 * - Relatively simple: flag a block for defragmentation (making it
 *   ineligible for further allocations) and move its allocations one by
 *   one into a new block. The destination block is always the lowest block
 *   possible (for this, the EMPTY bin is kept sorted by block id, lowest
 *   first).
 * - Similarly, when multiple blocks add up to more free space than a whole
 *   block, the least full blocks can be tagged to merge (two at a time)
 *   into one block, the same mechanism with alternating source, repeated
 *   when more than three are involved.
 *
 * NOTE: assert is used exclusively for code paths that can never be
 * reached, not for error handling.
 */

#define GA_NO_FLAGS (0)

// GC flag: the allocation is reloadable on demand. First pressure-eviction
// tier; discarded when an allocation would otherwise fail, once its epoch
// stamp has retired. (On EVE1-4, GA3 instead frees it during Update when
// the USED flag was not refreshed.)
#define GA_GC_FLAG (1 << 0)
// Used flag: set on every EVE_GpuAlloc_Get, cleared on every Update. GA3
// only, not applicable in this revision; EVE5 tracks usage through epoch
// stamps instead.
#define GA_USED_FLAG (1 << 1)
// Low priority flag: the allocation may be discarded when low on RAM.
// Second pressure-eviction tier, taken after GC-flagged allocations.
#define GA_LOW_FLAG (1 << 2)
// Fixed address flag: the allocation must not be moved during
// defragmentation, and is never pressure-evicted.
#define GA_FIXED_FLAG (1 << 3)

/*
 * Flag contract (destruction vs relocation), binding the EVE5 allocator's
 * own decisions:
 * Only GC- or LOW-flagged allocations may ever be DISCARDED by the
 * allocator: pressure eviction, defragmentation drops, and any future
 * packing logic must all gate on those flags. Unflagged allocations are
 * movable-but-not-discardable: the allocator never chooses to destroy
 * their content, though defragmentation may relocate them (handle
 * indirection keeps owners valid; addresses are always re-resolved through
 * Get). FIXED additionally pins the address: never moved, never discarded.
 * There is deliberately no separate "movable but not discardable" flag;
 * that is the unflagged default (e.g. canvas render targets, whose content
 * cannot be reconstructed).
 *
 * This contract binds the allocator only. Whole-memory loss events remain
 * outside it, as they always were under the GA3 contract (where all
 * graphics memory is volatile and owners reload on demand): allocator
 * reset, coprocessor fault recovery, and commands that let the hardware
 * trample RAM_G (e.g. CMD_LOGO) can still destroy any allocation. Content
 * that cannot be reconstructed must not be kept live across such events.
 */

// Allocate at the top (back) of the block
#define GA_TOP_FLAG (1 << 8)
// Force the VERYLARGE bin regardless of allocation size
#define GA_VERYLARGE_FLAG (1 << 9)

// The allocation is made in a block of the wrong size class (due to lack of space)
#define GA_WRONGBIN_FLAG (1 << 10)

// Free area used for alignment padding
#define GA_PADDING_FLAG (1 << 11)

// Flag for deferred free state
#define GA_DEFERRED_FREE_FLAG (1 << 12)

// Sync value comparison (handles wraparound)
#define GA_SYNC_INVALID (0)
#define GA_SYNC_DIFF(a, b) ((int32_t)((a) - (b)))
#define GA_SYNC_LE(a, b) (GA_SYNC_DIFF(a, b) <= 0)
#define GA_SYNC_MAX_LAG (UINT32_MAX / 4)

// Number of allocator table entries to statically reserve. 512 is the normal
// default; the full set of tables (HandleEntries + HeapEntries +
// TrackingEntries[2x]) scales with this. May be overridden per project, but
// 4096 is the hard ceiling the allocator supports; do not exceed it.
#ifndef EVE_GA5_ENTRIES_MAX
#define EVE_GA5_ENTRIES_MAX (512) /* Number of allocator table entries (max 4096) */
#endif
#define EVE_GA5_HANDLES_MAX (EVE_GA5_ENTRIES_MAX) /* Number of handles */
#define EVE_GA5_TRACKING_MAX (EVE_GA5_ENTRIES_MAX * 2) /* Number of tracked uses */

// Allocation binning reference size ranges (upper limit, exclusive)
#define EVE_GA5_SMALL_SIZE (64 * 1024)
#define EVE_GA5_MEDIUM_SIZE (256 * 1024)
#define EVE_GA5_LARGE_SIZE (1024 * 1024)

// Block size used for binning
#define EVE_GA5_BLOCK_SIZE (8 * 1024 * 1024)
#define EVE_GA5_BLOCKS_MAX (128) /* 128 * 8 = 1GB */
// TODO: Block size and count could optionally become runtime
// configuration; kept as compile-time constants for now.

// Epoch scope tracking configuration. Each render-target DL segment is a
// scope (see EVE_GpuAlloc5_OpenScope). Scopes nest in LIFO stash order up to
// EVE_GA5_SCOPE_DEPTH_MAX; deeper scopes merge into their parent (coarser
// eviction granularity, never incorrect). The epoch ring stores close-sync
// values for epochs that have not yet retired; it bounds the number of
// distinct epochs between the retirement floor and the current epoch. When
// the window would outrun the ring, new scopes merge into the enclosing
// epoch. EVE_GA5_EPOCH_RING must be a power of two.
#ifndef EVE_GA5_SCOPE_DEPTH_MAX
#define EVE_GA5_SCOPE_DEPTH_MAX (16)
#endif
#ifndef EVE_GA5_EPOCH_RING
#define EVE_GA5_EPOCH_RING (64)
#endif

// Flags to include alignment as part of entry. Guarded to coexist with EVE_GpuAlloc3.h.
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
#define GA_ALIGN_131072 (15 << GA_ALIGN_FLAG_OFFSET) /* This "flag" uses 4 bits */
#endif
#ifndef GA_ALIGNMENT_FROM_FLAGS
#define GA_ALIGNMENT_FROM_FLAGS(flags) (4 << (((flags) >> GA_ALIGN_FLAG_OFFSET) & GA_ALIGN_FLAG_MASK))
#endif

#define GA_FLAGS_PERSIST_MASK (0xFFFF & ~(GA_USED_FLAG | GA_WRONGBIN_FLAG | GA_PADDING_FLAG))

// Allocation entry in a heap. Linked two ways: a doubly-linked memory-order
// list (Prev/Next) and a singly-linked free list (NextFree).
// (Design note: a dedicated free/used iteration link beyond these should
// not be necessary; free-to-free is always two hops on the memory order
// link. An LRU link could be added if eviction ever needs recency order.)
typedef struct
{
	uint16_t Prev; // Previous memory area (not used for unused entries)
	uint16_t Next; // Next memory area (or next unused entry when unused)
	uint16_t NextFree; // Next free memory area (one-way list for traversing free memory areas faster)
	uint16_t HandleIdx; // Reverse check for matching the handle (INVALID means free memory)
	// uint16_t HandleSeq; // Reverse check for the handle's sequence (not currently needed; HandleIdx plus the handle's own Seq suffice)

	uint32_t Address; // RAM_G byte address
	uint32_t Size; // Size in bytes

	// Epoch stamp of the latest-retiring scope that referenced this entry
	// (see the epoch scope tracking notes on EVE_GpuAlloc5); gates pressure
	// eviction, scoped-free release, and defragmentation aging. Undefined
	// for free areas.
	uint32_t LastUsedFrame;

	uint16_t Flags; // Flags for this allocation (fixed/alignment/...)
	uint16_t FirstTrackingEntry; // When this heap entry is a render target, this points to the tracking list for GC or debugging purposes
} EVE_GA5HeapEntry;

typedef struct
{
	uint16_t Idx : 15; // Index of the actual entry (or link to the next unused handle; one-way FIFO link)
	uint16_t Valid : 1; // Whether this handle points to a valid entry. MSB flag, leaving Idx 15-bit so EVE_GA5_INVALID_ENTRY is 0x7FFF. (NOTE: possibly redundant; Seq alone already invalidates.)
	uint16_t Seq; // Current sequence number for verification
} EVE_GA5HandleEntry;

// Tracking for GC (forward tracking): each render target (itself an
// allocation entry) tracks the series of allocation entries it uses.
//
// Problem case without tracking: touch tag handling requires re-rendering
// render targets, and if old unused assets were discarded, touching the
// screen would cause a freeze. A dedicated function is therefore needed to
// recursively flag all heap entries used by a tracked render target as
// "last used now" when the rendering stage is skipped. Alternatively the
// list can be kept for debugging purposes only, to track when used entries
// get discarded.
//
// TODO: Possibly unnecessary if everything is kept in RAM and only the last
// used render engine step is tracked. Also consider reverse tracking, i.e.
// which heap entries are used by which heap entries (many-to-many).
typedef struct
{
	uint16_t Next;
	uint16_t EntryIdx; /* Index of heap entry that's actively in use */
} EVE_GA5TrackingEntry;

/* EVE_GpuHandle is shared across allocator versions. Defined once, guarded. */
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

#define EVE_GA5_INVALID_ENTRY (0x7FFF)

#define EVE_GA5B_EMPTY (0) /* Block is not used (must be 0) */
#define EVE_GA5B_SMALL (1)
#define EVE_GA5B_MEDIUM (2)
#define EVE_GA5B_LARGE (3)
#define EVE_GA5B_VERYLARGE (4) /* Specially handled, a non-fragmented sequence of blocks at the back of memory space for very large allocations. */
#define EVE_GA5B_STATE_NB (5)
#define EVE_GA5B_INVALID_IDX (255) /* Invalid block index (must be outside of EVE_GA5_BLOCKS_MAX range) */

typedef struct
{
	uint32_t SpaceUsed; /* Metrics for tracking fragmentation */
	uint16_t FragmentsUsed;
	uint16_t FragmentsFree; /* If no fragmentation at all, this equals 1 */
	uint16_t FragmentsFixed;
	uint16_t FragmentsPadding;
	uint16_t FirstEntry; /* First heap entry */
	uint16_t LastEntry; /* Last heap entry */
	uint16_t FirstFreeEntry; /* First free heap entry */
	uint8_t Bin; /* EVE_GA5B_EMPTY/.../EVE_GA5B_VERYLARGE */
	uint8_t Reserved; /* (for structure alignment) */
	uint8_t Prev; /* Previous block */
	uint8_t Next; /* Next block with the same state */
} EVE_GA5BlockState;

// Block defrag/merge state. Design note: rather than per-block flags
// (used / defragmenting / merging, with merging being the same concept as
// defragmenting but with two blocks combining into one), the state below
// keeps an index of the block currently defragmenting (BlockDefragmenting)
// and optionally the second one that is merging (BlockMerging), swapped
// each round.

// Global allocator state; all per-block heaps share this single state.
// The VERYLARGE heap can expand from the back of the memory range to
// consume multiple blocks (see the allocation scheme notes at the top of
// this file). Blocks are linked into per-bin lists (FirstBlockByBin plus
// the Prev/Next links in EVE_GA5BlockState), and each heap's lower and
// upper bounds are encoded in its heap entries' Address/Size.
typedef struct
{
	EVE_GA5HeapEntry HeapEntries[EVE_GA5_ENTRIES_MAX];
	uint16_t FirstUnusedEntry;
	uint16_t LastUnusedEntry; /* One-way list, take from front, add to back */

	EVE_GA5HandleEntry HandleEntries[EVE_GA5_HANDLES_MAX];
	uint16_t FirstFreeHandle;
	uint16_t LastFreeHandle; /* One-way list, always add old handles in the back, take from the front */

	uint8_t NbBlocks;
	EVE_GA5BlockState Blocks[EVE_GA5_BLOCKS_MAX];
	uint8_t FirstBlockByBin[EVE_GA5B_STATE_NB]; /* Lookup for blocks with preferred block in front */

	uint8_t BlockDefragmenting;
	uint8_t BlockMerging;

	EVE_GA5TrackingEntry TrackingEntries[EVE_GA5_TRACKING_MAX];
	uint16_t FirstFreeTracking;
	uint16_t LastFreeTracking; /* One-way list, take from front, add to back */
	uint16_t CurrentTrackingHeapEntry; /* Heap entry that's used as the first tracking index */
	uint16_t LastTrackingEntry; /* Last index (for insertion) - switching to a new tracking reference always resets the list! */

	uint32_t TotalMemorySize; /* Total memory size */
	uint32_t TotalReserved; /* Total space in the back that's reserved */

	/* The HAL tracks completion through sync sentinel values in RAM_G
	(EVE_Cmd_sync / EVE_Cmd_syncCompleted). CoSyncRead caches the last
	completed sync value the caller reported via EVE_GpuAlloc5_UpdateFree;
	epoch retirement and pressure eviction compare against it. */
	uint32_t CoSyncRead; /* Last completed sync value reported via UpdateFree */

	/* Epoch scope tracking for use-based pressure eviction. Every live heap
	entry's LastUsedFrame holds the epoch ID of the latest-retiring scope
	that referenced it (stamped by Get/Alloc/Truncate). Epochs are assigned
	at scope open (monotonic in open order) and resolved to a close sync at
	scope close (close syncs are monotonic in placement order). FloorEpoch
	trails behind: every epoch at or below it is closed and retired, so
	entries stamped at or below the floor are eviction-eligible by age. */
	uint32_t EpochCounter; /* Next epoch ID to assign (epoch 0 is reserved as ancient) */
	uint32_t FloorEpoch; /* All epochs <= floor are closed and retired */
	uint32_t ScopeStack[EVE_GA5_SCOPE_DEPTH_MAX]; /* Open scope epochs, innermost last */
	uint8_t ScopeDepth; /* Number of open scopes on the stack */
	uint8_t ScopeOverflow; /* Scopes opened beyond stack capacity (merged into top) */
	uint32_t EpochRingEpoch[EVE_GA5_EPOCH_RING]; /* Epoch ID occupying each ring slot */
	uint32_t EpochRingSync[EVE_GA5_EPOCH_RING]; /* Close sync value for that epoch */

	uint16_t FirstScopedFreeTracking; /* Head of scoped free list (epoch-gated) */
	uint16_t LastScopedFreeTracking; /* Tail for append */
	uint32_t ScopedSweepSync; /* CoSyncRead value at the last scoped free sweep */
	bool ScopedSweepDirty; /* An epoch resolved since the last scoped free sweep */

	/* Failure counter: incremented on every failed Alloc. Reset by
	 * EVE_GpuAlloc5_Initialize; clear explicitly to scope to a frame/scene. */
	uint32_t AllocFailedCount;
} EVE_GpuAlloc5;

// TODO: EVE_Async.h (placeholder note from the design phase)

// Public API functions
EVE_EXTRAS_EXPORT bool EVE_GpuAlloc5_Initialize(EVE_GpuAlloc5 *ga5);
EVE_EXTRAS_EXPORT EVE_GpuHandle EVE_GpuAlloc5_Alloc(EVE_GpuAlloc5 *ga5, uint32_t size, uint32_t flags);
EVE_EXTRAS_EXPORT EVE_GpuHandle EVE_GpuAlloc5_AlignedAlloc(EVE_GpuAlloc5 *ga5, uint32_t size, uint32_t flags, uint32_t alignment);
EVE_EXTRAS_EXPORT void EVE_GpuAlloc5_Free(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle);
EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc5_Get(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle);
EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc5_GetTotalUsed(EVE_GpuAlloc5 *ga5);
EVE_EXTRAS_EXPORT uint32_t EVE_GpuAlloc5_GetTotal(EVE_GpuAlloc5 *ga5);
EVE_EXTRAS_EXPORT bool EVE_GpuAlloc5_Truncate(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle, uint32_t newSize);

/**
 * Update flags on a live allocation:
 *   final = (entry->Flags & ~mask) | (flags & mask)
 *
 * Mutable flags: GA_GC_FLAG, GA_LOW_FLAG, GA_FIXED_FLAG.
 * Any other bits in @p mask are ignored.
 *
 * @return true on success, false if the handle does not validate.
 */
EVE_EXTRAS_EXPORT bool EVE_GpuAlloc5_UpdateFlags(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle, uint32_t mask, uint32_t flags);

EVE_EXTRAS_EXPORT void EVE_GpuAlloc5_Print(EVE_GpuAlloc5 *ga5);
EVE_EXTRAS_EXPORT void EVE_GpuAlloc5_UpdateFree(EVE_GpuAlloc5 *ga5, uint32_t currentSync);
/**
 * Scope-aware free: release the allocation once the latest-retiring scope
 * that referenced it has closed and its sync completed. No sync value is
 * required at the call site: the entry's epoch stamp (maintained by Get's
 * keep-open-outer rule) already records the correct release point, at any
 * stash depth. The handle is invalidated immediately; the memory is freed
 * by UpdateFree (or SyncBarrier) when the stamp retires, or on the spot
 * when it already has. The sweep is gated on retirement-state changes
 * (completed sync advance or epoch resolution), so idle-loop UpdateFree
 * polling does not rescan outstanding entries.
 */
EVE_EXTRAS_EXPORT bool EVE_GpuAlloc5_ScopedFree(EVE_GpuAlloc5 *ga5, EVE_GpuHandle handle);

/**
 * Open an epoch scope. Call when starting a render-target DL segment (before
 * CMD_RENDERTARGET + CMD_DLSTART). Scopes nest in LIFO order: a stashed outer
 * segment stays open across nested render targets and is resumed by popping
 * back to it. Allocations referenced via Get while a scope is open are pinned
 * until the scope that retires last is closed and its sync completes.
 *
 * Every OpenScope must be paired with exactly one CloseScope. When the scope
 * stack or the epoch ring is saturated, the scope transparently merges into
 * its enclosing scope (coarser pinning, never incorrect).
 */
EVE_EXTRAS_EXPORT void EVE_GpuAlloc5_OpenScope(EVE_GpuAlloc5 *ga5);

/**
 * Close the innermost open scope, resolving its epoch to @p syncValue. The
 * sync value must be placed AFTER the scope's CMD_SWAP (and, when sampling
 * completion matters, after CMD_GRAPHICSFINISH) so that reaching it implies
 * the render engine has finished sampling every asset the scope referenced.
 *
 * GA_SYNC_INVALID (a faulted coprocessor failed to place the marker) leaves
 * the epoch unresolved: everything stamped with it stays pinned until
 * EVE_GpuAlloc5_SyncBarrier resolves it during fault recovery.
 */
EVE_EXTRAS_EXPORT void EVE_GpuAlloc5_CloseScope(EVE_GpuAlloc5 *ga5, uint32_t syncValue);

/**
 * Caller-declared full completion barrier. The allocator does no waiting:
 * the caller asserts, as an established fact, that the GPU has fully
 * completed all queued work. That fact only ever holds in two situations:
 *
 *   - A stop-and-wait frame loop that fully drains every frame (ESD's
 *     CMD_GRAPHICSFINISH + EVE_Cmd_waitFlush in Esd_WaitSwap).
 *   - Coprocessor fault recovery (after EVE_Util_resetCoprocessor), where
 *     in-flight sentinel writes may never land and the deferred queue and
 *     epoch floor would otherwise stall permanently.
 *
 * Never call this in pipelined operation: there the condition never holds.
 * Use the incremental path instead: UpdateFree(EVE_Cmd_syncCompleted()).
 *
 * Effect: treats every placed sync value as completed, flushing the pending
 * free list, draining the deferred free queue, and retiring all resolved
 * epochs. Open scopes remain open (their swaps are not yet placed).
 */
EVE_EXTRAS_EXPORT void EVE_GpuAlloc5_SyncBarrier(EVE_GpuAlloc5 *ga5);

/* Diagnostics: number of failed Alloc/AlignedAlloc calls since last clear/init. */
static inline uint32_t EVE_GpuAlloc5_GetAllocFailedCount(EVE_GpuAlloc5 *ga5)
{
	return ga5->AllocFailedCount;
}

/* Diagnostics: clear the failure counter (e.g. at the start of a frame). */
static inline void EVE_GpuAlloc5_ClearAllocFailedCount(EVE_GpuAlloc5 *ga5)
{
	ga5->AllocFailedCount = 0;
}

#ifdef __cplusplus
// }
#endif

#endif /* EVE_GPUALLOC5_H */

/* end of file */
