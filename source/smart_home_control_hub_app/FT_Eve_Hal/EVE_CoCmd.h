/**
 * @file EVE_CoCmd.h
 * @brief EVE's co-processor commmands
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

#ifndef EVE_CO_CMD__H
#define EVE_CO_CMD__H

#include "EVE_HalDefs.h"
#include "EVE_GpuDefs.h"

/*
Commands are organized as follows:
 - System commands
 - I/O commands
 - Render state commands
 - Widget rendering commands
 - Complex widget commands
 */

#ifndef ESD_FUNCTION
#define ESD_FUNCTION(name, ...)
#endif
#ifndef ESD_RENDER
#define ESD_RENDER(name, ...)
#endif
#ifndef ESD_PARAMETER
#define ESD_PARAMETER(name, ...)
#endif

/** Change to `eve_pragma_error` to strictly disable use of unsupported commands */
#define EVE_COCMD_UNSUPPORTED(cmd, res) eve_pragma_warning("Coprocessor command " #cmd " is not supported on this platform")(res)

/**********************************************************************
***********************************************************************
**********************************************************************/

/* External definitions */
EVE_HAL_EXPORT bool EVE_Cmd_wr32(EVE_HalContext *phost, uint32_t value);

/** @name Reusable templates for basic commands to save on compiled code space
 * d: uint32_t, w: uint16_t
 * z: nul-terminated string, z_s: nul-terminated string with known length
 */
/** @{ */
EVE_HAL_EXPORT void EVE_CoCmd_d(EVE_HalContext *phost, uint32_t cmd);
EVE_HAL_EXPORT void EVE_CoCmd_dd(EVE_HalContext *phost, uint32_t cmd, uint32_t d0);
EVE_HAL_EXPORT void EVE_CoCmd_ddd(EVE_HalContext *phost, uint32_t cmd, uint32_t d0, uint32_t d1);
EVE_HAL_EXPORT void EVE_CoCmd_dddd(EVE_HalContext *phost, uint32_t cmd, uint32_t d0, uint32_t d1, uint32_t d2);
EVE_HAL_EXPORT void EVE_CoCmd_ddddd(EVE_HalContext *phost, uint32_t cmd, uint32_t d0, uint32_t d1, uint32_t d2, uint32_t d3);
EVE_HAL_EXPORT void EVE_CoCmd_dddddd(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint32_t d1, uint32_t d2, uint32_t d3, uint32_t d4);
EVE_HAL_EXPORT void EVE_CoCmd_ddww(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint16_t w1, uint16_t w2);
EVE_HAL_EXPORT void EVE_CoCmd_ddwwd(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint16_t w1, uint16_t w2, uint32_t d3);
EVE_HAL_EXPORT void EVE_CoCmd_ddwwz(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint16_t w1, uint16_t w2, const char *s);
EVE_HAL_EXPORT void EVE_CoCmd_ddwwz_s(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint16_t w1, uint16_t w2, const char *s, uint32_t len);
EVE_HAL_EXPORT void EVE_CoCmd_ddwww(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint16_t w1, uint16_t w2, uint16_t w3);
EVE_HAL_EXPORT void EVE_CoCmd_dddwwww(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint32_t d1,
    uint16_t w2, uint16_t w3, uint16_t w4, uint16_t w5);
EVE_HAL_EXPORT void EVE_CoCmd_dww(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1);
EVE_HAL_EXPORT void EVE_CoCmd_dwwdd(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint32_t d2, uint32_t d3);
EVE_HAL_EXPORT void EVE_CoCmd_dwwdwwd(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint32_t d2,
    uint16_t w3, uint16_t w4, uint32_t d5);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwdw(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3,
    uint32_t d4, uint16_t w5);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwdww(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3,
    uint32_t d4, uint16_t w5, uint16_t w6);
EVE_HAL_EXPORT void EVE_CoCmd_dwwww(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwww(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3, uint16_t w4);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwd(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3, uint32_t d4);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwww(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3, uint16_t w4, uint16_t w5);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwwwd(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3,
    uint16_t w4, uint16_t w5, uint32_t d6);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwwww(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3,
    uint16_t w4, uint16_t w5, uint16_t w6);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwwwww(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3,
    uint16_t w4, uint16_t w5, uint16_t w6, uint16_t w7);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwwwz(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3,
    uint16_t w4, uint16_t w5, const char *s);
EVE_HAL_EXPORT void EVE_CoCmd_dwwwwwwz_s(EVE_HalContext *phost, uint32_t cmd,
    uint16_t w0, uint16_t w1, uint16_t w2, uint16_t w3,
    uint16_t w4, uint16_t w5, const char *s, uint32_t len);
EVE_HAL_EXPORT void EVE_CoCmd_ddwwwwdd(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint16_t w1, uint16_t w2, uint16_t w3, uint16_t w4,
    uint32_t d5, uint32_t d6);
EVE_HAL_EXPORT void EVE_CoCmd_ddwwwwddd(EVE_HalContext *phost, uint32_t cmd,
    uint32_t d0, uint16_t w1, uint16_t w2, uint16_t w3, uint16_t w4,
    uint32_t d5, uint32_t d6, uint32_t d7);
/** @} */

/** @brief Write a display list instruction.
 * \n Example: EVE_CoCmd_dl(DISPLAY());
 *
 * NOTE: It is advised to use the EVE_CoDl_...(...) series of inline functions instead of this,
 * as it ensures forward and backwards compatibility, and EVE_CoDl_ functions apply
 * some optimizations to reduce the display list.
 *
 * WARNING: If you combine EVE_CoDl_ with calling EVE_CoCmd_dl directly, you must ensure that
 * either you do not modify any state that is cached by EVE_CoDl_, or you operate inside a
 * SAVE_CONTEXT/RESTORE_CONTEXT block.
 *
 * @param phost Pointer to Hal context
 * @param dl display list instruction
 */
static inline void EVE_CoCmd_dl(EVE_HalContext *phost, uint32_t dl)
{
	EVE_CoCmd_d(phost, dl);
}

#define EVE_MULTI_TARGET_CHECK(cmd, condition)
#define EVE_MULTI_TARGET_CHECK_RETURN(cmd, condition, res)

EVE_HAL_EXPORT void EVE_CoDlImpl_resetDlState(EVE_HalContext *phost);
EVE_HAL_EXPORT void EVE_CoDlImpl_resetCoState(EVE_HalContext *phost);

#define EVE_CO_SCRATCH_HANDLE (15)

/**********************************************************************
***********************************************************************
**********************************************************************/

/**
 * @brief Send CMD_DLSTART: start a new display list
 *
 * Resets the display-list write pointer so the coprocessor begins emitting
 * subsequent commands at offset 0 of RAM_DL.
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_dlStart(EVE_HalContext *phost)
{
	EVE_CoCmd_d(phost, CMD_DLSTART);
	EVE_CoDlImpl_resetDlState(phost);
}

/**
 * @brief Send CMD_SWAP: finish the current display list and queue the swap
 *
 * Pre-BT820: blocks the coprocessor until the next vertical blank, at which
 * point the display list bank swaps and scanout starts on the new frame.
 * BT820: queues the swap; pair with CMD_GRAPHICSFINISH if the host needs to
 * wait for the render engine to drain.
 *
 * @param phost
 */
static inline void EVE_CoCmd_swap(EVE_HalContext *phost)
{
	EVE_CoCmd_d(phost, CMD_SWAP);
}

ESD_FUNCTION(EVE_CoCmd_interrupt, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(ms, Type = int32_t, Default = 0)
/**
 * @brief Send CMD_INTERRUPT: trigger a host interrupt after a delay
 *
 * Schedules INT_CMDFLAG to fire `ms` milliseconds after the coprocessor
 * processes this command. Used to wake the host from a sleep.
 *
 * @param phost Pointer to Hal context
 * @param ms Delay before interrupt triggers, in milliseconds. The interrupt is guaranteed not to fire before this delay. If ms is zero, the interrupt fires immediately
 */
static inline void EVE_CoCmd_interrupt(EVE_HalContext *phost, uint32_t ms)
{
	EVE_CoCmd_dd(phost, CMD_INTERRUPT, ms);
}

/**
 * @brief Send CMD_COLDSTART: reset coprocessor state to power-on defaults
 *
 * Resets widget colors, scratch handle, base, fill width, font cache, and
 * other coprocessor-side state without rebooting the chip.
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_coldStart(EVE_HalContext *phost)
{
	EVE_CoCmd_d(phost, CMD_COLDSTART);
	EVE_CoDlImpl_resetCoState(phost);
}

/**
 * @brief Send CMD_GETMATRIX: read back the current bitmap transform matrix
 *
 * Blocking call: waits for the coprocessor to evaluate the matrix and writes
 * the six 32-bit s15.8 coefficients (a..f) to `m`.
 *
 * @param phost Pointer to Hal context
 * @param m output parameters; 6 values; written with matrix coeffcients a, b, c, d, e, f
 */
EVE_HAL_EXPORT bool EVE_CoCmd_getMatrix(EVE_HalContext *phost, int32_t *m);

/** @brief Structure to hold promises for CMD_GETMATRIX results (6 matrix coefficients) */
typedef struct EVE_GetMatrixPromise
{
	EVE_CmdPromise a;
	EVE_CmdPromise b;
	EVE_CmdPromise c;
	EVE_CmdPromise d;
	EVE_CmdPromise e;
	EVE_CmdPromise f;
} EVE_GetMatrixPromise;

/**
 * @brief Async variant of CMD_GETMATRIX
 * @param phost Pointer to Hal context
 * @return EVE_GetMatrixPromise Structure containing promises for matrix coefficients a, b, c, d, e, f
 */
EVE_HAL_EXPORT EVE_GetMatrixPromise EVE_CoCmd_getMatrix_async(EVE_HalContext *phost);

/**
 * @brief CMD_SETROTATE
 *
 * @param phost Pointer to Hal context
 * @param r new rotation value 0-7
 */
EVE_HAL_EXPORT void EVE_CoCmd_setRotate(EVE_HalContext *phost, uint32_t r);


#define EVE_CoCmd_sync(phost) EVE_COCMD_UNSUPPORTED(CMD_SYNC, false)



#define EVE_CoCmd_clearCache(phost) EVE_COCMD_UNSUPPORTED(CMD_CLEARCACHE, false)
#define EVE_CoCmd_nop(phost) EVE_COCMD_UNSUPPORTED(CMD_NOP, false)



#define EVE_CoCmd_hsf(phost, hsf) EVE_COCMD_UNSUPPORTED(CMD_HSF, false)
#define EVE_CoCmd_apiLevel(phost, level) EVE_COCMD_UNSUPPORTED(CMD_APILEVEL, false)



#define EVE_CoCmd_wait(phost, us) EVE_COCMD_UNSUPPORTED(CMD_WAIT, false)
#define EVE_CoCmd_return(phost) EVE_COCMD_UNSUPPORTED(CMD_RETURN, false)
#define EVE_CoCmd_callList(phost, a) EVE_COCMD_UNSUPPORTED(CMD_CALLLIST, false)
#define EVE_CoCmd_newList(phost, a) EVE_COCMD_UNSUPPORTED(CMD_NEWLIST, false)
#define EVE_CoCmd_endList(phost) EVE_COCMD_UNSUPPORTED(CMD_ENDLIST, false)


/*********************************************************************/


#define EVE_CoCmd_copyList(phost, dst) EVE_COCMD_UNSUPPORTED(CMD_COPYLIST, false)
#define EVE_CoCmd_renderTarget(phost, dst, fmt, w, h) EVE_COCMD_UNSUPPORTED(CMD_RENDERTARGET, false)


/*********************************************************************/


#define EVE_CoCmd_pclkFreq(phost, ftarget, rounding) EVE_COCMD_UNSUPPORTED(CMD_PCLKFREQ, 0)
#define EVE_CoCmd_pclkFreq_async(phost, ftarget, rounding) EVE_COCMD_UNSUPPORTED(CMD_PCLKFREQ, EVE_CMD_PROMISE_INVALID)


/**********************************************************************
***********************************************************************
**********************************************************************/

/**
 * @brief Send CMD_MEMCRC: compute CRC-32 over a region of EVE memory
 *
 * Blocking call. The coprocessor scans `num` bytes starting at `ptr` and
 * writes the resulting CRC-32 back to host via *result.
 *
 * @param phost Pointer to Hal context
 * @param ptr starting address of the memory block
 * @param num number of bytes in the source memory block
 * @param result output parameter; written with the CRC-32 after command execution
 * @return bool Returns false in case of error
 */
EVE_HAL_EXPORT bool EVE_CoCmd_memCrc(EVE_HalContext *phost, uint32_t ptr, uint32_t num, uint32_t *result);

/**
 * @brief Async variant of CMD_MEMCRC
 * @param phost Pointer to Hal context
 * @param ptr starting address of the memory block
 * @param num number of bytes in the source memory block
 * @return EVE_CmdPromise Promise handle for reading CRC-32 result later
 */
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_memCrc_async(EVE_HalContext *phost, uint32_t ptr, uint32_t num);

/**
 * @brief Send CMD_REGREAD: read a 32-bit register through the coprocessor
 *
 * Blocking call. Lets the coprocessor sample the register value in-order with
 * the rest of the FIFO, then returns it to the host via *result.
 *
 * @param phost Pointer to Hal context
 * @param ptr address of register to read
 * @param result output parameter; written with the register value
 * @return bool Returns false in case of error
 */
EVE_HAL_EXPORT bool EVE_CoCmd_regRead(EVE_HalContext *phost, uint32_t ptr, uint32_t *result);

/**
 * @brief Async variant of CMD_REGREAD
 * @param phost Pointer to Hal context
 * @param ptr address of register to read
 * @return EVE_CmdPromise Promise handle for reading result later
 */
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_regRead_async(EVE_HalContext *phost, uint32_t ptr);

/**
 * @brief Send CMD_MEMWRITE: stream inline bytes into EVE memory
 *
 * You must write the specified number of bytes using one
 * or more of any EVE_Cmd_wr... function call after calling this command,
 * and pad the written data to align at 4 bytes.
 *
 * @param phost Pointer to Hal context
 * @param ptr Destination on RAM_G
 * @param num number of bytes to copy
 */
static inline void EVE_CoCmd_memWrite(EVE_HalContext *phost, uint32_t ptr, uint32_t num)
{
	EVE_CoCmd_ddd(phost, CMD_MEMWRITE, ptr, num);
}

/**
 * @brief Send CMD_MEMWRITE, followed by a single 32-bit value.
 *
 * Convenience function to write one 32-bit value through the coprocessor.
 * Useful in combination with EVE_Cmd_waitRead32 to add synchronization points into the command buffer.
 *
 * @param phost Pointer to Hal context
 * @param ptr Destination on RAM_G
 * @param value Value to write
 */
static inline void EVE_CoCmd_memWrite32(EVE_HalContext *phost, uint32_t ptr, uint32_t value)
{
	EVE_CoCmd_dddd(phost, CMD_MEMWRITE, ptr, 4, value);
}

ESD_FUNCTION(EVE_CoCmd_memSet, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(ptr, Type = uint32_t, Default = 0) /* MEMORY_ADDRESS */
ESD_PARAMETER(value, Type = uint32_t, Default = 0)
ESD_PARAMETER(num, Type = uint32_t, Default = 0) /* MEMORY_ADDRESS */
/**
 * @brief Send CMD_MEMSET: fill a region of EVE memory with a byte value
 *
 * @param phost Pointer to Hal context
 * @param ptr starting address of the memory block
 * @param value value to be written to memory
 * @param num number of bytes in the memory block
 */
static inline void EVE_CoCmd_memSet(EVE_HalContext *phost, uint32_t ptr, uint32_t value, uint32_t num)
{
	EVE_CoCmd_dddd(phost, CMD_MEMSET, ptr, value, num);
}

ESD_FUNCTION(EVE_CoCmd_memZero, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(ptr, Type = uint32_t, Default = 0) /* MEMORY_ADDRESS */
ESD_PARAMETER(num, Type = uint32_t, Default = 0) /* MEMORY_ADDRESS */
/**
 * @brief Send CMD_MEMZERO: fill a region of EVE memory with zeroes
 *
 * @param phost Pointer to Hal context
 * @param ptr Destination on RAM_G
 * @param num number of bytes to clear
 */
static inline void EVE_CoCmd_memZero(EVE_HalContext *phost, uint32_t ptr, uint32_t num)
{
	EVE_CoCmd_ddd(phost, CMD_MEMZERO, ptr, num);
}

ESD_FUNCTION(EVE_CoCmd_memCpy, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(dest, Type = uint32_t, Default = 0) /* MEMORY_ADDRESS */
ESD_PARAMETER(src, Type = uint32_t, Default = 0) /* MEMORY_ADDRESS */
ESD_PARAMETER(num, Type = uint32_t, Default = 0) /* MEMORY_ADDRESS */
/**
 * @brief Send CMD_MEMCPY: copy bytes within EVE memory
 *
 * @param phost Pointer to Hal context
 * @param dest address of the destination memory block
 * @param src address of the source memory block
 * @param num number of bytes to copy
 */
static inline void EVE_CoCmd_memCpy(EVE_HalContext *phost, uint32_t dest, uint32_t src, uint32_t num)
{
	EVE_CoCmd_dddd(phost, CMD_MEMCPY, dest, src, num);
}

ESD_FUNCTION(EVE_CoCmd_append, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(ptr, Type = uint32_t, Default = 0) /* MEMORY_ADDRESS */
ESD_PARAMETER(num, Type = uint32_t, Default = 0, Min = 0, Max = 2048)
/**
 * @brief Send CMD_APPEND: append a precompiled DL fragment to the current frame
 *
 * Copies `num` bytes of display-list commands from EVE memory at `ptr` into
 * the active display list. Useful as a poor-man's display-list cache.
 *
 * @param phost  Pointer to Hal context
 * @param ptr Start of source commands in main memory
 * @param num Number of bytes to copy. This must be a multiple of 4
 */
static inline void EVE_CoCmd_append(EVE_HalContext *phost, uint32_t ptr, uint32_t num)
{
	EVE_CoCmd_ddd(phost, CMD_APPEND, ptr, num);
}

/*********************************************************************/


#define EVE_CoCmd_apbRead(phost, dest, addr) EVE_COCMD_UNSUPPORTED(CMD_APBREAD, false)
#define EVE_CoCmd_apbWrite(phost, addr, v) EVE_COCMD_UNSUPPORTED(CMD_APBWRITE, false)
#define EVE_CoCmd_regWrite(phost, dst, value) EVE_COCMD_UNSUPPORTED(CMD_REGWRITE, false)
#define EVE_CoCmd_result(phost, dst) EVE_COCMD_UNSUPPORTED(CMD_RESULT, false)
#define EVE_CoCmd_waitChange(phost, a) EVE_COCMD_UNSUPPORTED(CMD_WAITCHANGE, false)
#define EVE_CoCmd_waitCond(phost, a, func, ref, mask) EVE_COCMD_UNSUPPORTED(CMD_WAITCOND, false)
#define EVE_CoCmd_workArea(phost, ptr) EVE_COCMD_UNSUPPORTED(CMD_WORKAREA, false)
#define EVE_CoCmd_fence(phost) EVE_COCMD_UNSUPPORTED(CMD_FENCE, false)
#define EVE_CoCmd_skipCond(phost, a, func, ref, mask, num) EVE_COCMD_UNSUPPORTED(CMD_SKIPCOND, false)


/*********************************************************************/

/**
 * @brief Send CMD_SNAPSHOT: capture the screen as an ARGB4 bitmap
 *
 * Reads back the currently displayed image into RAM_G at `ptr` so it can be
 * referenced by subsequent BITMAP_SOURCE commands.
 *
 * @param phost Pointer to Hal context
 * @param ptr Snapshot destination address, in RAM_G
 */
static inline void EVE_CoCmd_snapshot(EVE_HalContext *phost, uint32_t ptr)
{
	EVE_CoCmd_dd(phost, CMD_SNAPSHOT, ptr);
}

/**
 * @brief Send CMD_INFLATE. Data must follow this command
 *
 * @param phost Pointer to Hal context
 * @param ptr Destination address
 */
static inline void EVE_CoCmd_inflate(EVE_HalContext *phost, uint32_t ptr)
{
	{
		EVE_CoCmd_dd(phost, CMD_INFLATE_COMPATIBILITY, ptr);
	}
}

/**
 * @brief Inflates data from program memory to RAM_G
 *
 * @param phost Pointer to Hal context
 * @param dst Image address
 * @param src Desination on RAM_G
 * @param size size of `src` in bytes
 * @return Returns false on coprocessor fault
 */
EVE_HAL_EXPORT bool EVE_CoCmd_inflate_progMem(EVE_HalContext *phost, uint32_t dst, eve_progmem_const uint8_t *src, uint32_t size);

/**
 * @brief Inflates data from program memory to RAM_G with options
 *
 * Pass OPT_MEDIAFIFO in options to route the deflate payload through a RAM_G
 * media fifo (caller must EVE_MediaFifo_set first) instead of the cocmd FIFO.
 * Defends against malformed/malicious compressed input that could hide
 * coprocessor commands past the decoder's end-of-stream marker.
 * OPT_MEDIAFIFO with CMD_INFLATE requires BT820+; pre-BT820 callers passing
 * OPT_MEDIAFIFO get a debug warning and false return.
 */
EVE_HAL_EXPORT bool EVE_CoCmd_inflate_progMem_ex(EVE_HalContext *phost, uint32_t dst, eve_progmem_const uint8_t *src, uint32_t size, uint32_t options);

/**
 * @brief Get the end memory address of data inflated by CMD_INFLATE
 *
 * @param phost Pointer to Hal context
 * @param result memory address
 */
EVE_HAL_EXPORT bool EVE_CoCmd_getPtr(EVE_HalContext *phost, uint32_t *result);

/**
 * @brief Async variant of CMD_GETPTR
 * @param phost Pointer to Hal context
 * @return EVE_CmdPromise Promise handle for reading memory address later
 */
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_getPtr_async(EVE_HalContext *phost);

/**
 * @brief Send CMD_LOADIMAGE. Data must follow this command
 *
 * @param phost Pointer to Hal context
 * @param ptr Destination address
 * @param options Command option
 */
static inline void EVE_CoCmd_loadImage(EVE_HalContext *phost, uint32_t ptr, uint32_t options)
{
	EVE_CoCmd_ddd(phost, CMD_LOADIMAGE, ptr, options);
}

/**
 * @brief Send CMD_GETIMAGE: format-only variant with pre-BT817 fallback
 *
 * Reads back just the EVE bitmap format of the most recently loaded image.
 * On BT817+ this uses CMD_GETIMAGE; on older chips it falls back to reading
 * the format directly from the chip-specific coprocessor scratch register
 * (EVE_PNG_FORMAT_SCRATCH — 0x3097E8 on FT81X / BT81X, 0x3097E4 on BT88X).
 *
 * @param phost Pointer to Hal context
 * @param format Output: EVE bitmap format identifier
 * @return false on coprocessor error
 */
EVE_HAL_EXPORT bool EVE_CoCmd_getImage_format(EVE_HalContext *phost, uint32_t *format);

/**
 * @brief Async variant of CMD_GETPROPS - format only
 * @param phost Pointer to Hal context
 * @return EVE_CmdPromise Promise handle for reading format later
 */
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_getImage_format_async(EVE_HalContext *phost);

/**
 * @brief Load image from program memory
 *
 * @param phost Pointer to Hal context
 * @param dst Image address
 * @param src Desination on RAM_G
 * @param size size of `src` in bytes
 * @param format Output parameter format returns loaded bitmap format on success
 * @return bool Returns false on coprocessor fault
 */
EVE_HAL_EXPORT bool EVE_CoCmd_loadImage_progMem(EVE_HalContext *phost, uint32_t dst, eve_progmem_const uint8_t *src, uint32_t size, uint32_t *format);

/**
 * @brief Load image from program memory with explicit options
 *
 * Pass OPT_MEDIAFIFO in options to route the JPEG/PNG payload through a RAM_G
 * media fifo (caller must EVE_MediaFifo_set first) instead of the cocmd FIFO.
 * Defends against malformed/malicious image input that could hide coprocessor
 * commands past the decoder's end-of-stream marker. Other options (OPT_NODL etc.)
 * are passed through to CMD_LOADIMAGE.
 */
EVE_HAL_EXPORT bool EVE_CoCmd_loadImage_progMem_ex(EVE_HalContext *phost, uint32_t dst, eve_progmem_const uint8_t *src, uint32_t size, uint32_t *format, uint32_t options);

/**
 * @brief Get the image properties decompressed by CMD_LOADIMAGE
 *
 * @param phost Pointer to Hal context
 * @param ptr Source address of bitmap
 * @param w Width of bitmap, in pixels
 * @param h Height of bitmap, in pixels
 * @return bool Returns false on coprocessor fault
 */
EVE_HAL_EXPORT bool EVE_CoCmd_getProps(EVE_HalContext *phost, uint32_t *ptr, uint32_t *w, uint32_t *h);

/** @brief Structure to hold promises for CMD_GETPROPS results */
typedef struct EVE_GetPropsPromise
{
	EVE_CmdPromise ptr;
	EVE_CmdPromise w;
	EVE_CmdPromise h;
} EVE_GetPropsPromise;

/**
 * @brief Async variant of CMD_GETPROPS
 * @param phost Pointer to Hal context
 * @return EVE_GetPropsPromise Structure containing promises for ptr, w, and h results
 */
EVE_HAL_EXPORT EVE_GetPropsPromise EVE_CoCmd_getProps_async(EVE_HalContext *phost);

/*********************************************************************/


#define EVE_CoCmd_textDim(phost, dimensions, font, options, s) EVE_COCMD_UNSUPPORTED(CMD_TEXTDIM, false)
#define EVE_CoCmd_textDim_s(phost, dimensions, font, options, s, len) EVE_COCMD_UNSUPPORTED(CMD_TEXTDIM, false)


/*********************************************************************/


#define EVE_CoCmd_snapshot2(phost, fmt, ptr, x, y, w, h) EVE_COCMD_UNSUPPORTED(CMD_SNAPSHOT2, false)
#define EVE_CoCmd_mediaFifo(phost, ptr, size) EVE_COCMD_UNSUPPORTED(CMD_MEDIAFIFO, false)
#define EVE_CoCmd_videoStart(phost) EVE_COCMD_UNSUPPORTED(CMD_VIDEOSTART, false)
#define EVE_CoCmd_videoFrame(phost, dst, ptr) EVE_COCMD_UNSUPPORTED(CMD_VIDEOFRAME, false)


#define FLASH_ERROR_NOTATTACHED 0xE001
#define FLASH_ERROR_HEADERMISSING 0xE002
#define FLASH_ERROR_HEADERCRCFAILED 0xE003
#define FLASH_ERROR_FIRMWAREMISMATCH 0xE004
#define FLASH_ERROR_FULLSPEEDFAILED 0xE005


#define EVE_CoCmd_flashErase(phost) EVE_COCMD_UNSUPPORTED(CMD_FLASHERASE, false)
#define EVE_CoCmd_flashErase_flush(phost) EVE_COCMD_UNSUPPORTED(CMD_FLASHERASE, false)
#define EVE_CoCmd_flashWrite(phost, ptr, num) EVE_COCMD_UNSUPPORTED(CMD_FLASHWRITE, false)
#define EVE_CoCmd_flashRead(phost, dest, src, num) EVE_COCMD_UNSUPPORTED(CMD_FLASHREAD, false)
#define EVE_CoCmd_flashRead_flush(phost, dest, src, num) EVE_COCMD_UNSUPPORTED(CMD_FLASHREAD, false)
#define EVE_CoCmd_flashUpdate(phost, dest, src, num) EVE_COCMD_UNSUPPORTED(CMD_FLASHUPDATE, false)
#define EVE_CoCmd_flashDetach(phost) EVE_COCMD_UNSUPPORTED(CMD_FLASHDETACH, false)
#define EVE_CoCmd_flashAttach(phost) EVE_COCMD_UNSUPPORTED(CMD_FLASHATTACH, 0)
#define EVE_CoCmd_flashFast(phost, result) EVE_COCMD_UNSUPPORTED(CMD_FLASHFAST, 0)
#define EVE_CoCmd_flashSpiDesel(phost) EVE_COCMD_UNSUPPORTED(CMD_FLASHSPIDESEL, false)
#define EVE_CoCmd_flashSpiTx(phost, num) EVE_COCMD_UNSUPPORTED(CMD_FLASHSPITX, false)
#define EVE_CoCmd_flashSpiRx(phost, ptr, num) EVE_COCMD_UNSUPPORTED(CMD_FLASHSPIRX, false)
#define EVE_CoCmd_flashSource(phost, ptr) EVE_COCMD_UNSUPPORTED(CMD_FLASHSOURCE, false)
#define EVE_CoCmd_appendF(phost, ptr, num) EVE_COCMD_UNSUPPORTED(CMD_APPENDF, false)
#define EVE_CoCmd_videoStartF(phost) EVE_COCMD_UNSUPPORTED(CMD_VIDEOSTARTF, false)
#define EVE_CoCmd_loadImage_flash(phost, dst, src, format) EVE_COCMD_UNSUPPORTED(CMD_FLASHSOURCE, false)
#define EVE_CoCmd_loadImage_flash_ex(phost, dst, src, options, format, source, width, height, palette) EVE_COCMD_UNSUPPORTED(CMD_FLASHSOURCE, false)
#define EVE_CoCmd_inflate_flash(phost, dst, src, format) EVE_COCMD_UNSUPPORTED(CMD_FLASHSOURCE, false)
#define EVE_CoCmd_inflate_flash_ex(phost, dst, src, options) EVE_COCMD_UNSUPPORTED(CMD_FLASHSOURCE, false)



#define EVE_CoCmd_inflate2(phost, ptr, options) EVE_COCMD_UNSUPPORTED(CMD_INFLATE2, false)



#define EVE_CoCmd_getImage(phost, source, fmt, w, h, palette) EVE_COCMD_UNSUPPORTED(CMD_GETIMAGE, false)
#define EVE_CoCmd_getImage_async(phost, source, fmt, w, h, palette) EVE_COCMD_UNSUPPORTED(CMD_GETIMAGE, EVE_CMD_PROMISE_INVALID)



#define EVE_CoCmd_fontCache(phost, font, ptr, num) EVE_COCMD_UNSUPPORTED(CMD_FONTCACHE, false)
#define EVE_CoCmd_fontCacheQuery(phost, total, used) EVE_COCMD_UNSUPPORTED(CMD_FONTCACHEQUERY, false)
#define EVE_CoCmd_fontCacheQuery_async(phost, total, used) EVE_COCMD_UNSUPPORTED(CMD_FONTCACHEQUERY, (EVE_FontCacheQueryPromise) { EVE_CMD_PROMISE_INVALID })


/**********************************************************************
***********************************************************************
**********************************************************************/

ESD_FUNCTION(EVE_CoCmd_bgColor, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(c, Type = esd_rgb32_t, Default = 0) /* COLOR */
/**
 * @brief Send CMD_BGCOLOR: set the widget background color
 *
 * Used by the built-in widgets (button, slider, progress, etc.) for the
 * background plate.
 *
 * @param phost Pointer to Hal context
 * @param c New background color
 */
static inline void EVE_CoCmd_bgColor(EVE_HalContext *phost, uint32_t c)
{
#if EVE_DL_OPTIMIZE
	if (phost->CoBgColor != c)
	{
#endif
		EVE_CoCmd_dd(phost, CMD_BGCOLOR, c);
#if EVE_DL_OPTIMIZE
		phost->CoBgColor = c;
	}
#endif
}

ESD_FUNCTION(EVE_CoCmd_fgColor, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(c, Type = esd_rgb32_t, Default = 0) /* COLOR */
/**
 * @brief Send CMD_FGCOLOR: set the widget foreground color
 *
 * Used by the built-in widgets (button, slider, progress, etc.) for the
 * primary fill / knob.
 *
 * @param phost Pointer to Hal context
 * @param c New foreground color, as a 24-bit RGB number
 */
static inline void EVE_CoCmd_fgColor(EVE_HalContext *phost, uint32_t c)
{
#if EVE_DL_OPTIMIZE
	if (phost->CoFgColor != c)
	{
#endif
		EVE_CoCmd_dd(phost, CMD_FGCOLOR, c);
#if EVE_DL_OPTIMIZE
		phost->CoFgColor = c;
	}
#endif
}

/**
 * @brief Send CMD_BITMAP_TRANSFORM. Blocking call if a pointer is passed to `result`
 *
 * @param phost Pointer to Hal context
 * @param x0 Point X0 screen coordinate, in pixels
 * @param y0 Point Y0 screen coordinate, in pixels
 * @param x1 Point X1 screen coordinate, in pixels
 * @param y1 Point Y1 screen coordinate, in pixels
 * @param x2 Point X2 screen coordinate, in pixels
 * @param y2 Point Y2 screen coordinate, in pixels
 * @param tx0 Point X0 bitmap coordinate, in pixels
 * @param ty0 Point Y0 bitmap coordinate, in pixels
 * @param tx1 Point X1 bitmap coordinate, in pixels
 * @param ty1 Point Y1 bitmap coordinate, in pixels
 * @param tx2 Point X2 bitmap coordinate, in pixels
 * @param ty2 Point Y2 bitmap coordinate, in pixels
 * @param result Optional parameter `result` is set to -1 on success, 0 on failure
 * @return bool Returns false on coprocessor error
 */
EVE_HAL_EXPORT bool EVE_CoCmd_bitmapTransform(EVE_HalContext *phost, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t tx0, int32_t ty0, int32_t tx1, int32_t ty1, int32_t tx2, int32_t ty2, uint16_t *result);

ESD_FUNCTION(EVE_CoCmd_loadIdentity, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
/**
 * @brief Send CMD_LOADIDENTITY: reset the coprocessor matrix to identity
 *
 * Sets the working transform matrix to identity so subsequent CMD_TRANSLATE/
 * CMD_SCALE/CMD_ROTATE start from a clean state. Apply with CMD_SETMATRIX.
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_loadIdentity(EVE_HalContext *phost)
{
	EVE_CoCmd_d(phost, CMD_LOADIDENTITY);

#if EVE_DL_OPTIMIZE
	phost->CoBitmapTransform = false; /* Identity */
#endif
}

ESD_FUNCTION(EVE_CoCmd_translate, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(tx, Type = int32_t, Default = 0)
ESD_PARAMETER(ty, Type = int32_t, Default = 0)
/**
 * @brief Send CMD_TRANSLATE: apply a translation to the coprocessor matrix
 *
 * Multiplies the current working matrix by a translation. Apply with
 * CMD_SETMATRIX to push it to BITMAP_TRANSFORM_*.
 *
 * @param phost Pointer to Hal context
 * @param tx x scale factor, in signed 16.16 bit fixed-point form.
 * @param ty y scale factor, in signed 16.16 bit fixed-point form.
 */
static inline void EVE_CoCmd_translate(EVE_HalContext *phost, int32_t tx, int32_t ty)
{
	EVE_CoCmd_ddd(phost, CMD_TRANSLATE, tx, ty);

#if EVE_DL_OPTIMIZE
	phost->CoBitmapTransform = true;
#endif
}

ESD_FUNCTION(EVE_CoCmd_scale, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(sx, Type = int32_t, Default = 0)
ESD_PARAMETER(sy, Type = int32_t, Default = 0)
/**
 * @brief Send CMD_SCALE: apply a scaling factor to the coprocessor matrix
 *
 * Multiplies the current working matrix by a scale. Apply with CMD_SETMATRIX
 * to push it to BITMAP_TRANSFORM_*.
 *
 * @param phost Pointer to Hal context
 * @param sx x scale factor, in signed 16.16 bit fixed-point form
 * @param sy y scale factor, in signed 16.16 bit fixed-point form
 */
static inline void EVE_CoCmd_scale(EVE_HalContext *phost, int32_t sx, int32_t sy)
{
	EVE_CoCmd_ddd(phost, CMD_SCALE, sx, sy);

#if EVE_DL_OPTIMIZE
	phost->CoBitmapTransform = true;
#endif
}

ESD_FUNCTION(EVE_CoCmd_rotate, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(a, Type = int32_t, Default = 0)
/**
 * @brief Send CMD_ROTATE: apply a rotation to the coprocessor matrix
 *
 * Multiplies the current working matrix by a clockwise rotation around the
 * origin. Apply with CMD_SETMATRIX.
 *
 * @param phost Pointer to Hal context
 * @param a clockwise rotation angle, in units of 1/65536 of a circle
 */
static inline void EVE_CoCmd_rotate(EVE_HalContext *phost, int32_t a)
{
	EVE_CoCmd_dd(phost, CMD_ROTATE, a);

#if EVE_DL_OPTIMIZE
	phost->CoBitmapTransform = true;
#endif
}

ESD_FUNCTION(EVE_CoCmd_setMatrix, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
/**
 * @brief Send CMD_SETMATRIX: write the working matrix to BITMAP_TRANSFORM_*
 *
 * Copies the current coprocessor working matrix (built by CMD_LOADIDENTITY,
 * CMD_TRANSLATE, CMD_SCALE, CMD_ROTATE) into the bitmap transform registers
 * so it takes effect for subsequent draws.
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_setMatrix(EVE_HalContext *phost)
{
#if EVE_DL_OPTIMIZE
	if (phost->CoBitmapTransform || EVE_DL_STATE.BitmapTransform)
	{
		/* Setting matrix can be skipped if both are identity, since it's a no-op */
#endif
		EVE_CoCmd_d(phost, CMD_SETMATRIX);
#if EVE_DL_OPTIMIZE
		EVE_DL_STATE.BitmapTransform = phost->CoBitmapTransform; /* Coprocessor matrix is now written to the display list */
	}
#endif
}

/**
 * @brief Send CMD_SETFONT: bind a font handle to a font descriptor in RAM
 *
 * Loads the font's bitmap-handle/format/size info from a font descriptor
 * structure stored at `ptr` into the given handle slot. On BT820+ this
 * promotes to CMD_SETFONT2 internally.
 *
 * @param phost Pointer to Hal context
 * @param font bitmap handle number, 0-31
 * @param ptr pointer to font description block
 */
static inline void EVE_CoCmd_setFont(EVE_HalContext *phost, uint32_t font, uint32_t ptr)
{
	{
		EVE_CoCmd_ddd(phost, CMD_SETFONT_COMPATIBILITY, font, ptr);
	}
}

ESD_FUNCTION(EVE_CoCmd_gradColor, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(c, Type = esd_rgb32_t, Default = 0) /* COLOR */
/**
 * @brief Send CMD_GRADCOLOR: set the 3D widget highlight color
 *
 * Used by built-in widgets to shade the lit/specular edge of 3D-style chrome.
 *
 * @param phost Pointer to Hal context
 * @param c New highlight gradient color, as a 24-bit RGB number
 */
static inline void EVE_CoCmd_gradColor(EVE_HalContext *phost, uint32_t c)
{
	EVE_CoCmd_dd(phost, CMD_GRADCOLOR, c);
}


#define EVE_CoCmd_setBase(phost, base) EVE_COCMD_UNSUPPORTED(CMD_SETBASE, false)
#define EVE_CoCmd_setFont2(phost, font, ptr, firstchar) EVE_COCMD_UNSUPPORTED(CMD_SETFONT2, false)
#define EVE_CoCmd_setScratch(phost, handle) EVE_COCMD_UNSUPPORTED(CMD_SETSCRATCH, false)
#define EVE_CoCmd_romFont(phost, font, romslot) EVE_COCMD_UNSUPPORTED(CMD_ROMFONT, false)
#define EVE_CoCmd_setBitmap(phost, source, fmt, w, h) EVE_COCMD_UNSUPPORTED(CMD_SETBITMAP, false)



#define EVE_CoCmd_rotateAround(phost, x, y, a, s) EVE_COCMD_UNSUPPORTED(CMD_ROTATEAROUND, false)
#define EVE_CoCmd_resetFonts(phost) EVE_COCMD_UNSUPPORTED(CMD_RESETFONTS, false)
#define EVE_CoCmd_fillWidth(phost, s) EVE_COCMD_UNSUPPORTED(CMD_FILLWIDTH, false)


/*********************************************************************/

ESD_FUNCTION(EVE_CoCmd_saveContext, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
/**
 * @brief Save current graphics state to the state stack
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_saveContext(EVE_HalContext *phost)
{
	uint8_t nextState;
	{
		EVE_CoCmd_dl(phost, SAVE_CONTEXT());
	}
	nextState = (phost->DlStateIndex + 1) & EVE_DL_STATE_STACK_MASK;
	phost->DlState[nextState] = phost->DlState[phost->DlStateIndex];
	phost->DlStateIndex = nextState;
}

ESD_FUNCTION(EVE_CoCmd_restoreContext, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
/**
 * @brief Restore graphics state from the stack
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_restoreContext(EVE_HalContext *phost)
{
	{
		EVE_CoCmd_dl(phost, RESTORE_CONTEXT());
	}
	phost->DlStateIndex = (phost->DlStateIndex - 1) & EVE_DL_STATE_STACK_MASK;
}

/**********************************************************************
***********************************************************************
**********************************************************************/

ESD_FUNCTION(EVE_CoCmd_gradient, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x0, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y0, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(rgb0, Type = esd_rgb32_t, Default = 0) /* COLOR */
ESD_PARAMETER(x1, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y1, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(rgb1, Type = esd_rgb32_t, Default = 0) /* COLOR */
/**
 * @brief Send CMD_GRADIENT: draw a smooth two-point linear gradient
 *
 * Fills the current scissor with a linear gradient interpolating from
 * `rgb0` at (x0,y0) to `rgb1` at (x1,y1).
 *
 * @param phost Pointer to Hal context
 * @param x0 x-coordinate of point 0, in pixels
 * @param y0 y-coordinate of point 0, in pixels
 * @param rgb0 Color of point 0, as a 24-bit RGB number
 * @param x1 x-coordinate of point 1, in pixels
 * @param y1 y-coordinate of point 1, in pixels
 * @param rgb1 Color of point 1
 */
static inline void EVE_CoCmd_gradient(EVE_HalContext *phost, int16_t x0, int16_t y0, uint32_t rgb0, int16_t x1, int16_t y1, uint32_t rgb1)
{
	EVE_CoCmd_dwwdwwd(phost, CMD_GRADIENT, x0, y0, rgb0, x1, y1, rgb1);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

/*********************************************************************/


#define EVE_CoCmd_cGradient(phost, shape, x, y, w, h, rgb0, rgb1) EVE_COCMD_UNSUPPORTED(CMD_CGRADIENT, false)
#define EVE_CoCmd_glow(phost, x, y, w, h) EVE_COCMD_UNSUPPORTED(CMD_GLOW, false)
#define EVE_CoCmd_arc(phost, x, y, r0, r1, a0, a1) EVE_COCMD_UNSUPPORTED(CMD_ARC, false)


/*********************************************************************/

/**
 * @brief Send CMD_TEXT: render a UTF-8 string
 *
 * Variadic variant: when OPT_FORMAT is set, `s` is a printf-style format
 * string and the trailing args are substituted in.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of text base, in pixels
 * @param y y-coordinate of text base, in pixels
 * @param font Font to use for text, 0-31
 * @param options Text option
 * @param s Text string, UTF-8 encoding
 * @param ... Text format
 */
EVE_HAL_EXPORT void EVE_CoCmd_text(EVE_HalContext *phost, int16_t x, int16_t y, int16_t font, uint16_t options, const char *s, ...);

/**
 * @brief Send CMD_TEXT with explicit length (no NUL terminator required)
 *
 * Like EVE_CoCmd_text but takes an explicit byte length, so the string need
 * not be NUL-terminated.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of text base, in pixels
 * @param y y-coordinate of text base, in pixels
 * @param font Font to use for text, 0-31
 * @param options Text option
 * @param s Text string, UTF-8 encoding
 * @param length length of text
 */
EVE_HAL_EXPORT void EVE_CoCmd_text_s(EVE_HalContext *phost, int16_t x, int16_t y, int16_t font, uint16_t options, const char *s, uint32_t length);

ESD_RENDER(EVE_CoCmd_text_ex, Type = void, Category = _GroupHidden, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(font, Type = int16_t, Default = 21, Min = 0, Max = 31) /* BITMAP_HANDLE */
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(bottom, Type = bool, Default = 0)
ESD_PARAMETER(baseLine, Type = int16_t, Default = 0)
ESD_PARAMETER(capsHeight, Type = int16_t, Default = 0)
ESD_PARAMETER(xOffset, Type = int16_t, Default = 0)
ESD_PARAMETER(s, Type = const char *, Default = "Text")
/**
 * @brief Send CMD_TEXT: extended ESD render variant with metric overrides
 *
 * Internal helper used by ESD: lets the app supply explicit baseline / caps
 * height / x-offset values rather than letting the coprocessor read them
 * from the font descriptor. Useful for layout that mixes fonts.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of text base, in pixels
 * @param y y-coordinate of text base, in pixels
 * @param font Font to use for text, 0-31
 * @param options Text option
 * @param bottom If true, y is treated as the baseline rather than the top
 * @param baseLine Distance from top to text baseline, in pixels
 * @param capsHeight Caps height of the font, in pixels
 * @param xOffset Horizontal offset to apply, in pixels
 * @param s Text string, UTF-8 encoding
 */
EVE_HAL_EXPORT void EVE_CoCmd_text_ex(EVE_HalContext *phost, int16_t x, int16_t y, int16_t font, uint16_t options, bool bottom, int16_t baseLine, int16_t capsHeight, int16_t xOffset, const char *s);

/**
 * @brief Send CMD_BUTTON: draw a labelled button widget
 *
 * Renders a 3D-styled rectangle with a centered text label. Use OPT_FLAT for
 * a flat (non-3D) look. Honors the FG/BG/GRAD widget colors.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of button top-left, in pixels
 * @param y y-coordinate of button top-left, in pixels
 * @param w Button width
 * @param h Button height
 * @param font font to use for text, 0-31
 * @param options Font option
 * @param s Button label text, UTF-8 encoding
 * @param ... Format of button label text, like printf
 */
EVE_HAL_EXPORT void EVE_CoCmd_button(EVE_HalContext *phost, int16_t x, int16_t y, int16_t w, int16_t h, int16_t font, uint16_t options, const char *s, ...);

ESD_RENDER(EVE_CoCmd_keys, Type = void, Category = _GroupHidden, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(width, Type = int16_t, Default = 60) /* SCREEN_SIZE */
ESD_PARAMETER(height, Type = int16_t, Default = 40) /* SCREEN_SIZE */
ESD_PARAMETER(font, Type = int16_t, Default = 21, Min = 0, Max = 31) /* BITMAP_HANDLE */
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(s, Type = const char *, Default = "Button")
/**
 * @brief Send CMD_KEYS: draw a row of keypad buttons
 *
 * One button per character of `s`, evenly distributed across the rectangle.
 * Each character is also used as the touch tag, so touches return that ASCII
 * code in REG_TOUCH_TAG.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of keys top-left, in pixels
 * @param y y-coordinate of keys top-left, in pixels
 * @param w Keys width
 * @param h Keys height
 * @param font Font for keys label
 * @param options Drawing option
 * @param s key labels, one character per key
 */
EVE_HAL_EXPORT void EVE_CoCmd_keys(EVE_HalContext *phost, int16_t x, int16_t y, int16_t w, int16_t h, int16_t font, uint16_t options, const char *s);

ESD_RENDER(EVE_CoCmd_progress, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(width, Type = int16_t, Default = 60) /* SCREEN_SIZE */
ESD_PARAMETER(height, Type = int16_t, Default = 40) /* SCREEN_SIZE */
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(val, Type = uint16_t, Default = 0)
ESD_PARAMETER(range, Type = uint16_t, Default = 0)
/**
 * @brief Send CMD_PROGRESS: draw a progress bar widget
 *
 * Fills `val/range` of the rectangle in foreground color over a background
 * track. Use OPT_FLAT to disable the 3D bevel.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of progress bar top-left, in pixels
 * @param y y-coordinate of progress bar top-left, in pixels
 * @param w width of progress bar, in pixels
 * @param h height of progress bar, in pixels
 * @param options Drawing option
 * @param val Displayed value of progresss bar, between 0 and range inclusive
 * @param range Maximum value
 */
static inline void EVE_CoCmd_progress(EVE_HalContext *phost, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t options, uint16_t val, uint16_t range)
{
	EVE_CoCmd_dwwwwwww(phost, CMD_PROGRESS, x, y, w, h, options, val, range);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

ESD_RENDER(EVE_CoCmd_slider, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(width, Type = int16_t, Default = 60) /* SCREEN_SIZE */
ESD_PARAMETER(height, Type = int16_t, Default = 40) /* SCREEN_SIZE */
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(val, Type = uint16_t, Default = 0)
ESD_PARAMETER(range, Type = uint16_t, Default = 0)
/**
 * @brief Send CMD_SLIDER: draw a slider widget
 *
 * Renders a track with a knob at position `val/range`. Like a progress bar,
 * but with a draggable indicator. Orientation follows w vs h.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of slider top-left, in pixels
 * @param y y-coordinate of slider top-left, in pixels
 * @param w width of slider, in pixels
 * @param h height of slider, in pixels
 * @param options By default the slider is drawn with a 3D effect. OPT_FLAT removes the 3D effect
 * @param val Displayed value of slider, between 0 and range inclusive
 * @param range Maximum value
 */
static inline void EVE_CoCmd_slider(EVE_HalContext *phost, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t options, uint16_t val, uint16_t range)
{
	EVE_CoCmd_dwwwwwww(phost, CMD_SLIDER, x, y, w, h, options, val, range);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

ESD_RENDER(EVE_CoCmd_scrollbar, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(width, Type = int16_t, Default = 60) /* SCREEN_SIZE */
ESD_PARAMETER(height, Type = int16_t, Default = 40) /* SCREEN_SIZE */
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(val, Type = uint16_t, Default = 0)
ESD_PARAMETER(size, Type = uint16_t, Default = 0)
ESD_PARAMETER(range, Type = uint16_t, Default = 0)
/**
 * @brief Send CMD_SCROLLBAR: draw a scroll bar widget
 *
 * Like a slider but with a sized thumb (scroll-handle). The thumb covers
 * `size` units of the `range` and starts at `val`.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of scroll bar top-left, in pixels
 * @param y y-coordinate of scroll bar top-left, in pixels
 * @param w width of scroll bar, in pixels. If width is greater, the scroll bar is drawn horizontally
 * @param h height of scroll bar, in pixels. If height is greater, the scroll bar is drawn vertically
 * @param options By default the scroll bar is drawn with a 3D effect. OPT_FLAT removes the 3D effect
 * @param val Displayed value of scroll bar, between 0 and range inclusive
 * @param size Scrol bar size
 * @param range Maximum value
 */
static inline void EVE_CoCmd_scrollbar(EVE_HalContext *phost, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t options, uint16_t val, uint16_t size, uint16_t range)
{
	EVE_CoCmd_dwwwwwwww(phost, CMD_SCROLLBAR, x, y, w, h, options, val, size, range);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

/**
 * @brief Send CMD_TOGGLE: draw a two-state on/off toggle widget
 *
 * Two labels are passed in `s` separated by `\xff` (e.g. "off\xffon"). The
 * `state` value 0..65535 picks between them, with intermediate values
 * showing the toggle mid-animation.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of top-left of toggle, in pixels
 * @param y y-coordinate of top-left of toggle, in pixels
 * @param w width of toggle, in pixels
 * @param font font to use for text, 0-31
 * @param options Drawing option
 * @param state state of the toggle: 0 is off, 65535 is on.
 * @param s string labels for toggle,UTF-8 encoding
 * @param ... string labels format
 */
EVE_HAL_EXPORT void EVE_CoCmd_toggle(EVE_HalContext *phost, int16_t x, int16_t y, int16_t w, int16_t font, uint16_t options, uint16_t state, const char *s, ...);

ESD_RENDER(EVE_CoCmd_gauge, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(r, Type = int16_t, Default = 40) /* SCREEN_SIZE */
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(major, Type = uint16_t, Default = 0)
ESD_PARAMETER(minor, Type = uint16_t, Default = 0)
ESD_PARAMETER(val, Type = uint16_t, Default = 0)
ESD_PARAMETER(range, Type = uint16_t, Default = 0)
/**
 * @brief Send CMD_GAUGE: draw an analog gauge widget
 *
 * Renders a circular gauge with tick marks and a needle. `major`/`minor`
 * control the tick density.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of gauge center, in pixels
 * @param y y-coordinate of gauge center, in pixels
 * @param r radius of the gauge, in pixels
 * @param options Drawing option
 * @param major Number of major subdivisions on the dial, 1-10
 * @param minor Number of minor subdivisions on the dial, 1-10
 * @param val gauge indicated value, between 0 and range, inclusive
 * @param range maximum value
 */
static inline void EVE_CoCmd_gauge(EVE_HalContext *phost, int16_t x, int16_t y, int16_t r, uint16_t options, uint16_t major, uint16_t minor, uint16_t val, uint16_t range)
{
	EVE_CoCmd_dwwwwwwww(phost, CMD_GAUGE, x, y, r, options, major, minor, val, range);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

ESD_RENDER(EVE_CoCmd_clock, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(r, Type = int16_t, Default = 40) /* SCREEN_SIZE */
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(height, Type = uint16_t, Default = 0)
ESD_PARAMETER(m, Type = uint16_t, Default = 0)
ESD_PARAMETER(s, Type = uint16_t, Default = 0)
ESD_PARAMETER(ms, Type = uint16_t, Default = 0)
/**
 * @brief Send CMD_CLOCK: draw an analog clock widget
 *
 * Renders a clock face with hour, minute, and second hands at the given
 * time. OPT_NOSECS / OPT_NOHM / OPT_NOTICKS / OPT_NOBACK selectively hide
 * elements.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of clock center, in pixels
 * @param y y-coordinate of clock center, in pixels
 * @param r Clock radius
 * @param options Drawing option
 * @param h hours
 * @param m minutes
 * @param s seconds
 * @param ms milliseconds
 */
static inline void EVE_CoCmd_clock(EVE_HalContext *phost, int16_t x, int16_t y, int16_t r, uint16_t options, uint16_t h, uint16_t m, uint16_t s, uint16_t ms)
{
	EVE_CoCmd_dwwwwwwww(phost, CMD_CLOCK, x, y, r, options, h, m, s, ms);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

ESD_RENDER(EVE_CoCmd_dial, Type = void, Category = _GroupHidden, Inline, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(r, Type = int16_t, Default = 40) /* SCREEN_SIZE */
ESD_PARAMETER(options, Type = Ft_CoPro_Opt, Default = 0)
ESD_PARAMETER(val, Type = uint16_t, Default = 0)
/**
 * @brief Send CMD_DIAL: draw a circular dial widget with a single mark
 *
 * Renders a knob/dial pointing at angular position `val/65536` from the
 * downward axis (clockwise). Suitable for volume knobs and similar UI.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of dial center, in pixels
 * @param y y-coordinate of dial center, in pixels
 * @param r radius of dial, in pixels.
 * @param options Drawing option
 * @param val Specify the position of dial points by setting value between 0 and 65535 inclusive. 0 means that the dial points straight down, 0x4000 left, 0x8000 up, and0xc000 right.
 */
static inline void EVE_CoCmd_dial(EVE_HalContext *phost, int16_t x, int16_t y, int16_t r, uint16_t options, uint16_t val)
{
	EVE_CoCmd_dwwwww(phost, CMD_DIAL, x, y, r, options, val);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

ESD_RENDER(EVE_CoCmd_number, Type = void, Category = _GroupHidden, Include = "Esd_Core.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = Esd_GetHost, Hidden, Internal, Static) /* PHOST */
ESD_PARAMETER(x, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(y, Type = int16_t, Default = 0) /* SCREEN_SIZE */
ESD_PARAMETER(font, Type = int16_t, Default = 21, Min = 16, Max = 34) /* BITMAP_HANDLE */
ESD_PARAMETER(options, Type = uint16_t, Default = 256)
ESD_PARAMETER(n, Type = int32_t, Default = 0)
/**
 * @brief Send CMD_NUMBER: render an integer as text
 *
 * Formats `n` as a string in the base set by CMD_SETBASE (default 10) and
 * draws it. OPT_SIGNED treats `n` as signed; OPT_CENTER/OPT_RIGHTX align
 * the result; an integer width in the low byte of `options` requests
 * leading zeros to that many digits.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of text base, in pixels
 * @param y y-coordinate of text base, in pixels
 * @param font font to use for text, 0-31
 * @param options Drawing option
 * @param n The number to display, either unsigned or signed 32-bit
 */
EVE_HAL_EXPORT void EVE_CoCmd_number(EVE_HalContext *phost, int16_t x, int16_t y, int16_t font, uint16_t options, int32_t n);


#define EVE_CoCmd_gradientA(phost, x0, y0, argb0, x1, y1, argb1) EVE_COCMD_UNSUPPORTED(CMD_GRADIENTA, false)


/**********************************************************************
***********************************************************************
**********************************************************************/

/**
 * @brief Send CMD_CALIBRATE: run interactive touch-screen calibration
 *
 * Blocking call. Prompts the user to tap three calibration points and
 * writes the resulting affine transform into REG_TOUCH_TRANSFORM_*.
 *
 * @param phost Pointer to Hal context
 * @return Result code (non-zero on success)
 */
EVE_HAL_EXPORT uint32_t EVE_CoCmd_calibrate(EVE_HalContext *phost);

/**
 * @brief Async variant of CMD_CALIBRATE
 * @param phost Pointer to Hal context
 * @return EVE_CmdPromise Promise handle for reading calibration result later
 */
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_calibrate_async(EVE_HalContext *phost);

/**
 * @brief Send CMD_SPINNER: start a "busy" spinner animation
 *
 * Renders an animated spinner that runs until CMD_STOP. Style: 0 = circular
 * dots, 1 = linear bars, 2 = clock hands, 3 = orbiting disks.
 *
 * @param phost Pointer to Hal context
 * @param x The X coordinate of top left of spinner
 * @param y The Y coordinate of top left of spinner
 * @param style The style of spinner. Valid range is from 0 to 3
 * @param scale The scaling coefficient of spinner. 0 means no scaling
 */
static inline void EVE_CoCmd_spinner(EVE_HalContext *phost, int16_t x, int16_t y, uint16_t style, uint16_t scale)
{
	EVE_CoCmd_dwwww(phost, CMD_SPINNER, x, y, style, scale);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

/**
 * @brief Send CMD_STOP: terminate the active background animation
 *
 * Stops a running CMD_SPINNER, CMD_SCREENSAVER, or CMD_SKETCH so subsequent
 * frames render normally.
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_stop(EVE_HalContext *phost)
{
	EVE_CoCmd_d(phost, CMD_STOP);
}

/**
 * @brief Send CMD_TRACK: register a touch-tracking region
 *
 * Marks `tag` as either a linear (slider/scrollbar) or rotary (dial/knob)
 * tracker over the rectangle. Linear vs rotary is selected by setting
 * either width or height to 1. The coprocessor then writes the dragged
 * value to REG_TRACKER on touch.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of track area top-left, in pixels
 * @param y y-coordinate of track area top-left, in pixels
 * @param w width of track area, in pixels
 * @param h height of track area, in pixels
 * @param tag tag for this track, 1-255
 */
static inline void EVE_CoCmd_track(EVE_HalContext *phost, int16_t x, int16_t y, int16_t w, int16_t h, int16_t tag)
{
	EVE_CoCmd_dwwwww(phost, CMD_TRACK, x, y, w, h, tag);
}

/**
 * @brief Send CMD_SCREENSAVER: start the built-in screensaver animation
 *
 * Bouncing-pointer animation that runs until CMD_STOP.
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_screenSaver(EVE_HalContext *phost)
{
	EVE_CoCmd_d(phost, CMD_SCREENSAVER);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

/**
 * @brief Send CMD_SKETCH: start the built-in sketch (drawing) tool
 *
 * Streams resistive-touch positions into a bitmap in RAM_G, accumulating
 * strokes. Runs until CMD_STOP. Output bitmap is L1 (1 bpp) or L8 (8 bpp).
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of sketch area top-left, in pixels
 * @param y y-coordinate of sketch area top-left, in pixels
 * @param w Width of sketch area, in pixels
 * @param h Height of sketch area, in pixels
 * @param ptr Base address of sketch bitmap
 * @param format Format of sketch bitmap, either L1 or L8
 */
static inline void EVE_CoCmd_sketch(EVE_HalContext *phost, int16_t x, int16_t y, uint16_t w, uint16_t h, uint32_t ptr, uint16_t format)
{
	EVE_CoCmd_dwwwwdw(phost, CMD_SKETCH, x, y, w, h, ptr, format);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

/**
 * @brief Send CMD_LOGO: play the built-in BridgeTek logo animation
 *
 * Plays a short animated logo sequence. The coprocessor stays busy until
 * the animation completes; host should waitFlush before issuing more
 * commands.
 *
 * @param phost Pointer to Hal context
 */
static inline void EVE_CoCmd_logo(EVE_HalContext *phost)
{
	EVE_CoCmd_d(phost, CMD_LOGO);

#if (EVE_DL_OPTIMIZE)
	phost->DlPrimitive = 0;
#endif
}

/**
 * @brief Send CMD_CSKETCH: capacitive-touch sketch (FT801 only)
 *
 * FT801-specific variant of CMD_SKETCH that uses the capacitive controller
 * with a tunable sample frequency. On non-FT801 chips this falls back to
 * CMD_SKETCH and ignores `freq`.
 *
 * @param phost Pointer to Hal context
 * @param x x-coordinate of sketch area top-left, in pixels
 * @param y y-coordinate of sketch area top-left, in pixels
 * @param w Width of sketch area, in pixels
 * @param h Height of sketch area, in pixels
 * @param ptr Base address of sketch bitmap
 * @param format Format of sketch bitmap, either L1 or L8
 * @param freq Deprecated
 */
static inline void EVE_CoCmd_cSketch(EVE_HalContext *phost, int16_t x, int16_t y, uint16_t w, uint16_t h, uint32_t ptr, uint16_t format, uint16_t freq)
{
	{
		/* Simply fall back to regular sketch on non-FT801 platform */
		EVE_CoCmd_sketch(phost, x, y, w, h, ptr, format);
	}
}


#define EVE_CoCmd_playVideo(phost, options) EVE_COCMD_UNSUPPORTED(CMD_PLAYVIDEO, false)


/* EVE_CoCmd_animStart is not supported on BT820 because the BT820 cannot render ASTC frames directly from Flash memory */


#define EVE_CoCmd_animStart(phost, ch, aoptr, loop) EVE_COCMD_UNSUPPORTED(CMD_ANIMSTART, false)


#define EVE_CoCmd_animStop(phost, ch) EVE_COCMD_UNSUPPORTED(CMD_ANIMSTOP, false)
#define EVE_CoCmd_animXY(phost, ch, x, y) EVE_COCMD_UNSUPPORTED(CMD_ANIMXY, false)
#define EVE_CoCmd_animDraw(phost, ch) EVE_COCMD_UNSUPPORTED(CMD_ANIMDRAW, false)



#define EVE_CoCmd_animFrame(phost, x, y, aoptr, frame) EVE_COCMD_UNSUPPORTED(CMD_ANIMFRAME, false)



#define EVE_CoCmd_calibrateSub(phost, x, y, w, h) EVE_COCMD_UNSUPPORTED(CMD_CALIBRATESUB, 0)
#define EVE_CoCmd_calibrateSub_async(phost, x, y, w, h) EVE_COCMD_UNSUPPORTED(CMD_CALIBRATESUB, EVE_CMD_PROMISE_INVALID)
#define EVE_CoCmd_testCard(phost) EVE_COCMD_UNSUPPORTED(CMD_TESTCARD, false)
#define EVE_CoCmd_animFrameRam(phost, x, y, aoptr, frame) EVE_COCMD_UNSUPPORTED(CMD_ANIMFRAMERAM, false)
#define EVE_CoCmd_animStartRam(phost, ch, aoptr, loop) EVE_COCMD_UNSUPPORTED(CMD_ANIMSTARTRAM, false)
#define EVE_CoCmd_runAnim(phost, waitmask, play) EVE_COCMD_UNSUPPORTED(CMD_RUNANIM, false)


/*********************************************************************/


#define EVE_CoCmd_enableRegion(phost, en) EVE_COCMD_UNSUPPORTED(CMD_ENABLEREGION, false)


/*********************************************************************/


#define EVE_CoCmd_fsDir(phost, dst, num, path, result) EVE_COCMD_UNSUPPORTED(CMD_FSDIR, 0xFFFFFFFF)
#define EVE_CoCmd_fsDir_s(phost, dst, num, path, length, result) EVE_COCMD_UNSUPPORTED(CMD_FSDIR, 0xFFFFFFFF)
#define EVE_CoCmd_fsOptions(phost, options) EVE_COCMD_UNSUPPORTED(CMD_FSOPTIONS, false)
#define EVE_CoCmd_fsRead(phost, dst, filename) EVE_COCMD_UNSUPPORTED(CMD_FSREAD, 0xFFFFFFFF)
#define EVE_CoCmd_fsRead_s(phost, dst, filename, length) EVE_COCMD_UNSUPPORTED(CMD_FSREAD, 0xFFFFFFFF)
#define EVE_CoCmd_fsSize(phost, filename) EVE_COCMD_UNSUPPORTED(CMD_FSSIZE, 0xFFFFFFFF)
#define EVE_CoCmd_fsSize_s(phost, filename, length) EVE_COCMD_UNSUPPORTED(CMD_FSSIZE, 0xFFFFFFFF)
#define EVE_CoCmd_fsSource(phost, filename) EVE_COCMD_UNSUPPORTED(CMD_FSSOURCE, 0xFFFFFFFF)
#define EVE_CoCmd_fsSource_s(phost, filename, length) EVE_COCMD_UNSUPPORTED(CMD_FSSOURCE, 0xFFFFFFFF)
#define EVE_CoCmd_loadImage_fs(phost, dst, filename, options, format, source, width, height, palette) EVE_COCMD_UNSUPPORTED(CMD_FSSOURCE, 0xFFFFFFFFu)
#define EVE_CoCmd_loadImage_fs_s(phost, dst, filename, length, options, format, source, width, height, palette) EVE_COCMD_UNSUPPORTED(CMD_FSSOURCE, 0xFFFFFFFFu)
#define EVE_CoCmd_inflate_fs(phost, dst, filename, options) EVE_COCMD_UNSUPPORTED(CMD_FSSOURCE, 0xFFFFFFFFu)
#define EVE_CoCmd_inflate_fs_s(phost, dst, filename, length, options) EVE_COCMD_UNSUPPORTED(CMD_FSSOURCE, 0xFFFFFFFFu)
#define EVE_CoCmd_loadAsset_flash(phost, dst, src, options) EVE_COCMD_UNSUPPORTED(CMD_LOADASSET, false)
#define EVE_CoCmd_loadAsset_fs(phost, dst, filename, options) EVE_COCMD_UNSUPPORTED(CMD_LOADASSET, 0xFFFFFFFFu)
#define EVE_CoCmd_loadAsset_fs_s(phost, dst, filename, length, options) EVE_COCMD_UNSUPPORTED(CMD_LOADASSET, 0xFFFFFFFFu)
#define EVE_CoCmd_loadAsset_progMem(phost, dst, src, size) EVE_COCMD_UNSUPPORTED(CMD_LOADASSET, false)
#define EVE_CoCmd_loadAsset_progMem_ex(phost, dst, src, size, options) EVE_COCMD_UNSUPPORTED(CMD_LOADASSET, false)
#define EVE_CoCmd_sdAttach(phost, options) EVE_COCMD_UNSUPPORTED(CMD_SDATTACH, 0xFFFFFFFF)
#define EVE_CoCmd_sdBlockRead(phost, dst, src, count) EVE_COCMD_UNSUPPORTED(CMD_SDBLOCKREAD, 0xFFFFFFFF)


#if 0 /* TODO */

/**
* @brief Async variant of CMD_FSDIR
* @param phost Pointer to Hal context
* @param dst Start of buffer
* @param num Size of buffer, in bytes
* @param path Path of directory to list
* @return EVE_CmdPromise Promise handle for reading result code later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_fsDir_async(EVE_HalContext *phost, uint32_t dst, uint32_t num, const char *path);

/**
* @brief Async variant of CMD_FSDIR with string length
* @param phost Pointer to Hal context
* @param dst Start of buffer
* @param num Size of buffer, in bytes
* @param path Path of directory to list
* @param length Length of path string
* @return EVE_CmdPromise Promise handle for reading result code later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_fsDir_async_s(EVE_HalContext *phost, uint32_t dst, uint32_t num, const char *path, uint32_t length);

/**
* @brief Async variant of CMD_FSREAD
* @param phost Pointer to Hal context
* @param dst Destination address in RAM
* @param filename Complete filename of the file
* @return EVE_CmdPromise Promise handle for reading result code later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_fsRead_async(EVE_HalContext *phost, uint32_t dst, const char *filename);

/**
* @brief Async variant of CMD_FSREAD with string length
* @param phost Pointer to Hal context
* @param dst Destination address in RAM
* @param filename Complete filename of the file
* @param length Length of filename string
* @return EVE_CmdPromise Promise handle for reading result code later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_fsRead_async_s(EVE_HalContext *phost, uint32_t dst, const char *filename, uint32_t length);

/**
* @brief Async variant of CMD_FSSIZE
* @param phost Pointer to Hal context
* @param filename Complete pathname of the file
* @return EVE_CmdPromise Promise handle for reading file size later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_fsSize_async(EVE_HalContext *phost, const char *filename);

/**
* @brief Async variant of CMD_FSSIZE with string length
* @param phost Pointer to Hal context
* @param filename Complete pathname of the file
* @param length Length of filename string
* @return EVE_CmdPromise Promise handle for reading file size later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_fsSize_async_s(EVE_HalContext *phost, const char *filename, uint32_t length);

/**
* @brief Async variant of CMD_FSSOURCE
* @param phost Pointer to Hal context
* @param filename Complete filename of the file
* @return EVE_CmdPromise Promise handle for reading result code later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_fsSource_async(EVE_HalContext *phost, const char *filename);

/**
* @brief Async variant of CMD_FSSOURCE with string length
* @param phost Pointer to Hal context
* @param filename Complete filename of the file
* @param length Length of filename string
* @return EVE_CmdPromise Promise handle for reading result code later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_fsSource_async_s(EVE_HalContext *phost, const char *filename, uint32_t length);

/**
* @brief Async variant of CMD_SDATTACH
* @param phost Pointer to Hal context
* @param options Flags for SD card options
* @return EVE_CmdPromise Promise handle for reading result code later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_sdAttach_async(EVE_HalContext *phost, uint32_t options);

/**
* @brief Async variant of CMD_SDBLOCKREAD
* @param phost Pointer to Hal context
* @param dst Destination in main memory
* @param src Source block address
* @param count Number of blocks to read
* @return EVE_CmdPromise Promise handle for reading result code later
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_CoCmd_sdBlockRead_async(EVE_HalContext *phost, uint32_t dst, uint32_t src, uint32_t count);

/* TODO: #define ... */

#endif

/*********************************************************************/


#define EVE_CoCmd_loadAsset(phost, ptr, options) EVE_COCMD_UNSUPPORTED(CMD_LOADASSET, false)
#define EVE_CoCmd_loadPatch(phost, options) EVE_COCMD_UNSUPPORTED(CMD_LOADPATCH, false)
#define EVE_CoCmd_loadWav(phost, dst, options) EVE_COCMD_UNSUPPORTED(CMD_LOADWAV, false)
#define EVE_CoCmd_playWav(phost, options) EVE_COCMD_UNSUPPORTED(CMD_PLAYWAV, false)


/*********************************************************************/


#define EVE_CoCmd_i2sStartup(phost, freq) EVE_COCMD_UNSUPPORTED(CMD_I2SSTARTUP, false)
#define EVE_CoCmd_touchRd(phost, addr, num) EVE_COCMD_UNSUPPORTED(CMD_TOUCHRD, false)
#define EVE_CoCmd_touchWr(phost, num) EVE_COCMD_UNSUPPORTED(CMD_TOUCHWR, false)


/*********************************************************************/


#define EVE_CoCmd_ddrStartup(phost) EVE_COCMD_UNSUPPORTED(CMD_DDRSTARTUP, false)
#define EVE_CoCmd_ddrShutdown(phost) EVE_COCMD_UNSUPPORTED(CMD_DDRSHUTDOWN, false)
#define EVE_CoCmd_graphicsFinish(phost) EVE_COCMD_UNSUPPORTED(CMD_GRAPHICSFINISH, false)
#define EVE_CoCmd_softBoot(phost, mode) EVE_COCMD_UNSUPPORTED(CMD_SOFTBOOT, false)
#define EVE_CoCmd_watchdog(phost, init_val) EVE_COCMD_UNSUPPORTED(CMD_WATCHDOG, false)


/**********************************************************************
***********************************************************************
**********************************************************************/

#endif /* EVE_CO_CMD__H */

/* end of file */
