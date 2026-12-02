/**
 * @file EVE_CoCmd_Ext.c
 * @brief EVE co-processor commands provided by runtime patches.
 *
 * Out-of-line wrappers for opcodes that are loaded into the coprocessor
 * via CMD_LOADPATCH rather than being part of the BT820 ROM command set.
 * Each section is gated by an EVE_COCMD_PATCH_* define.
 *
 * @author Bridgetek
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

#if defined(EVE_COCMD_PATCH_NAND) && EVE_COCMD_PATCH_NAND

EVE_HAL_EXPORT bool EVE_CoCmd_nflashIsBlockBad(EVE_HalContext *phost, uint32_t block, uint32_t *status)
{
	uint16_t resAddr;

	EVE_MULTI_TARGET_CHECK_RETURN(CMD_NFLASHISBLOCKBAD, EVE_CHIPID >= EVE_BT820, false);

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_NFLASHISBLOCKBAD, 0))
		return false;
#endif

	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_NFLASHISBLOCKBAD);
	EVE_Cmd_wr32(phost, block);
	resAddr = EVE_Cmd_moveWp(phost, 4);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	if (status)
	{
		if (!EVE_Cmd_waitFlush(phost))
			return false;
		*status = EVE_Hal_rd32(phost, RAM_CMD + resAddr);
	}
	return true;
}

EVE_HAL_EXPORT bool EVE_CoCmd_nflashStatus(EVE_HalContext *phost, uint32_t *status)
{
	uint16_t resAddr;

	EVE_MULTI_TARGET_CHECK_RETURN(CMD_NFLASHSTATUS, EVE_CHIPID >= EVE_BT820, false);

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_NFLASHSTATUS, 0))
		return false;
#endif

	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_NFLASHSTATUS);
	resAddr = EVE_Cmd_moveWp(phost, 4);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	if (status)
	{
		if (!EVE_Cmd_waitFlush(phost))
			return false;
		*status = EVE_Hal_rd32(phost, RAM_CMD + resAddr);
	}
	return true;
}

EVE_HAL_EXPORT bool EVE_CoCmd_nflashMap(EVE_HalContext *phost, uint32_t addr, uint32_t *page)
{
	uint16_t resAddr;

	EVE_MULTI_TARGET_CHECK_RETURN(CMD_NFLASHMAP, EVE_CHIPID >= EVE_BT820, false);

#if EVE_CMD_HOOKS
	if (phost->CoCmdHook && phost->CoCmdHook(phost, CMD_NFLASHMAP, 0))
		return false;
#endif

	EVE_Cmd_startFunc(phost);
	EVE_Cmd_wr32(phost, CMD_NFLASHMAP);
	EVE_Cmd_wr32(phost, addr);
	resAddr = EVE_Cmd_moveWp(phost, 4);
	EVE_Cmd_endFunc(phost);

#if EVE_CMD_TRAP_FAULT
	if (!EVE_Cmd_waitFlush(phost))
		eve_debug_break();
#endif

	if (page)
	{
		if (!EVE_Cmd_waitFlush(phost))
			return false;
		*page = EVE_Hal_rd32(phost, RAM_CMD + resAddr);
	}
	return true;
}

#endif /* EVE_COCMD_PATCH_NAND */


/* end of file */
