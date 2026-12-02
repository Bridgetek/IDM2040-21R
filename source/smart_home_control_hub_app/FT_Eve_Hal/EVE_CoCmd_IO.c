/**
 * @file EVE_CoCmd_IO.c
 * @brief EVE's co-processor IO commmands
 *
 * @author Bridgetek
 *
 * @date 2018
 *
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

#include "EVE_Platform.h"

/* Compile switch for the *_fs loaders below (CMD_LOADIMAGE_fs / CMD_INFLATE_fs /
 * CMD_LOADASSET_fs). Default (0) keeps the original single-submission chain:
 *     CMD_FSSOURCE <name> ; CMD_SKIPCOND <fssource-result> ; CMD_LOAD<x>
 * which lets the coprocessor itself elide the load on a CMD_FSSOURCE failure. */
#ifndef EVE_CMD_FS_NO_SKIPCOND
#define EVE_CMD_FS_NO_SKIPCOND 1
#endif

EVE_HAL_EXPORT bool EVE_CoCmd_memCrc(EVE_HalContext *phost, uint32_t ptr, uint32_t num, uint32_t *result)
{
	uint16_t resAddr;

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_MEMCRC, 0))
		return false;
#endif

	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_MEMCRC);
	EVE_Cmd_wr32(phost, ptr);
	EVE_Cmd_wr32(phost, num);
	resAddr = EVE_Cmd_moveWp(phost, 4);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	/* Read result */
	if (result)
	{
		if (!EVE_Cmd_waitFlush(phost))
			return false;
		*result = EVE_Hal_rd32(phost, RAM_CMD + resAddr);
	}
	return true;
}

EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_memCrc_async(EVE_HalContext *phost, uint32_t ptr, uint32_t num)
{
#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_MEMCRC, 0))
		return EVE_CMD_PROMISE_INVALID;
#endif
	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_MEMCRC);
	EVE_Cmd_wr32(phost, ptr);
	EVE_Cmd_wr32(phost, num);
	EVE_CmdPromise promise = EVE_Cmd_rdAsync(phost);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	return promise;
}

EVE_HAL_EXPORT bool EVE_CoCmd_regRead(EVE_HalContext *phost, uint32_t ptr, uint32_t *result)
{
	uint16_t resAddr;

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_REGREAD, 0))
		return false;
#endif

	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_REGREAD);
	EVE_Cmd_wr32(phost, ptr);
	resAddr = EVE_Cmd_moveWp(phost, 4);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	/* Read result */
	if (result)
	{
		if (!EVE_Cmd_waitFlush(phost))
			return false;
		*result = EVE_Hal_rd32(phost, RAM_CMD + resAddr);
	}
	return true;
}

EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_regRead_async(EVE_HalContext *phost, uint32_t ptr)
{
#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_REGREAD, 0))
		return EVE_CMD_PROMISE_INVALID;
#endif
	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_REGREAD);
	EVE_Cmd_wr32(phost, ptr);
	EVE_CmdPromise promise = EVE_Cmd_rdAsync(phost);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	return promise;
}

EVE_HAL_EXPORT bool EVE_CoCmd_inflate_progMem(EVE_HalContext *phost, uint32_t dst, eve_progmem_const uint8_t *src, uint32_t size)
{
	return EVE_CoCmd_inflate_progMem_ex(phost, dst, src, size, 0);
}

EVE_HAL_EXPORT bool EVE_CoCmd_inflate_progMem_ex(EVE_HalContext *phost, uint32_t dst, eve_progmem_const uint8_t *src, uint32_t size, uint32_t options)
{
	/* OPT_MEDIAFIFO routes the deflate payload through a RAM_G ring buffer
	 * instead of the cocmd FIFO, defending against malformed/malicious
	 * compressed input that could otherwise hide coprocessor commands past
	 * the decoder's end-of-stream marker. Caller must EVE_MediaFifo_set first.
	 * CMD_INFLATE2_COMPATIBILITY resolves to BT81X CMD_INFLATE2 on BT815-818
	 * and to BT820's renamed CMD_INFLATE on BT820 — both carry an options
	 * field, so MEDIAFIFO routing is available on every chip with the
	 * CMD_INFLATE2 signature (BT815+). FT810 still lacks it and falls
	 * through to the cocmd FIFO. */
	if (EVE_CHIPID < EVE_BT815)
	{
		options &= ~OPT_MEDIAFIFO;
	}
	const bool useMediaFifo = false;
	if ((options & OPT_MEDIAFIFO) && !useMediaFifo)
	{
		eve_printf_debug("OPT_MEDIAFIFO requested but unavailable for CMD_INFLATE (chip / setup / compile-time gate)\n");
		return false;
	}

	/* CMD_INFLATE2_COMPATIBILITY always carries (dst, options) — 12 bytes —
	 * regardless of which natural opcode it maps to. The FT810 fallback
	 * below still uses CMD_INFLATE_COMPATIBILITY (8 bytes, data-follows). */
	const bool useOptionsOpcode = false;
	if (!EVE_Cmd_waitSpace(phost, useOptionsOpcode ? 12 : 8))
		return false; /* Space for CMD_INFLATE / CMD_INFLATE2 header */
	EVE_Cmd_startFunc(phost);
	{
		EVE_Cmd_wr32(phost, CMD_INFLATE_COMPATIBILITY);
		EVE_Cmd_wr32(phost, dst);
	}
	EVE_Cmd_wrProgMem(phost, src, (size + 3) & ~0x3UL);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	return EVE_Cmd_waitFlush(phost); /* Resource failed to load */
}

/** @brief Get the end memory address of data inflated by CMD_INFLATE and CMD_INFLATE2
 * At API level 2, the allocation pointer is also advanced by:
 *  - cmd_loadimage
 *  - cmd_playvideo
 *  - cmd_videoframe
 *  - cmd_endlist
 */
EVE_HAL_EXPORT bool EVE_CoCmd_getPtr(EVE_HalContext *phost, uint32_t *result)
{
	uint16_t resAddr;

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_GETPTR, 0))
		return false;
#endif

	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_GETPTR);
	resAddr = EVE_Cmd_moveWp(phost, 4); /* move write pointer to result location */
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	/* Read result */
	if (result)
	{
		if (!EVE_Cmd_waitFlush(phost))
			return false;
		*result = EVE_Hal_rd32(phost, RAM_CMD + resAddr);
	}
	return true;
}

/** @brief Async variant to get the end memory address of data inflated by CMD_INFLATE and CMD_INFLATE2
 * At API level 2, the allocation pointer is also advanced by:
 *  - cmd_loadimage
 *  - cmd_playvideo
 *  - cmd_videoframe
 *  - cmd_endlist
 */
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_getPtr_async(EVE_HalContext *phost)
{
#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_GETPTR, 0))
		return EVE_CMD_PROMISE_INVALID;
#endif
	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_GETPTR);
	EVE_CmdPromise promise = EVE_Cmd_rdAsync(phost);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	return promise;
}

/* CMD_GETIMAGE but only reading out the format, with backwards compatibility
 * via the chip-specific PNG-format scratch (EVE_PNG_FORMAT_SCRATCH —
 * 0x3097E8 on FT81X / BT81X, 0x3097E4 on BT88X). */
EVE_HAL_EXPORT bool EVE_CoCmd_getImage_format(EVE_HalContext *phost, uint32_t *format)
{
	uint16_t resAddr;

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_GETIMAGE, 0))
		return false;
#endif

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT817)
	if (EVE_CHIPID >= EVE_BT817)
	{
		EVE_Cmd_startFunc(phost);
		EVE_Cmd_wr32(phost, CMD_GETIMAGE);
		resAddr = EVE_Cmd_moveWp(phost, 4 * 5); /* move write pointer to result location */
		EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
		if (!EVE_Cmd_waitFlush(phost))
			eve_debug_break();
#endif

		if (!EVE_Cmd_waitFlush(phost))
			return false; /* Coprocessor must be ready */

		if (format)
			*format = EVE_Hal_rd32(phost, RAM_CMD + resAddr + 4); /* Read format from result */
	}
	else
#endif
	{
		if (!EVE_Cmd_waitFlush(phost))
			return false; /* Coprocessor must be ready */

		if (format)
		{
			/* FT800 (no PNG decoder, every CMD_LOADIMAGE is JPEG) or scratch-
			 * sentinel-still-present on FT81X..BT816: derive the JPEG output
			 * format from the cached LoadImage options. Cheaper and safer
			 * than poking the chip's internal JPEG register, which is
			 * undocumented and missing on FT800 entirely. */
			uint32_t opts = phost->LastLoadImageOptions;
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
			/* OPT_TRUECOLOR / OPT_YCBCR JPEG outputs exist on BT820+ only;
			the identifiers are hidden from older single-target header sets. */
			if (opts & OPT_TRUECOLOR)
				*format = ARGB8;
			else if (opts & OPT_YCBCR)
				*format = YCBCR;
			else
#endif
			if (opts & OPT_MONO)
				*format = L8;
			else
				*format = RGB565;
		}
	}

	return true;
}

/* Async variant of EVE_CoCmd_getImage_format. Same backwards-compat path
 * via EVE_PNG_FORMAT_SCRATCH for pre-BT817 chips. */
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_getImage_format_async(EVE_HalContext *phost)
{
#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_GETIMAGE, 0))
		return EVE_CMD_PROMISE_INVALID;
#endif
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT817)
	if (EVE_CHIPID >= EVE_BT817)
	{
		EVE_Cmd_startFunc(phost);
		EVE_Cmd_wr32(phost, CMD_GETIMAGE);
		EVE_Cmd_moveWp(phost, 4); /* Skip source address */
		EVE_CmdPromise promise = EVE_Cmd_rdAsync(phost); /* Get promise for format */
		EVE_Cmd_moveWp(phost, 4 * 3); /* Skip w, h, palette */
		EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
		if (!EVE_Cmd_waitFlush(phost))
			eve_debug_break();
#endif

		return promise;
	}
	else
#endif
	{
		/* For older chips (FT81X / BT88X / BT81X) the PNG format scratch
		 * is at the chip-specific EVE_PNG_FORMAT_SCRATCH address. */
		return EVE_CoCmd_regRead_async(phost, EVE_PNG_FORMAT_SCRATCH);
	}
}

EVE_HAL_EXPORT bool EVE_CoCmd_loadImage_progMem(EVE_HalContext *phost, uint32_t dst, eve_progmem_const uint8_t *src, uint32_t size, uint32_t *format)
{
	return EVE_CoCmd_loadImage_progMem_ex(phost, dst, src, size, format, OPT_NODL);
}

EVE_HAL_EXPORT bool EVE_CoCmd_loadImage_progMem_ex(EVE_HalContext *phost, uint32_t dst, eve_progmem_const uint8_t *src, uint32_t size, uint32_t *format, uint32_t options)
{
	/* OPT_MEDIAFIFO routes the JPEG/PNG payload through a RAM_G ring buffer
	 * instead of the cocmd FIFO, defending against malformed/malicious image
	 * input that could otherwise hide coprocessor commands past the decoder's
	 * end-of-stream marker. Caller must EVE_MediaFifo_set first. */
	if (EVE_CHIPID < EVE_BT815)
	{
		options &= ~OPT_MEDIAFIFO;
	}
	const bool useMediaFifo = false;
	if ((options & OPT_MEDIAFIFO) && !useMediaFifo)
	{
		eve_printf_debug("OPT_MEDIAFIFO requested but media fifo unavailable (caller must EVE_MediaFifo_set first)\n");
		return false;
	}

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_LOADIMAGE, dst))
		return false;
#endif

	if (!EVE_Cmd_waitFlush(phost))
		return false; /* Coprocessor must be ready */
	/* Cache the options so EVE_CoCmd_getImage_format can derive the JPEG
	 * output format post-load without poking chip-internal registers. */
	phost->LastLoadImageOptions = options;
#if EVE_SUPPORT_CHIPID_RANGE(EVE_FT810, EVE_BT817)
	/* FT81X / BT88X / BT81X: prime the chip-specific PNG-format scratch
	 * (EVE_PNG_FORMAT_SCRATCH) so the post-load read can tell PNG (scratch
	 * overwritten with the emitted format) from JPEG (scratch untouched).
	 * FT800 has no PNG decoder; BT817+ uses CMD_GETIMAGE. */
	if (EVE_CHIPID >= EVE_FT810 && EVE_CHIPID < EVE_BT817)
		EVE_Hal_wr32(phost, EVE_PNG_FORMAT_SCRATCH, 0xFFFFFFFFu);
#endif
	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_LOADIMAGE);
	EVE_Cmd_wr32(phost, dst);
	EVE_Cmd_wr32(phost, options);
	EVE_Cmd_wrProgMem(phost, src, (size + 3) & ~0x3UL);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	if (!EVE_Cmd_waitFlush(phost))
		return false; /* Image failed to load */

	return EVE_CoCmd_getImage_format(phost, format);
}

EVE_HAL_EXPORT bool EVE_CoCmd_getProps(EVE_HalContext *phost, uint32_t *ptr, uint32_t *w, uint32_t *h)
{
	uint16_t resAddr;

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_GETPROPS, 0))
		return false;
#endif

	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_GETPROPS);
	resAddr = EVE_Cmd_moveWp(phost, 12);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	/* Read result */
	if (ptr || w || h)
	{
		if (!EVE_Cmd_waitFlush(phost))
			return false;
		if (ptr)
			*ptr = EVE_Hal_rd32(phost, RAM_CMD + resAddr);
		if (w)
			*w = EVE_Hal_rd32(phost, RAM_CMD + resAddr + 4);
		if (h)
			*h = EVE_Hal_rd32(phost, RAM_CMD + resAddr + 8);
	}
	return true;
}

EVE_HAL_EXPORT EVE_GetPropsPromise EVE_CoCmd_getProps_async(EVE_HalContext *phost)
{
	EVE_GetPropsPromise promises;
#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_GETPROPS, 0))
	{
		promises.ptr = EVE_CMD_PROMISE_INVALID;
		promises.w = EVE_CMD_PROMISE_INVALID;
		promises.h = EVE_CMD_PROMISE_INVALID;
		return promises;
	}
#endif
	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_GETPROPS);
	promises.ptr = EVE_Cmd_rdAsync(phost);
	promises.w = EVE_Cmd_rdAsync(phost);
	promises.h = EVE_Cmd_rdAsync(phost);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	return promises;
}



/*********************************************************************/


/* end of file */
