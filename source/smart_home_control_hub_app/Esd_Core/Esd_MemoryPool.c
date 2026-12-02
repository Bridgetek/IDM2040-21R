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

#include "Esd_MemoryPool.h"

#ifdef ESD_MEMORYPOOL_ALLOCATOR

#include "EVE_Hal.h"

#define MP_CHUNKHEADER sizeof(struct _mp_chunk)
#define MP_CHUNKEND sizeof(struct _mp_chunk *)
// Align to the size of long; the boundary tag at the end of each chunk stores a back pointer
#define MP_ALIGN_SIZE(_n) (_n + sizeof(long) - ((sizeof(long) - 1) & _n))
#define MP_INIT_MEMORY_STRUCT(mm, mem_sz)         \
	do                                            \
	{                                             \
		mm->mem_pool_size = mem_sz;               \
		mm->alloc_mem = 0;                        \
		mm->alloc_prog_mem = 0;                   \
		mm->free_list = (Esd_MpChunk *)mm->start; \
		mm->free_list->is_free = 1;               \
		mm->free_list->alloc_mem = mem_sz;        \
		mm->free_list->prev = NULL;               \
		mm->free_list->next = NULL;               \
		mm->alloc_list = NULL;                    \
	} while (0)

#define MP_DLINKLIST_INS_FRT(head, x) \
	do                                \
	{                                 \
		x->prev = NULL;               \
		x->next = head;               \
		if (head)                     \
			head->prev = x;           \
		head = x;                     \
	} while (0)

#define MP_DLINKLIST_DEL(head, x)        \
	do                                   \
	{                                    \
		if (!x->prev)                    \
		{                                \
			head = x->next;              \
			if (x->next)                 \
				x->next->prev = NULL;    \
		}                                \
		else                             \
		{                                \
			x->prev->next = x->next;     \
			if (x->next)                 \
				x->next->prev = x->prev; \
		}                                \
	} while (0)

static Esd_MpMemory *extend_memory_list(Esd_MemoryPool *mp, mem_size_t new_mem_sz)
{
	char *s = (char *)malloc(sizeof(Esd_MpMemory) + new_mem_sz * sizeof(char));
	if (!s)
		return NULL;

	Esd_MpMemory *mm = (Esd_MpMemory *)s;
	mm->start = s + sizeof(Esd_MpMemory);

	MP_INIT_MEMORY_STRUCT(mm, new_mem_sz);
	mm->id = mp->last_id++;
	mm->next = mp->mlist;
	mp->mlist = mm;
	eve_printf_debug("[Esd MemoryPool] extended new mem_pool_size %u\n", (unsigned int)mp->mem_pool_size);
	eve_printf_debug("[Esd MemoryPool] extended new total_mem_pool_size %u\n", (unsigned int)mp->total_mem_pool_size);
	return mm;
}

static Esd_MpMemory *find_memory_list(Esd_MemoryPool *mp, void *p)
{
	Esd_MpMemory *tmp = mp->mlist;
	while (tmp)
	{
		if (tmp->start <= (char *)p && tmp->start + tmp->mem_pool_size > (char *)p)
			break;
		tmp = tmp->next;
	}

	return tmp;
}

static int merge_free_chunk(Esd_MemoryPool *mp, Esd_MpMemory *mm, Esd_MpChunk *c)
{
	(void)mp;
	Esd_MpChunk *p0 = c, *p1 = c;
	while (p0->is_free)
	{
		p1 = p0;
		if ((char *)p0 - MP_CHUNKEND - MP_CHUNKHEADER <= mm->start)
			break;
		p0 = *(Esd_MpChunk **)((char *)p0 - MP_CHUNKEND);
	}

	p0 = (Esd_MpChunk *)((char *)p1 + p1->alloc_mem);
	while ((char *)p0 < mm->start + mm->mem_pool_size && p0->is_free)
	{
		MP_DLINKLIST_DEL(mm->free_list, p0);
		p1->alloc_mem += p0->alloc_mem;
		p0 = (Esd_MpChunk *)((char *)p0 + p0->alloc_mem);
	}

	*(Esd_MpChunk **)((char *)p1 + p1->alloc_mem - MP_CHUNKEND) = p1;
	return 0;
}

Esd_MemoryPool *Esd_MemoryPool_Init(mem_size_t maxmempoolsize, mem_size_t mempoolsize)
{
	if (mempoolsize > maxmempoolsize)
	{
		eve_printf("[Esd MemoryPool] MemPool Init ERROR! Mempoolsize is too big!\n");
		return NULL;
	}
	Esd_MemoryPool *mp = (Esd_MemoryPool *)malloc(sizeof(Esd_MemoryPool));
	eve_printf_debug("[Esd MemoryPool] assign size %u\n", (unsigned int)sizeof(Esd_MemoryPool));
	if (!mp)
	{
		eve_printf("[Esd MemoryPool] MemPool Init ERROR! Assign pointer fail\n");
		return NULL;
	}
	eve_printf_debug("[Esd MemoryPool] address of mp is %p\n", (void *)mp);

	mp->last_id = 0;
	mp->auto_extend = (mempoolsize < maxmempoolsize);
	if (mp->auto_extend)
	{
		eve_printf_debug("[Esd MemoryPool] auto extend enabled \n");
	}
	mp->max_mem_pool_size = maxmempoolsize;
	mp->total_mem_pool_size = mp->mem_pool_size = mempoolsize;

	char *s = (char *)malloc(sizeof(Esd_MpMemory) + sizeof(char) * mp->mem_pool_size);
	if (!s)
	{
		eve_printf("[Esd MemoryPool] MemPool Init ERROR! Assign s fail\n");
		free(mp);
		return NULL;
	}

	mp->mlist = (Esd_MpMemory *)s;
	mp->mlist->start = s + sizeof(Esd_MpMemory);
	MP_INIT_MEMORY_STRUCT(mp->mlist, mp->mem_pool_size);
	mp->mlist->next = NULL;
	mp->mlist->id = mp->last_id++;

	return mp;
}

void *Esd_MemoryPool_Alloc(Esd_MemoryPool *mp, mem_size_t wantsize)
{
	if (wantsize == 0)
		return NULL;
	mem_size_t total_needed_size = MP_ALIGN_SIZE(wantsize + MP_CHUNKHEADER + MP_CHUNKEND);
	eve_printf_debug("[Esd MemoryPool] total needed size %u \n", (unsigned int)total_needed_size);
	if (total_needed_size > mp->max_mem_pool_size)
	{
		eve_printf("[Esd MemoryPool], total needed size %u bigger than total size %u\n", (unsigned int)total_needed_size, (unsigned int)mp->max_mem_pool_size);
		return NULL;
	}

	Esd_MpMemory *mm = NULL, *mm1 = NULL;
	Esd_MpChunk *_free = NULL, *_not_free = NULL;

FIND_FREE_CHUNK:
	mm = mp->mlist;
	while (mm)
	{
		eve_printf_debug_once("[Esd MemoryPool] mem_pool_size %u, alloc size %u\n", (unsigned int)mm->mem_pool_size, (unsigned int)mm->alloc_mem);
		if (mm->mem_pool_size - mm->alloc_mem < total_needed_size)
		{
			mm = mm->next;
			continue;
		}

		_free = mm->free_list;
		_not_free = NULL;

		while (_free)
		{
			eve_printf_debug("[Esd MemoryPool] alloc mem is %u\n", (unsigned int)_free->alloc_mem);
			if (_free->alloc_mem >= total_needed_size)
			{
				// if left size is big enough, divide the left memory
				if (_free->alloc_mem - total_needed_size > MP_CHUNKHEADER + MP_CHUNKEND)
				{
					// divide from the start
					_not_free = _free;

					_free = (Esd_MpChunk *)((char *)_not_free + total_needed_size);
					*_free = *_not_free;
					_free->alloc_mem -= total_needed_size;
					*(Esd_MpChunk **)((char *)_free + _free->alloc_mem - MP_CHUNKEND) = _free;

					// update free_list
					if (!_free->prev)
					{
						mm->free_list = _free;
					}
					else
					{
						_free->prev->next = _free;
					}
					if (_free->next)
						_free->next->prev = _free;

					_not_free->is_free = 0;
					_not_free->alloc_mem = total_needed_size;

					*(Esd_MpChunk **)((char *)_not_free + total_needed_size - MP_CHUNKEND) = _not_free;
				}
				// or alloc all left
				else
				{
					eve_printf_debug("[Esd MemoryPool] alloc all left\n");
					_not_free = _free;
					MP_DLINKLIST_DEL(mm->free_list, _not_free);
					_not_free->is_free = 0;
				}
				MP_DLINKLIST_INS_FRT(mm->alloc_list, _not_free);

				mm->alloc_mem += _not_free->alloc_mem;
				mm->alloc_prog_mem += (_not_free->alloc_mem - MP_CHUNKHEADER - MP_CHUNKEND);

				return (void *)((char *)_not_free + MP_CHUNKHEADER);
			}
			_free = _free->next;
		}

		mm = mm->next;
	}

	if (mp->auto_extend)
	{
		if (mp->total_mem_pool_size > mp->max_mem_pool_size)
		{
			eve_printf("[Esd MemoryPool] ideal size %u bigger than max size %u\n", (unsigned int)mp->total_mem_pool_size, (unsigned int)mp->max_mem_pool_size);
			goto err_out;
		}
		mem_size_t add_mem_sz = mp->max_mem_pool_size - mp->mem_pool_size;
		eve_printf("[Esd MemoryPool], trigger auto extended, add mem %u\n", (unsigned int)add_mem_sz);
		add_mem_sz = add_mem_sz >= mp->mem_pool_size ? mp->mem_pool_size : add_mem_sz;
		eve_printf("[Esd MemoryPool], add mem after recaulculation %u\n", (unsigned int)add_mem_sz);
		mm1 = extend_memory_list(mp, add_mem_sz);
		if (!mm1)
		{
			eve_printf("[Esd MemoryPool], extend memory failed, mm1 null\n");
			goto err_out;
		}
		mp->total_mem_pool_size += add_mem_sz;
		mp->mem_pool_size += add_mem_sz;
		eve_printf_debug("[Esd MemoryPool] total mem size after extend %u\n", (unsigned int)mp->total_mem_pool_size);
		eve_printf_debug("[Esd MemoryPool] mem_pool_size after extend %u\n", (unsigned int)mp->mem_pool_size);
		goto FIND_FREE_CHUNK;
	}

err_out:
	eve_printf("[Esd MemoryPool] No enough memory! \n");
	return NULL;
}

int Esd_MemoryPool_Free(Esd_MemoryPool *mp, void *p)
{
	if (p == NULL || mp == NULL)
		return 1;
	Esd_MpMemory *mm = mp->mlist;
	if (mp->auto_extend)
		mm = find_memory_list(mp, p);
	if (mm == NULL)
	{
		eve_printf("[Esd MemoryPool] Free ERROR! Pointer is not from this pool\n");
		return 1;
	}

	Esd_MpChunk *ck = (Esd_MpChunk *)((char *)p - MP_CHUNKHEADER);

	MP_DLINKLIST_DEL(mm->alloc_list, ck);
	MP_DLINKLIST_INS_FRT(mm->free_list, ck);
	ck->is_free = 1;

	mm->alloc_mem -= ck->alloc_mem;
	eve_printf_debug("Free memory %u\n", (unsigned int)ck->alloc_mem);
	mm->alloc_prog_mem -= (ck->alloc_mem - MP_CHUNKHEADER - MP_CHUNKEND);

	return merge_free_chunk(mp, mm, ck);
}

Esd_MemoryPool *Esd_MemoryPool_Clear(Esd_MemoryPool *mp)
{
	if (!mp)
		return NULL;
	Esd_MpMemory *mm = mp->mlist;
	while (mm)
	{
		MP_INIT_MEMORY_STRUCT(mm, mm->mem_pool_size);
		mm = mm->next;
	}
	return mp;
}

int Esd_MemoryPool_Destroy(Esd_MemoryPool *mp)
{
	if (mp == NULL)
		return 1;

	Esd_MpMemory *mm = mp->mlist, *mm1 = NULL;
	while (mm)
	{
		mm1 = mm;
		mm = mm->next;
		free(mm1);
	}
	free(mp);
	return 0;
}

mem_size_t Esd_MemoryPool_GetTotal(Esd_MemoryPool *mp)
{
	return mp->total_mem_pool_size;
}

mem_size_t Esd_MemoryPool_GetTotalUsed(Esd_MemoryPool *mp)
{
	mem_size_t total_alloc = 0;
	Esd_MpMemory *mm = mp->mlist;
	while (mm)
	{
		total_alloc += mm->alloc_mem;
		mm = mm->next;
	}
	return total_alloc;
}

mem_size_t Esd_MemoryPool_GetTotalProg(Esd_MemoryPool *mp)
{
	mem_size_t total_alloc_prog = 0;
	Esd_MpMemory *mm = mp->mlist;
	while (mm)
	{
		total_alloc_prog += mm->alloc_prog_mem;
		mm = mm->next;
	}
	return total_alloc_prog;
}

#undef MP_CHUNKHEADER
#undef MP_CHUNKEND
#undef MP_ALIGN_SIZE
#undef MP_INIT_MEMORY_STRUCT
#undef MP_DLINKLIST_INS_FRT
#undef MP_DLINKLIST_DEL

#endif /* #ifdef ESD_MEMORYPOOL_ALLOCATOR */

/* end of file */
