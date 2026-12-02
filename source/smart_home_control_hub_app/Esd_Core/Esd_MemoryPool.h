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

/*
Optional pooled backend for the esd_malloc/esd_free macros (Esd_Base.h).
Only compiled when ESD_MEMORYPOOL_ALLOCATOR is defined; the default build
uses plain malloc/free. A first-fit chunk allocator over one or more
malloc-backed regions, with optional auto-extension up to a maximum size.
*/

#ifndef ESD_MEMORYPOOL___H
#define ESD_MEMORYPOOL___H

#include "Esd_Base.h"

#ifdef ESD_MEMORYPOOL_ALLOCATOR

#include <stdlib.h>

typedef size_t mem_size_t;
#define KB (mem_size_t)(1 << 10)
#define MB (mem_size_t)(1 << 20)

typedef struct _mp_chunk
{
	mem_size_t alloc_mem;
	struct _mp_chunk *prev;
	struct _mp_chunk *next;
	int is_free;
} Esd_MpChunk;

typedef struct _mp_mem_pool_list
{
	char *start;
	unsigned int id;
	mem_size_t mem_pool_size;
	mem_size_t alloc_mem;
	mem_size_t alloc_prog_mem;
	Esd_MpChunk *free_list;
	Esd_MpChunk *alloc_list;
	struct _mp_mem_pool_list *next;
} Esd_MpMemory;

typedef struct _mp_mem_pool
{
	unsigned int last_id;
	int auto_extend;
	mem_size_t mem_pool_size;
	mem_size_t total_mem_pool_size;
	mem_size_t max_mem_pool_size;
	struct _mp_mem_pool_list *mlist;
} Esd_MemoryPool;

Esd_MemoryPool *Esd_MemoryPool_Init(mem_size_t maxmempoolsize, mem_size_t mempoolsize);
void *Esd_MemoryPool_Alloc(Esd_MemoryPool *mp, mem_size_t wantsize);
int Esd_MemoryPool_Free(Esd_MemoryPool *mp, void *p);
Esd_MemoryPool *Esd_MemoryPool_Clear(Esd_MemoryPool *mp);
int Esd_MemoryPool_Destroy(Esd_MemoryPool *mp);

mem_size_t Esd_MemoryPool_GetTotal(Esd_MemoryPool *mp);

mem_size_t Esd_MemoryPool_GetTotalUsed(Esd_MemoryPool *mp);

mem_size_t Esd_MemoryPool_GetTotalProg(Esd_MemoryPool *mp);

#endif /* #ifdef ESD_MEMORYPOOL_ALLOCATOR */

#endif /* #ifndef ESD_MEMORYPOOL___H */

/* end of file */
