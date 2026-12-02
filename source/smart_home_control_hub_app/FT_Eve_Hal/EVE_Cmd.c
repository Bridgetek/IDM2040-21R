/**
 * @file EVE_Cmd.c
 * @brief EVE's command read/write

 * This file defines the generic APIs of phost access layer for the FT800 or EVE compatible silicon.
 * Application shall access FT800 or EVE resources over these APIs,regardless of I2C or SPI protocol.
 * In addition, there are some helper functions defined for FT800 coprocessor engine as well as phost commands.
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

#include "EVE_Cmd.h"
#include "EVE_Platform.h"

/* Debug flags */
#define EVE_DEBUG_CMD_DISABLE_CMDB (0) /* Disable CMDB usage, use regular command buffer registers instead */
#define EVE_DEBUG_CMD_ASYNC_FORCE_LOOP (0) /* Force looping through all handles instead of just the pending reads */
#define EVE_DEBUG_CMD_ASYNC_ALWAYS_READ_WP (0) /* Always read the write pointer from hardware when reading a value asynchronously */
#define EVE_DEBUG_CMD_ASYNC_DISABLE_WAIT (0) /* Disable waiting for an available read promise slot */

#define EVE_DEBUG_CMD_ASYNC_VERBOSE (0)

#define EVE_CMD_ENABLE_SUPPORT_CMDB (0)
#define EVE_CMD_ENABLE_NO_SUPPORT_CMDB (1)

#define EVE_CMD_CHECK_SUPPORT_CMDB (false)

#define eve_cmd_async_printf_debug(...)

/**
 * @brief End read/write to Coprocessor
 *
 * @param phost Pointer to Hal context
 */
static inline void endFunc(EVE_HalContext *phost)
{
	if (phost->Status == EVE_STATUS_WRITING)
	{
		EVE_Hal_endTransfer(phost);
		if (!EVE_CMD_CHECK_SUPPORT_CMDB)
		{
			EVE_Hal_wr16(phost, REG_CMD_WRITE, phost->CmdWp);
		}
	}
}

/* Update completed sync ID and maintain reset distance constraint */
static inline void updateSyncCompleted(EVE_HalContext *phost, uint32_t syncId)
{
	if (EVE_CMD_SYNC_LT(phost->CmdSyncCompleted, syncId))
	{
		phost->CmdSyncCompleted = syncId;

		/* Ensure Reset doesn't fall more than 1/4 range behind Completed */
		if (EVE_CMD_SYNC_DIFF(phost->CmdSyncCompleted, phost->CmdSyncReset) > (int32_t)EVE_CMD_SYNC_MAX_RESET_LAG)
		{
			phost->CmdSyncReset = phost->CmdSyncCompleted - EVE_CMD_SYNC_MAX_RESET_LAG;
			if (phost->CmdSyncReset == EVE_CMD_SYNC_INVALID)
				phost->CmdSyncReset = 1;
		}
	}
}

/* Fail all pending async reads with the given status, and reset pending sync markers */
static void resetAsync(EVE_HalContext *phost, uint16_t rp, EVE_CMD_ASYNC_STATUS status)
{
	phost->CmdAsyncRpLast = rp;

	phost->CmdSyncReset = phost->CmdSyncNext - 1;
	if (phost->CmdSyncReset == EVE_CMD_SYNC_INVALID)
		phost->CmdSyncReset = 0xFFFFFFFF;
	phost->CmdSyncCompleted = phost->CmdSyncReset;
	phost->CmdSyncLastPromise = EVE_CMD_PROMISE_INVALID;
	phost->CmdSyncLastId = EVE_CMD_SYNC_INVALID;

	while (phost->CmdAsyncWaitingRp != phost->CmdAsyncWaitingWp)
	{
		uint8_t slotIndex = phost->CmdAsyncWaiting[phost->CmdAsyncWaitingRp];
		EVE_CmdAsyncState *async = &phost->CmdAsyncState[slotIndex];
		if (async->Status != EVE_CMD_ASYNC_STATUS_WAITING)
			eve_assert(false);
		/* SYNC markers auto-free since users check via ID, not promise */
		async->Status = (async->Flags & EVE_CMD_ASYNC_FLAG_SYNC) ? EVE_CMD_ASYNC_STATUS_FREE : status;
		async->Flags = 0;
		++phost->CmdAsyncWaitingRp;
		phost->CmdAsyncWaitingRp &= EVE_CMD_ASYNC_MASK;
	}
}

static bool fetchAsync(EVE_HalContext *phost, uint16_t rp) /* Returns true if anything new was successfully fetched, so idle call can be pushed */
{
	bool results = false;
	if (EVE_CMD_FAULT(rp))
	{
		resetAsync(phost, rp, EVE_CMD_ASYNC_STATUS_FAULT); /* Coprocessor fault flagged, pending outputs no longer tracked */
		return results;
	}
	if (EVE_CMD_FAULT(phost->CmdAsyncRpLast))
	{
		resetAsync(phost, rp, EVE_CMD_ASYNC_STATUS_UNINIT); /* Previous read pointer was not tracked, and state reset was not called after coprocessor reset */
		return results;
	}

	const uint16_t lastRp = phost->CmdAsyncRpLast;
	const uint16_t rpDelta = (rp - lastRp) & EVE_CMD_FIFO_MASK;
	if (!rpDelta)
		return false; /* Nothing new to process */
	phost->CmdAsyncRpLast = rp;

	/* Process all pending reads until Wp is hit.
	Break when read address >= rp, this hasn't been processed yet.
	Note that this is a round-robin buffer so need to do correct comparisons (using offset from last) */
	while (phost->CmdAsyncWaitingRp != phost->CmdAsyncWaitingWp)
	{
		const uint8_t slotIndex = phost->CmdAsyncWaiting[phost->CmdAsyncWaitingRp];
		EVE_CmdAsyncState *const async = &phost->CmdAsyncState[slotIndex];
		const uint16_t relativeRp = (async->Addr - lastRp) & EVE_CMD_FIFO_MASK;
		if (async->Status != EVE_CMD_ASYNC_STATUS_WAITING)
			eve_assert(false); /* Always waiting status, since the pending read buffer should be synchronized */
		if (relativeRp >= rpDelta)
			break; /* Not yet reached */

		if (async->Flags & EVE_CMD_ASYNC_FLAG_SYNC)
		{
			uint32_t syncId = async->Value;
			updateSyncCompleted(phost, syncId);
			async->Flags = 0;
			async->Status = EVE_CMD_ASYNC_STATUS_FREE;
			eve_cmd_async_printf_debug("Sync marker %u completed at addr 0x%04x\n",
			    syncId, async->Addr);
		}
		else
		{
			/* Advance waiting state */
			async->Value = EVE_Hal_rd32(phost, RAM_CMD + async->Addr);
			async->Status = EVE_CMD_ASYNC_STATUS_READY;
			eve_cmd_async_printf_debug("Fetched async read at addr 0x%04x: 0x%08x\n",
			    async->Addr, async->Value);
		}

		++phost->CmdAsyncWaitingRp;
		phost->CmdAsyncWaitingRp &= EVE_CMD_ASYNC_MASK;
		eve_cmd_async_printf_debug("Fetched async read at addr 0x%04x: 0x%08x, current arp %i, awp %i\n",
		    async->Addr, async->Value, phost->CmdAsyncWaitingRp, phost->CmdAsyncWaitingRp);
		results = true;
	}

	if (results)
		phost->CmdAsyncPumpIdle = true; /* Defer idle pump */
	return results;
}

/**
 * @brief Read from Coprocessor
 *
 * @param phost Pointer to Hal context
 * @return uint16_t Read pointer
 */
EVE_HAL_EXPORT uint16_t EVE_Cmd_rp(EVE_HalContext *phost)
{
	uint16_t rp;
	endFunc(phost);
	rp = EVE_Hal_rd16(phost, REG_CMD_READ) & EVE_CMD_FIFO_MASK;
	if (EVE_CMD_FAULT(rp))
		phost->CmdFault = true;
	return rp;
}

/**
 * @brief Write to Coprocessor
 *
 * @param phost Pointer to Hal context
 * @return uint16_t Write pointer
 */
EVE_HAL_EXPORT uint16_t EVE_Cmd_wp(EVE_HalContext *phost)
{
	endFunc(phost);
	{
		phost->CmdWp = EVE_Hal_rd16(phost, REG_CMD_WRITE) & EVE_CMD_FIFO_MASK;
		return phost->CmdWp;
	}
}

/**
 * @brief Get free space of Coprocessor's command buffer
 *
 * @param phost Pointer to Hal context
 * @return uint16_t Free space in Bytes
 */
EVE_HAL_EXPORT uint16_t EVE_Cmd_space(EVE_HalContext *phost)
{
	uint16_t space;
	uint16_t wp;
	uint16_t rp;
	bool fault;
	endFunc(phost);
	{
		wp = EVE_Cmd_wp(phost);
		rp = EVE_Cmd_rp(phost);
		space = (rp - wp - 4) & EVE_CMD_FIFO_MASK;
		fault = EVE_CMD_FAULT(space);
		if (fault) /* VERIFY: Check why this was missing here */
			phost->CmdFault = true; /* VERIFY: Check why this was missing here */
		phost->CmdSpace = space;
		fetchAsync(phost, rp); /* Always fetch pending reads when internal free space is updated so we do not overwrite anything */
		return space;
	}
}

/**
 * @brief Start transfer data to EVE
 *
 * @param phost Pointer to Hal context
 */
static void startBufferTransfer(EVE_HalContext *phost)
{
	if (phost->Status != EVE_STATUS_WRITING)
	{
		{
			EVE_Hal_startTransfer(phost, EVE_TRANSFER_WRITE, RAM_CMD + phost->CmdWp);
		}
	}
}

/**
 * @brief Write string to Coprocessor's comand fifo
 *
 * @param phost Pointer to Hal context
 * @param buffer Data pointer
 * @param size Size to write
 * @param transfer Byte to transfer
 * @param transfered Byte transfered
 * @return transfer Byte to transfer
 */
static uint32_t wrString(EVE_HalContext *phost, const void *buffer, uint32_t *size, uint32_t transfered, uint32_t transfer)
{
	uint32_t t;
	eve_assert(transfered == 0);
	eve_assert(transfer == *size); /* Cannot split string transfers */
	eve_assert(transfer <= phost->CmdSpace);
	t = EVE_Hal_transferString(phost, (const char *)buffer, transfered, transfer, 0x3);
	if (t != transfer) /* End of string */
	{
		eve_assert(t <= phost->CmdSpace);
		transfer = t;
		*size = (transfered + transfer);
	}
	eve_assert((transfered + transfer) == *size);

	return transfer;
}

/**
 * @brief Write buffer to Coprocessor's comand fifo
 *
 * @param phost Pointer to Hal context
 * @param buffer Data pointer
 * @param size Size to write
 * @param progmem True if ProgMem
 * @param string True is string
 * @return uint32_t Byte transfered
 */
static uint32_t wrBuffer(EVE_HalContext *phost, const void *buffer, uint32_t size, bool progmem, bool string)
{
	uint32_t transfered = 0;

	do
	{
		uint32_t transfer = (size - transfered);
		uint32_t space = phost->CmdSpace;
		uint32_t req = min((string ? (transfer + 1) : transfer), (EVE_CMD_FIFO_SIZE >> 1));
		eve_assert(!string || (req == (transfer + 1)));
		if (space < req)
		{
			if (!EVE_Cmd_waitSpace(phost, req))
				return transfered; /* Coprocessor fault */
			space = phost->CmdSpace;
		}
		if (transfer > space)
			transfer = space;
		eve_assert(transfer <= EVE_CMD_FIFO_SIZE - 4);
		if (transfer)
		{
			startBufferTransfer(phost);
			if (string)
			{
				transfer = wrString(phost, buffer, &size, transfered, transfer);
			}
			else if (progmem)
			{
				EVE_Hal_transferProgMem(phost, NULL, (eve_progmem_const uint8_t *)(uintptr_t)(&((uint8_t *)buffer)[transfered]), transfer);
			}
			else
			{
				EVE_Hal_transferMem(phost, NULL, &((uint8_t *)buffer)[transfered], transfer);
			}
			if (!string && (transfer & 0x3))
			{
				uint32_t pad = 4 - (transfer & 0x3);
				uint8_t padding[4] = { 0 };
				eve_assert((transfered + transfer) == size);
				EVE_Hal_transferMem(phost, NULL, padding, pad);
				transfer += pad;
				eve_assert(!(transfer & 0x3));
			}
			transfered += transfer;
			if (!phost->CmdFunc) /* Keep alive while writing function */
			{
				EVE_Hal_endTransfer(phost);
			}
			eve_assert(phost->CmdSpace >= transfer);
			phost->CmdSpace -= (uint16_t)transfer;
			if (!EVE_CMD_CHECK_SUPPORT_CMDB)
			{
				phost->CmdWp += (uint16_t)transfer;
				phost->CmdWp &= EVE_CMD_FIFO_MASK;
				if (!phost->CmdFunc) /* Defer write pointer */
				{
					EVE_Hal_wr16(phost, REG_CMD_WRITE, phost->CmdWp);
				}
			}
		}
	} while (transfered < size);
	return transfered;
}

/**
 * @brief Begin writing a function, keeps the transfer open
 *
 * @param phost Pointer to Hal context
 */
EVE_HAL_EXPORT void EVE_Cmd_startFunc(EVE_HalContext *phost)
{
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex == 0);
	phost->CmdFunc = true;
}

/**
 * @brief End writing a function, closes the transfer
 *
 * @param phost Pointer to Hal context
 */
EVE_HAL_EXPORT void EVE_Cmd_endFunc(EVE_HalContext *phost)
{
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex == 0);
	endFunc(phost);
	phost->CmdFunc = false;
}

/**
 * @brief Write buffer to Coprocessor's comand fifo
 *
 * @param phost Pointer to Hal context
 * @param buffer Data pointer
 * @param size Size to write
 * @return true Write ok
 * @return false Write error
 */
EVE_HAL_EXPORT bool EVE_Cmd_wrMem(EVE_HalContext *phost, const uint8_t *buffer, uint32_t size)
{
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex == 0);
	return wrBuffer(phost, buffer, size, false, false) == size;
}

/**
 * @brief Write buffer in ProgMem to Coprocessor's comand fifo
 *
 * @param phost Pointer to Hal context
 * @param buffer Data buffer
 * @param size Size to write
 * @return true True if ok
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Cmd_wrProgMem(EVE_HalContext *phost, eve_progmem_const uint8_t *buffer, uint32_t size)
{
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex == 0);
	return wrBuffer(phost, (void *)(uintptr_t)buffer, size, true, false) == size;
}

/**
 * @brief Write a string into Coprocessor's command fifo
 *
 * @param phost Pointer to Hal context
 * @param str String to write
 * @param maxLength Length to write, up to EVE_CMD_STRING_MAX
 * @return uint32_t Number of bytes transfered
 */
EVE_HAL_EXPORT uint32_t EVE_Cmd_wrString(EVE_HalContext *phost, const char *str, uint32_t maxLength)
{
	uint32_t transfered;
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex == 0);
	transfered = wrBuffer(phost, str, maxLength, false, true);
	return transfered;
}

/**
 * @brief Write a byte to Coprocessor's command fifo
 *
 * @param phost Pointer to Hal context
 * @param value Byte to write
 * @return true True if ok
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Cmd_wr8(EVE_HalContext *phost, uint8_t value)
{
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex < 4);

	if (phost->CmdBufferIndex < 4)
	{
		phost->CmdBuffer[phost->CmdBufferIndex++] = value;
	}

	if (phost->CmdBufferIndex == 4)
	{
		phost->CmdBufferIndex = 0;
		return EVE_Cmd_wrMem(phost, phost->CmdBuffer, 4);
	}

	return true;
}

/**
 * @brief Write 2 bytes to Coprocessor's command fifo
 *
 * @param phost Pointer to Hal context
 * @param value Data to write
 * @return true True if ok
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Cmd_wr16(EVE_HalContext *phost, uint16_t value)
{
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex < 3);

	if (phost->CmdBufferIndex < 3)
	{
		phost->CmdBuffer[phost->CmdBufferIndex++] = value & 0xFF;
		phost->CmdBuffer[phost->CmdBufferIndex++] = value >> 8;
	}

	if (phost->CmdBufferIndex == 4)
	{
		phost->CmdBufferIndex = 0;
		return EVE_Cmd_wrMem(phost, phost->CmdBuffer, 4);
	}

	return true;
}

/**
 * @brief Write 4 bytes to Coprocessor's command fifo
 *
 * @param phost Pointer to Hal context
 * @param value Data to write
 * @return true True if ok
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Cmd_wr32(EVE_HalContext *phost, uint32_t value)
{
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex == 0);

	if (phost->CmdSpace < 4 && !EVE_Cmd_waitSpace(phost, 4))
		return false;

	if (phost->Status != EVE_STATUS_WRITING)
	{
		{
			EVE_Hal_startTransfer(phost, EVE_TRANSFER_WRITE, RAM_CMD + phost->CmdWp);
		}
	}
	EVE_Hal_transfer32(phost, value);
	if (!phost->CmdFunc) /* Keep alive while writing function */
	{
		EVE_Hal_endTransfer(phost);
	}
	eve_assert(phost->CmdSpace >= 4);
	phost->CmdSpace -= 4;
	if (!EVE_CMD_CHECK_SUPPORT_CMDB)
	{
		phost->CmdWp += 4;
		phost->CmdWp &= EVE_CMD_FIFO_MASK;
		if (!phost->CmdFunc) /* Defer write pointer */
		{
			EVE_Hal_wr16(phost, REG_CMD_WRITE, phost->CmdWp);
		}
	}

	return true;
}

/**
 * @brief Move the write pointer forward by the specified number of bytes. Returns the previous write pointer
 *
 * @param phost Pointer to Hal context
 * @param bytes Number of bytes to move
 * @return uint16_t Previous write pointer
 */
EVE_HAL_EXPORT uint16_t EVE_Cmd_moveWp(EVE_HalContext *phost, uint16_t bytes)
{
	/* TODO: REVIEW BT820 BEHAVIOUR */

	uint16_t wp;
	uint16_t prevWp;
	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex == 0);

	if (!EVE_Cmd_waitSpace(phost, bytes))
		return -1;

	eve_assert(phost->CmdSpace >= bytes);
	phost->CmdSpace -= bytes;
	prevWp = EVE_Cmd_wp(phost);
	wp = (prevWp + bytes) & EVE_CMD_FIFO_MASK;
	if (!EVE_CMD_CHECK_SUPPORT_CMDB)
	{
		phost->CmdWp = wp;
	}
	EVE_Hal_wr16(phost, REG_CMD_WRITE, wp);

	return prevWp;
}

#if defined(_DEBUG)
void debugBackupRamG(EVE_HalContext *phost);
#endif

/**
 * @brief Check for coprocessor fault
 *
 * @param phost Pointer to Hal context
 * @param rpOrSpace Read pointer or space
 * @return true True if ok
 * @return false False if coprocessor fault
 */
static bool checkWait(EVE_HalContext *phost, uint16_t rpOrSpace)
{
	/* Check for coprocessor fault */
	if (EVE_CMD_FAULT(rpOrSpace))
	{
		char err[128];
		err[0] = '\0';
		/* Coprocessor fault */
		phost->CmdWaiting = false;
#if defined(_DEBUG)
		if (!phost->DebugMessageVisible && !phost->SuppressErrorOverlay)
		{
			eve_printf_debug("Coprocessor fault\n");
			debugBackupRamG(phost);
			if (EVE_CHIPID >= EVE_BT815)
			{
				EVE_Hal_rdMem(phost, (uint8_t *)err, RAM_ERR_REPORT, 128);
				eve_printf_debug("%s\n", err);
				EVE_Hal_displayMessage(phost, err, 128);
			}
			else
			{
				EVE_Hal_displayMessage(phost, "Coprocessor fault ", sizeof("Coprocessor fault "));
			}
		}
#endif
		return false;
	}

	if (phost->Status == EVE_STATUS_ERROR || phost->Status == EVE_STATUS_CLOSED)
	{
		phost->CmdWaiting = false;
		eve_printf_debug("Host error\n");
		return false;
	}

	return true;
}

/**
 * @brief Wait handler
 *
 * @param phost Pointer to Hal context
 * @param rpOrSpace Read pointer or space
 * @return true True if ok
 * @return false False if error
 */
static bool handleWait(EVE_HalContext *phost, uint16_t rpOrSpace)
{
	/* Check for coprocessor fault */
	if (!checkWait(phost, rpOrSpace))
		return false;

	/* Process any idling */
	EVE_Hal_idle(phost);
	phost->CmdAsyncPumpIdle = false;

	/* Process user idling */
	if (phost->CbCmdWait && !phost->CbCmdWait(phost))
	{
		/* Wait aborted */
		phost->CmdWaiting = false;
		eve_printf_debug("Wait for coprocessor aborted\n");
		return false;
	}
	return true;
}

/**
 * @brief Wait till Command FIFO buffer empty
 *
 * @param phost Pointer to Hal context
 * @return true True if ok
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Cmd_waitFlush(EVE_HalContext *phost)
{
	uint16_t rp;
	uint16_t wp;

	eve_assert(!phost->CmdWaiting);
	phost->CmdWaiting = true;
	while ((rp = EVE_Cmd_rp(phost)) != (wp = EVE_Cmd_wp(phost)))
	{
#ifdef _DEBUG
		/* Read command at `rp` for  debugging */
		const uint32_t rpCmd = EVE_Hal_rd32(phost, RAM_CMD + rp);
#endif
		fetchAsync(phost, rp); /* Always fetch pending reads when internal free space is updated so we do not overwrite anything */
		if (!handleWait(phost, rp))
		{
			phost->CmdSpace = (rp - wp - 4) & EVE_CMD_FIFO_MASK;
			return false;
		}
	}

	/* Command buffer empty */
	phost->CmdSpace = EVE_CMD_FIFO_SIZE - 4;
	if ((fetchAsync(phost, rp) || phost->CmdAsyncPumpIdle) && !handleWait(phost, rp)) /* Pump idle if more value were fetched */
		return false; /* Fail in case idle wait requested exit */
	phost->CmdWaiting = false;
	return true;
}

/** Wait for the command buffer to have at least the requested amount of free space.
 * @return 0 in case a coprocessor fault occurred
 */
EVE_HAL_EXPORT uint32_t EVE_Cmd_waitSpace(EVE_HalContext *phost, uint32_t size)
{
	uint16_t space;

	if (size > (EVE_CMD_FIFO_SIZE - 4))
	{
		eve_printf_debug("Requested free space exceeds coprocessor FIFO\n");
		return 0;
	}

	eve_assert(!phost->CmdWaiting);
	phost->CmdWaiting = true;

	space = phost->CmdSpace;

#if 1
	/* Optimization.
	Only update space if more space is needed than already known available,
	or when not actually waiting for any space */
	if (space < size || !size)
		space = EVE_Cmd_space(phost);
	if (!checkWait(phost, space))
		return 0;
#endif

	/* Wait until there's sufficient space */
	while (space < size)
	{
		space = EVE_Cmd_space(phost); /* This already calls fetchAsync */
		if (!handleWait(phost, space))
			return 0;
	}

	/* Sufficient space */
	if (phost->CmdAsyncPumpIdle && !handleWait(phost, space)) /* Pump idle if more value were fetched */
		return false; /* Fail in case idle wait requested exit */
	phost->CmdWaiting = false;
	return space;
}

/**
 * @brief Wait until Coprocessor finished logo animation
 *
 * @param phost Pointer to Hal context
 * @return true True if ok
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Cmd_waitLogo(EVE_HalContext *phost)
{
	uint16_t rp;
	uint16_t wp;

	eve_assert(!phost->CmdWaiting);
	phost->CmdWaiting = true;

	do
	{
		rp = EVE_Cmd_rp(phost);
		wp = EVE_Cmd_wp(phost);
		if (rp != 0)
			fetchAsync(phost, rp); /* Always fetch pending reads when internal free space is updated so we do not overwrite anything */
		if (!handleWait(phost, rp))
			return false;

	} while ((wp != 0) || (rp != 0));
	resetAsync(phost, rp, EVE_CMD_ASYNC_STATUS_CLEARED); /* Read pointer resets after logo, rather than continuing where it left off, so assume we lost anything beyond what was tracked */

	phost->CmdWaiting = false;
	return true;
}

/** Wait for a 32-bit value that was set by `EVE_CoCmd_memWrite32(phost, ptr, value)`.
 * @return true when the value is found.
 * @return false otherwise
 * when the coprocessor has flushed, or a coprocessor fault occured.
 */
EVE_HAL_EXPORT bool EVE_Cmd_waitRead32(EVE_HalContext *phost, uint32_t ptr, uint32_t value)
{
	uint16_t rp;
	uint16_t wp;

	eve_assert(!phost->CmdWaiting);
	phost->CmdWaiting = true;
	while ((rp = EVE_Cmd_rp(phost)) != (wp = EVE_Cmd_wp(phost)))
	{
		if (EVE_Hal_rd32(phost, ptr) == value)
		{
			/* Expected value has been read */
			phost->CmdWaiting = false;
			return true;
		}
		fetchAsync(phost, rp); /* Always fetch pending reads when internal free space is updated so we do not overwrite anything */
		if (!handleWait(phost, rp))
		{
			phost->CmdSpace = (rp - wp - 4) & EVE_CMD_FIFO_MASK;
			return false;
		}
	}

	/* Command buffer empty */
	phost->CmdSpace = EVE_CMD_FIFO_SIZE - 4;
	if ((fetchAsync(phost, rp) || phost->CmdAsyncPumpIdle) && !handleWait(phost, rp)) /* Pump idle if more value were fetched */
		return false; /* Fail in case idle wait requested exit */
	phost->CmdWaiting = false;
	return EVE_Hal_rd32(phost, ptr) == value;
}

/** Updates the current read pointer and fetches any unread asynchronous value reads. Does not pump idle */
EVE_HAL_EXPORT void EVE_Cmd_fetchAsync(EVE_HalContext *phost)
{
	fetchAsync(phost, EVE_Cmd_rp(phost));
}

static void initializeSlot(EVE_HalContext *phost, uint8_t slot, uint16_t addr)
{
	EVE_CmdAsyncState *state = &phost->CmdAsyncState[slot];

	if (state->Status != EVE_CMD_ASYNC_STATUS_FREE)
	{
		eve_printf_debug("Re-using non-free async slot %d (previous status: %d)\n",
		    slot, state->Status);
	}

	/* Increment sequence number for this slot */
	state->Seq = (state->Seq + 1) & EVE_CMD_PROMISE_SEQ_MASK;
	if (state->Seq == EVE_CMD_PROMISE_SEQ_INVALID)
		state->Seq = (state->Seq + 1) & EVE_CMD_PROMISE_SEQ_MASK;

	eve_assert(addr == (addr & EVE_CMD_FIFO_MASK)); /* Internal call, should already be validated */
	state->Status = EVE_CMD_ASYNC_STATUS_WAITING;
	state->Addr = addr;
	state->Value = 0;
	state->Skip = 0;
	state->Flags = 0;

	/* Add to waiting queue */
	phost->CmdAsyncWaiting[phost->CmdAsyncWaitingWp] = slot;
	phost->CmdAsyncWaitingWp = (phost->CmdAsyncWaitingWp + 1) & EVE_CMD_ASYNC_MASK;
	eve_cmd_async_printf_debug("Allocated async slot %d for addr 0x%04x, current arp=%d, awp=%d\n",
	    slot, addr, phost->CmdAsyncWaitingRp, phost->CmdAsyncWaitingWp);
}

static bool isSlotAvailable(EVE_CmdAsyncState *state)
{
	/* Free slots are immediately available */
	if (state->Status == EVE_CMD_ASYNC_STATUS_FREE)
		return true;

	/* Non-waiting slots that have exceeded skip limit are available */
	if (!EVE_CMD_ASYNC_STATUS_IS_WAITING(state->Status)
	    && state->Skip >= EVE_CMD_ASYNC_SKIP_LIMIT)
		return true;

	return false;
}

static EVE_CmdPromise createPromise(EVE_HalContext *phost, uint16_t addr, bool recursed)
{
	EVE_CmdPromise promise;
	uint8_t startSlot = phost->CmdAsyncSlot;
	uint8_t slot = startSlot;
	uint8_t maxSkip = 0;
	uint8_t maxSkipSlot = 0;
	bool foundSlot = false;

	eve_assert((addr & EVE_CMD_FIFO_MASK) == addr);

	/* Find next available slot using round-robin approach */
	do
	{
		EVE_CmdAsyncState *state = &phost->CmdAsyncState[slot];

		if (isSlotAvailable(state))
		{
			/* Found an available slot */
			foundSlot = true;
			break;
		}

		/* Track slot with highest skip count for fallback */
		if (state->Status && !EVE_CMD_ASYNC_STATUS_IS_WAITING(state->Status))
		{
			if (state->Skip < 255)
				++state->Skip;
			if (state->Skip > maxSkip)
			{
				maxSkip = state->Skip;
				maxSkipSlot = slot;
			}
		}

		/* Move to next slot */
		slot = (slot + 1) & EVE_CMD_ASYNC_MASK;

	} while (slot != startSlot);

	/* If no free slot found, expire the slot with highest skip count (only in the recursion steps if still no free slots) */
	if (recursed && !foundSlot && maxSkip > 0)
	{
		slot = maxSkipSlot;
		foundSlot = true;
		eve_printf_debug("Expiring async slot %d (skip count: %d)\n", slot, maxSkip);
	}

	if (foundSlot && ((phost->CmdAsyncWaitingWp + 1) & EVE_CMD_ASYNC_MASK) == phost->CmdAsyncWaitingRp)
	{
		eve_cmd_async_printf_debug("Async slot waiting queue at limit\n");
		foundSlot = false;
	}

	if (!foundSlot)
	{
		/* All slots are waiting */
		eve_assert(phost->CmdAsyncWaitingWp != phost->CmdAsyncWaitingRp); /* If this is equal, we deadlocked */
		if (recursed)
		{
			eve_printf_debug("All async slots in use, none available\n");
			return EVE_CMD_PROMISE_INVALID;
		}
		else
		{
			eve_cmd_async_printf_debug("All async slots in use, wait for pending promises. Consider increasing EVE_CMD_ASYNC_MAX\n");
			uint32_t waitingNb = (phost->CmdAsyncWaitingWp - phost->CmdAsyncWaitingRp) & EVE_CMD_ASYNC_MASK;
			uint32_t waitOffset = max(1, waitingNb / 4); /* Wait for 1/4 or at least one of the pending promises to have processed */
			uint32_t waitIdx = (phost->CmdAsyncWaitingRp + waitOffset) & EVE_CMD_ASYNC_MASK;
			EVE_CmdAsyncState *state = &phost->CmdAsyncState[phost->CmdAsyncWaiting[waitIdx]];
			/* construct promise handle from state */
			EVE_CmdPromise waitPromise;
			waitPromise.Idx = phost->CmdAsyncWaiting[waitIdx];
			waitPromise.Seq = state->Seq;
			EVE_Cmd_waitPromise(phost, NULL, waitPromise); /* There may be a coprocessor fault state after this */
			return createPromise(phost, addr, true);
		}
	}

	/* Initialize the selected slot */
	initializeSlot(phost, slot, addr);

	/* Move to next slot for next allocation */
	phost->CmdAsyncSlot = (slot + 1) & EVE_CMD_ASYNC_MASK;

	/* Create promise handle */
	promise.Idx = slot;
	promise.Seq = phost->CmdAsyncState[slot].Seq;

	return promise;
}

static void failLastPromise(EVE_HalContext *phost, EVE_CmdPromise promise)
{
	if (promise.Seq == EVE_CMD_PROMISE_SEQ_INVALID)
		return; /* Already invalid */
		/* Assume all the other parameters are valid, this is an fresh internally generated promise, not a value passed by the user */
	/* This was the last created promise, so undo it */
	if (phost->CmdAsyncWaitingRp != phost->CmdAsyncWaitingWp)
	{
		--phost->CmdAsyncWaitingWp;
		phost->CmdAsyncWaitingWp &= EVE_CMD_ASYNC_MASK;
		eve_assert(phost->CmdAsyncWaiting[phost->CmdAsyncWaitingWp] == promise.Idx);
		eve_cmd_async_printf_debug("Reclaimed async slot %d due to write failure, current arp=%d awp=%d\n", promise.Idx, phost->CmdAsyncWaitingRp, phost->CmdAsyncWaitingWp);
	}
	EVE_CmdAsyncState *state = &phost->CmdAsyncState[promise.Idx];
	state->Status = EVE_CMD_ASYNC_STATUS_FAULT;
}

static EVE_CmdPromise rdAsync(EVE_HalContext *phost, bool write, uint32_t value)
{
	uint16_t wp;

	/* Cannot write to the coprocessor buffer inside a waiting loop */
	eve_assert(!phost->CmdWaiting);

	/* Cannot process a 32-bit value while a partial uint8 or uint16 write is ongoing */
	eve_assert(phost->CmdBufferIndex == 0);

	if (!EVE_CMD_CHECK_SUPPORT_CMDB)
	{
		wp = phost->CmdWp; /* In non-CMDB mode we can keep the write open */
	}
	else
	{
	}

	/* Set up the promise before actually advancing the write pointer */
	EVE_CmdPromise promise = createPromise(phost, wp, false); /* May be (promise.Seq == EVE_CMD_PROMISE_SEQ_INVALID), but don't abort halfway write unless hardware fault */

	if (write)
	{
		if (!EVE_Cmd_wr32(phost, value)) /* If we're in a CmdFunc this will open the writing session again */
			failLastPromise(phost, promise);
	}
	else
	{
		if (phost->CmdSpace < 4 && !EVE_Cmd_waitSpace(phost, 4))
		{
			failLastPromise(phost, promise);
		}
		else
		{
			eve_assert(phost->CmdSpace >= 4);
			phost->CmdSpace -= 4;
			wp += 4;
			wp &= EVE_CMD_FIFO_MASK;
			if (!EVE_CMD_CHECK_SUPPORT_CMDB)
			{
				phost->CmdWp = wp;
				if (phost->Status != EVE_STATUS_WRITING)
					EVE_Hal_wr16(phost, REG_CMD_WRITE, wp); /* Write new write pointer directly if we're not in an open writing session at all */
				else if (!phost->CmdFunc)
					endFunc(phost); /* Only push the write pointer if we're not actively writing a whole function */
			}
			else
			{
			}
		}
	}

	return promise;
}

/** Asynchronous read-out of the next 32-bit value in the coprocessor buffer.
This advances the write pointer as if a value were written. The initial value will be undefined
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_Cmd_rdAsync(EVE_HalContext *phost)
{
	/* `write` is false, so rdAsync never sends the value to the chip, but the
	 * placeholder still surfaces in debug logs, so use a recognizable no-op
	 * token. CMD_NOP is undefined on FT80x single-target builds; fall back to
	 * the FT81X CMD_NOP literal (0xFFFFFF8B) so the debug value is consistent. */
#ifdef CMD_NOP
	return rdAsync(phost, false, CMD_NOP);
#else
	return rdAsync(phost, false, 0xFFFFFF8BUL);
#endif
}

/** Asynchronous read-out of the next 32-bit value in the coprocessor buffer.
This writes the given value into the command buffer as a placeholder
*/
EVE_HAL_EXPORT EVE_CmdPromise EVE_Cmd_rdAsyncWr32(EVE_HalContext *phost, uint32_t value)
{
	return rdAsync(phost, true, value);
}

/** Check the current status of a slot without affecting it */
EVE_HAL_EXPORT EVE_CMD_ASYNC_STATUS EVE_Cmd_peekPromise(EVE_HalContext *phost, EVE_CmdPromise promise, bool fetch)
{
	if (fetch && !phost->CmdWaiting) /* Do not fetch manually while inside a waiting loop, reads are already scheduled automatically */
		fetchAsync(phost, EVE_Cmd_rp(phost));
	if (promise.Seq == EVE_CMD_PROMISE_SEQ_INVALID)
		return EVE_CMD_ASYNC_STATUS_INVALID;
	if (promise.Idx >= EVE_CMD_ASYNC_MAX)
		return EVE_CMD_ASYNC_STATUS_INVALID;
	EVE_CmdAsyncState *state = &phost->CmdAsyncState[promise.Idx];
	if (promise.Seq != state->Seq)
		return EVE_CMD_ASYNC_STATUS_EXPIRED;
	return state->Status ? state->Status : EVE_CMD_ASYNC_STATUS_CONSUMED;
}

/** Read the status and value of an asynchronous read.
Check return status using:
- EVE_CMD_ASYNC_STATUS_IS_SUCCESS(status)
- EVE_CMD_ASYNC_STATUS_IS_FAILED(status)
- EVE_CMD_ASYNC_STATUS_IS_WAITING(status)
On failure, you can check which exact failure status was used */
EVE_HAL_EXPORT EVE_CMD_ASYNC_STATUS EVE_Cmd_readPromise(EVE_HalContext *phost, uint32_t *result, EVE_CmdPromise promise, bool fetch)
{
	if (fetch && !phost->CmdWaiting) /* Do not fetch manually while inside a waiting loop, reads are already scheduled automatically */
		fetchAsync(phost, EVE_Cmd_rp(phost));
	if (promise.Seq == EVE_CMD_PROMISE_SEQ_INVALID)
		return EVE_CMD_ASYNC_STATUS_INVALID;
	if (promise.Idx >= EVE_CMD_ASYNC_MAX)
		return EVE_CMD_ASYNC_STATUS_INVALID;
	EVE_CmdAsyncState *state = &phost->CmdAsyncState[promise.Idx];
	if (promise.Seq != state->Seq)
		return EVE_CMD_ASYNC_STATUS_EXPIRED; /* Early exit on validation states */
	EVE_CMD_ASYNC_STATUS status = state->Status;
	eve_assert(status); /* FREE is an invalid status here */
	if (!EVE_CMD_ASYNC_STATUS_IS_WAITING(status)) /* Either failure or success of a valid promise, else we are still waiting */
	{
		/* Return value */
		if (result && EVE_CMD_ASYNC_STATUS_IS_SUCCESS(status))
			*result = state->Value;
		/* Release slot */
		++state->Seq;
		state->Status = EVE_CMD_ASYNC_STATUS_FREE;
	}
	return status;
}

/**
 * @brief Wait for a single asynchronous read promise to complete
 *
 * @param phost Pointer to Hal context
 * @param result Pointer to store the result value (if NULL, promise is not consumed)
 * @param promise The promise to wait for
 * @return EVE_CMD_ASYNC_STATUS The final status of the promise
 */
EVE_HAL_EXPORT EVE_CMD_ASYNC_STATUS EVE_Cmd_waitPromise(EVE_HalContext *phost, uint32_t *result, EVE_CmdPromise promise)
{
	uint16_t rp;
	EVE_CMD_ASYNC_STATUS status;

	/* Cannot wait inside a waiting loop */
	eve_assert(!phost->CmdWaiting);

	/* Early validation */
	if (promise.Seq == EVE_CMD_PROMISE_SEQ_INVALID)
		return EVE_CMD_ASYNC_STATUS_INVALID;
	if (promise.Idx >= EVE_CMD_ASYNC_MAX)
		return EVE_CMD_ASYNC_STATUS_INVALID;

	EVE_CmdAsyncState *state = &phost->CmdAsyncState[promise.Idx];
	if (promise.Seq != state->Seq)
		return EVE_CMD_ASYNC_STATUS_EXPIRED;

	/* Check if already completed */
	status = state->Status;
	eve_assert(status); /* FREE is an invalid status here */
	if (!EVE_CMD_ASYNC_STATUS_IS_WAITING(status))
	{
		/* Already done */
		if (result)
		{
			/* Read and consume the promise */
			return EVE_Cmd_readPromise(phost, result, promise, false);
		}
		else
		{
			/* Just return status without consuming */
			return status;
		}
	}

	eve_assert(!phost->CmdWaiting);
	phost->CmdWaiting = true;

	/* Wait until this specific promise is resolved */
	do
	{
		rp = EVE_Cmd_rp(phost);

		/* Check for coprocessor fault */
		if (!checkWait(phost, rp))
		{
			phost->CmdSpace = (rp - EVE_Cmd_wp(phost) - 4) & EVE_CMD_FIFO_MASK;
			phost->CmdWaiting = false;
			return state->Status ? state->Status : EVE_CMD_ASYNC_STATUS_CONSUMED;
		}

		/* Fetch any completed async reads */
		fetchAsync(phost, rp);

		/* Check if our promise was resolved */
		if (!state->Status || !EVE_CMD_ASYNC_STATUS_IS_WAITING(state->Status))
			break;

		/* Handle waiting (idle, callbacks, etc.) */
		if (!handleWait(phost, rp))
		{
			phost->CmdSpace = (rp - EVE_Cmd_wp(phost) - 4) & EVE_CMD_FIFO_MASK;
			phost->CmdWaiting = false;
			return state->Status ? state->Status : EVE_CMD_ASYNC_STATUS_CONSUMED;
		}
	} while (!state->Status || EVE_CMD_ASYNC_STATUS_IS_WAITING(state->Status));

	/* Pump idle if more values were fetched or idle was flagged */
	if (phost->CmdAsyncPumpIdle && !handleWait(phost, rp))
	{
		phost->CmdWaiting = false;
		return state->Status ? state->Status : EVE_CMD_ASYNC_STATUS_CONSUMED; /* Fail in case idle wait requested exit */
	}

	phost->CmdWaiting = false;

	/* Promise is now resolved */
	if (result)
	{
		/* Read and consume the promise */
		return EVE_Cmd_readPromise(phost, result, promise, false);
	}
	else
	{
		/* Just return status without consuming */
		return state->Status ? state->Status : EVE_CMD_ASYNC_STATUS_CONSUMED;
	}
}

/*********************
** SYNCHRONIZATION **
*********************/

/**
 * @brief Place a synchronization marker in the command stream
 *
 * @param phost Pointer to Hal context
 * @return EVE_CmdSync Sync handle, or EVE_CMD_SYNC_INVALID on failure
 */
EVE_HAL_EXPORT EVE_CmdSync EVE_Cmd_sync(EVE_HalContext *phost)
{
	uint32_t syncId;
	uint16_t wp;

	eve_assert(!phost->CmdWaiting);
	eve_assert(phost->CmdBufferIndex == 0);

	/* Handle uninitialized state (everything starts as 0) */
	if (phost->CmdSyncNext == EVE_CMD_SYNC_INVALID)
		phost->CmdSyncNext = 1;

	/* Check fault state first */
	if (phost->CmdFault)
		return EVE_CMD_SYNC_INVALID;

		/* Get write pointer */
	if (!EVE_CMD_CHECK_SUPPORT_CMDB)
	{
		wp = phost->CmdWp;
	}
	else
	{
	}

	/* Buffer empty check */
	if (!EVE_CMD_FAULT(phost->CmdSpace) && phost->CmdSpace == EVE_CMD_FIFO_SIZE - 4)
	{
		/* Fetch any pending async reads - buffer is empty so all should be complete */
		uint16_t rp = EVE_Cmd_rp(phost);
		fetchAsync(phost, rp);

		/* Check for fault after fetch */
		if (EVE_CMD_FAULT(rp))
			return EVE_CMD_SYNC_INVALID;

		/* Buffer is empty - sync completes immediately */
		/* Reuse last syncId if still valid and already complete */
		if (phost->CmdSyncLastId != EVE_CMD_SYNC_INVALID
		    && !EVE_CMD_SYNC_LE(phost->CmdSyncLastId, phost->CmdSyncReset)
		    && EVE_CMD_SYNC_LE(phost->CmdSyncLastId, phost->CmdSyncCompleted))
		{
			eve_cmd_async_printf_debug("Sync marker %u reused (buffer empty, already complete)\n",
			    phost->CmdSyncLastId);
			return phost->CmdSyncLastId;
		}

		syncId = phost->CmdSyncNext++;
		if (phost->CmdSyncNext == EVE_CMD_SYNC_INVALID)
			phost->CmdSyncNext = 1;
		updateSyncCompleted(phost, syncId);
		phost->CmdSyncLastPromise = EVE_CMD_PROMISE_INVALID;
		phost->CmdSyncLastId = syncId;
		eve_cmd_async_printf_debug("Sync marker %u immediate (buffer empty)\n", syncId);
		return syncId;
	}

	/* Address of last 4 bytes written */
	uint16_t lastAddr = (wp - 4) & EVE_CMD_FIFO_MASK;

	/* Check if we can reuse the last sync promise */
	if (phost->CmdSyncLastPromise.Seq != EVE_CMD_PROMISE_SEQ_INVALID
	    && phost->CmdSyncLastPromise.Idx < EVE_CMD_ASYNC_MAX
	    && phost->CmdSyncLastId != EVE_CMD_SYNC_INVALID
	    && !EVE_CMD_SYNC_LE(phost->CmdSyncLastId, phost->CmdSyncReset))
	{
		EVE_CmdAsyncState *state = &phost->CmdAsyncState[phost->CmdSyncLastPromise.Idx];

		/* Validate: sequence matches, still waiting, same address */
		if (state->Seq == phost->CmdSyncLastPromise.Seq
		    && state->Status == EVE_CMD_ASYNC_STATUS_WAITING
		    && (state->Flags & EVE_CMD_ASYNC_FLAG_SYNC)
		    && state->Addr == lastAddr)
		{
			eve_cmd_async_printf_debug("Sync marker %u reused (promise still waiting at 0x%04x)\n",
			    phost->CmdSyncLastId, lastAddr);
			return phost->CmdSyncLastId;
		}
	}

	/* Check if lastAddr already processed via CmdAsyncRpLast.
	   Only the exact "rp caught up to wp" case is safe (rpDelta == 0).
	   The chip's rp can never be past wp, so any non-zero delta here
	   is modular-negative -- rp is behind wp -- and the sync is NOT yet complete. */
	uint16_t rpDelta = (phost->CmdAsyncRpLast - lastAddr - 4) & EVE_CMD_FIFO_MASK;
	if (rpDelta == 0)
	{
		syncId = phost->CmdSyncNext++;
		if (phost->CmdSyncNext == EVE_CMD_SYNC_INVALID)
			phost->CmdSyncNext = 1;
		updateSyncCompleted(phost, syncId);
		phost->CmdSyncLastPromise = EVE_CMD_PROMISE_INVALID;
		phost->CmdSyncLastId = syncId;
		eve_cmd_async_printf_debug("Sync marker %u immediate (addr 0x%04x already processed)\n",
		    syncId, lastAddr);
		return syncId;
	}

	/* Create new sync slot */
	syncId = phost->CmdSyncNext++;
	if (phost->CmdSyncNext == EVE_CMD_SYNC_INVALID)
		phost->CmdSyncNext = 1;

	EVE_CmdPromise promise = createPromise(phost, lastAddr, false);

	if (promise.Seq == EVE_CMD_PROMISE_SEQ_INVALID)
	{
		/* Failed to allocate - restore sync ID */
		--phost->CmdSyncNext;
		if (phost->CmdSyncNext == EVE_CMD_SYNC_INVALID)
			phost->CmdSyncNext = 0xFFFFFFFF;
		return EVE_CMD_SYNC_INVALID;
	}

	EVE_CmdAsyncState *state = &phost->CmdAsyncState[promise.Idx];
	state->Flags = EVE_CMD_ASYNC_FLAG_SYNC;
	state->Value = syncId;

	phost->CmdSyncLastPromise = promise;
	phost->CmdSyncLastId = syncId;

	eve_cmd_async_printf_debug("Sync marker %u created at slot %u, addr 0x%04x\n",
	    syncId, promise.Idx, lastAddr);

	return syncId;
}

/**
 * @brief Check if a sync marker has completed (non-blocking)
 *
 * @param phost Pointer to Hal context
 * @param sync Sync handle from EVE_Cmd_sync
 * @return EVE_CMD_ASYNC_STATUS Use IS_SUCCESS/FAILED/WAITING macros to check
 */
EVE_HAL_EXPORT EVE_CMD_ASYNC_STATUS EVE_Cmd_isSyncComplete(EVE_HalContext *phost, EVE_CmdSync sync)
{
	if (sync == EVE_CMD_SYNC_INVALID)
		return EVE_CMD_ASYNC_STATUS_INVALID;

	/* Invalidated by reset? */
	if (EVE_CMD_SYNC_LE(sync, phost->CmdSyncReset))
		return EVE_CMD_ASYNC_STATUS_RESET;

	/* Already known complete? */
	if (EVE_CMD_SYNC_LE(sync, phost->CmdSyncCompleted))
		return EVE_CMD_ASYNC_STATUS_READY;

	/* Fetch latest without blocking */
	if (!phost->CmdWaiting)
		fetchAsync(phost, EVE_Cmd_rp(phost));

	/* Check again after fetch */
	if (EVE_CMD_SYNC_LE(sync, phost->CmdSyncReset))
		return EVE_CMD_ASYNC_STATUS_RESET;

	if (EVE_CMD_SYNC_LE(sync, phost->CmdSyncCompleted))
		return EVE_CMD_ASYNC_STATUS_READY;

	return EVE_CMD_ASYNC_STATUS_WAITING;
}

/**
 * @brief Wait for a sync marker to complete
 *
 * @param phost Pointer to Hal context
 * @param sync Sync handle from EVE_Cmd_sync
 * @return true on success, false on coprocessor fault, reset, or wait abort
 */
EVE_HAL_EXPORT bool EVE_Cmd_waitSync(EVE_HalContext *phost, EVE_CmdSync sync)
{
	uint16_t rp;
	EVE_CMD_ASYNC_STATUS status;

	if (sync == EVE_CMD_SYNC_INVALID)
		return false;

	/* Already complete or failed? */
	status = EVE_Cmd_isSyncComplete(phost, sync);
	if (!EVE_CMD_ASYNC_STATUS_IS_WAITING(status))
		return EVE_CMD_ASYNC_STATUS_IS_SUCCESS(status);

	eve_assert(!phost->CmdWaiting);
	phost->CmdWaiting = true;

	for (;;)
	{
		rp = EVE_Cmd_rp(phost);

		if (!checkWait(phost, rp))
		{
			phost->CmdWaiting = false;
			return false;
		}

		fetchAsync(phost, rp);

		/* Check if reset */
		if (EVE_CMD_SYNC_LE(sync, phost->CmdSyncReset))
		{
			phost->CmdWaiting = false;
			return false;
		}

		/* Check if complete */
		if (EVE_CMD_SYNC_LE(sync, phost->CmdSyncCompleted))
			break;

		if (!handleWait(phost, rp))
		{
			phost->CmdWaiting = false;
			return false;
		}
	}

	/* Pump idle if flagged */
	if (phost->CmdAsyncPumpIdle && !handleWait(phost, EVE_Cmd_rp(phost)))
	{
		phost->CmdWaiting = false;
		return false;
	}

	phost->CmdWaiting = false;
	return true;
}

/**
 * @brief Get highest completed sync ID
 *
 * @param phost Pointer to Hal context
 * @return EVE_CmdSync Highest completed sync ID
 */
EVE_HAL_EXPORT EVE_CmdSync EVE_Cmd_syncCompleted(EVE_HalContext *phost)
{
	if (!phost->CmdWaiting) /* Skip update if done within waiting state */
	{
		fetchAsync(phost, EVE_Cmd_rp(phost));
		if (phost->CmdAsyncPumpIdle)
		{
			EVE_Hal_idle(phost);
			phost->CmdAsyncPumpIdle = false;
		}
	}
	return phost->CmdSyncCompleted;
}

/** Restore the internal state of EVE_Cmd.
 * Call this after manually writing to the coprocessor buffer
 */
EVE_HAL_EXPORT void EVE_Cmd_restore(EVE_HalContext *phost)
{
	uint16_t rp = EVE_Cmd_rp(phost);
	resetAsync(phost, rp, EVE_CMD_ASYNC_STATUS_CLEARED);
	EVE_Cmd_wp(phost);
	EVE_Cmd_space(phost);
}

/* end of file */
