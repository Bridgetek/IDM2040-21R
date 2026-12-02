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

#include "Esd_Context.h"
#include "Esd_Utility.h"

#include "Esd_GpuAlloc.h"
#include "Esd_LittleFS.h"
#include "Esd_Scissor.h"
#include "Esd_BitmapHandle.h"
#include "Esd_TouchTag.h"
#include "Esd_CoWidget.h"


//
// Globals
//
ESD_CORE_EXPORT Esd_Context *Esd_CurrentContext = NULL;
ESD_CORE_EXPORT EVE_HalContext *Esd_Host = NULL; // Pointer to current s_Host
ESD_CORE_EXPORT Esd_GpuAlloc *Esd_GAlloc = NULL; // Pointer to current s_GAlloc

#ifdef ESD_MEMORYPOOL_ALLOCATOR
ESD_CORE_EXPORT Esd_MemoryPool *Esd_MP = NULL;
#endif

//
// External definitions
//
#if defined(_DEBUG)
void Esd_CheckTypeSizes();
#endif

void Esd_CoWidget_Render();

// When not in the simulation, use the Esd_Main__Start etc symbols
// as exported by the single Application logic document included
#define Esd_IsRunning__ESD() true

//
// Constants
//
#define FT_WELCOME_MESSAGE "Copyright (C) Bridgetek Pte Ltd\n"

ESD_CORE_EXPORT void Esd_SetCurrent(Esd_Context *ec)
{
	Esd_CurrentContext = ec;
	Esd_Host = &ec->HalContext;
	Esd_GAlloc = &ec->GpuAlloc;
}

ESD_CORE_EXPORT void Esd_Defaults(Esd_Parameters *ep)
{
	memset(ep, 0, sizeof(Esd_Parameters));
	ep->RenderIntervalMs = 100;
#ifdef ESD_FLASH_FILES
#ifdef _WIN32
	wcscpy_s(ep->FlashFilePaths[ESD_FLASH_BT815], _countof(ep->FlashFilePaths[ESD_FLASH_BT815]), L"__Flash.bin");
#else
	strcpy(ep->FlashFilePaths[ESD_FLASH_BT815], "__Flash.bin");
#endif
#endif
#ifdef ESD_MEMORYPOOL_ALLOCATOR
	ep->MaxPoolMemory = 72456;
	ep->IdealPoolMemory = 36228;
#endif
}

bool cbCmdWait(struct EVE_HalContext *phost)
{
	Esd_Context *ec = (Esd_Context *)phost->UserContext;

	/* Loop an idle task instead of doing nothing */
	if (ec->Idle)
		ec->Idle(ec->UserContext);
	/* EVE_Hal_idle(&ec->HalContext); */ /* Already called by EVE HAL */
	ec->SwapIdled = true;

	return Esd_IsRunning__ESD() && !ec->RequestStop;
}

ESD_CORE_EXPORT void Esd_Initialize()
{
	EVE_Hal_initialize();

	eve_printf_debug(FT_WELCOME_MESSAGE);

#if defined(_DEBUG)
	Esd_CheckTypeSizes();
#endif
}



ESD_CORE_EXPORT bool Esd_Open(Esd_Context *ec, Esd_Parameters *ep)
{
	EVE_HalContext *phost;
	EVE_CHIPID_T chipId;
	size_t deviceIdx;

	memset(ec, 0, sizeof(Esd_Context));
	ec->ClearColor = 0x212121;
	ec->Start = ep->Start;
	ec->Update = ep->Update;
	ec->Render = ep->Render;
	ec->Idle = ep->Idle;
	ec->End = ep->End;
	ec->UserContext = ep->UserContext;
	ec->EventDrivenRendering = ep->EventDrivenRendering;
	ec->RenderIntervalMs = ep->RenderIntervalMs;

	Esd_SetCurrent(ec);


	/* Interactive device selection */
	EVE_Util_selectDeviceInteractive(&chipId, &deviceIdx);

	{
		EVE_HalParameters params;
#ifdef ESD_FLASH_FILES
		bool updateFlash = false;
		bool updateFlashFirmware = false;
		eve_tchar_t flashPath[260];
		flashPath[0] = '\0';
#endif

		EVE_Hal_defaultsEx(&params, deviceIdx);
		params.UserContext = ec;
		params.CbCmdWait = cbCmdWait;

#ifdef ESD_FLASH_FILES
		if (chipId >= EVE_BT815 || (chipId <= 0 && ep->FlashFilePaths[EVE_gen(chipId) - EVE3][0]))
		{
			EVE_Util_selectFlashFileInteractive(flashPath, sizeof(flashPath) / sizeof(flashPath[0]), &updateFlash, &updateFlashFirmware, &params, ep->FlashFilePaths[(chipId > 0) ? (EVE_gen(chipId) - EVE3) : 0]); /* FIXME: EVE_Util_selectFlashFileInteractive needs to take all the options, as it detects chipId as well */
		}
#endif


		if (!EVE_Hal_open(&ec->HalContext, &params))
			return false;

#ifdef ESD_FLASH_FILES
		if (updateFlash && flashPath[0])
			EVE_Util_uploadFlashFileInteractive(&ec->HalContext, flashPath, updateFlashFirmware);
#endif
	}

	phost = &ec->HalContext;
	if (!(EVE_Util_bootupConfigInteractive(phost, EVE_DISPLAY_DEFAULT)))
	{
		EVE_Hal_close(&ec->HalContext);
		return false;
	}

	// TODO: Load and store calibration somewhere in persistent storage (LittleFS, SD card, or other reserved area)
	{
	}

	esd_scope()
	{
		/* Show spinner at startup */
		EVE_CoCmd_dlStart(phost);
		EVE_CoDl_clearColorRgb_ex(phost, ec->ClearColor); // Set CLEAR_COLOR_RGB from user var
		EVE_CoDl_clearTag(phost, EVE_TAG_NONE); // Always default to 255, so no touch = 0, touch non-tag = 255
		EVE_CoDl_clear(phost, true, true, true);
		EVE_CoDl_colorRgb_ex(phost, ~(ec->ClearColor));
		Esd_CoWidget_Spinner(Esd_Update, phost->Width >> 1, phost->Height >> 1, 0, 0);
		ec->SpinnerPopup = false;
		ec->SpinnerPopped = true;
	}

	ec->GpuAlloc.TotalMemorySize = RAM_G_SIZE;
	ec->GpuAlloc.TotalReserved = RAM_G_SIZE - RAM_G_AVAILABLE;
	Esd_GpuAlloc_SetGen(&ec->GpuAlloc, EVE_GEN);
	Esd_GpuAlloc_Reset(&ec->GpuAlloc);

#ifdef ESD_MEMORYPOOL_ALLOCATOR
	eve_printf_debug("[Esd MemoryPool] use user config mem allocation, config as max %d, ideal %d\n",
	    (int)ep->MaxPoolMemory, ep->IdealPoolMemory < ep->MaxPoolMemory ? (int)ep->IdealPoolMemory : (int)ep->MaxPoolMemory);
	Esd_MP = Esd_MemoryPool_Init(
	    ep->MaxPoolMemory, ep->IdealPoolMemory < ep->MaxPoolMemory ? ep->IdealPoolMemory : ep->MaxPoolMemory);
#endif

	Esd_BitmapHandle_Initialize();

	return true;
}

ESD_CORE_EXPORT uint32_t Esd_Loader_setupMediaFifo(uint32_t extraOptions)
{
	return extraOptions;
}

static void Esd_Loader_releaseMediaFifo(Esd_Context *ec)
{
	(void)ec;
}

ESD_CORE_EXPORT void Esd_Close(Esd_Context *ec)
{
	/* Close the loader-owned media fifo registers if our buffer is still active,
	 * then release the RAM_G allocation. (No-op on invalid handle.) */
	Esd_Loader_releaseMediaFifo(ec);
	Esd_ProcessFree();
#ifdef ESD_LITTLEFS_FLASH
	Esd_LittleFS_Unmount();
#endif
	EVE_Hal_close(&ec->HalContext);

#ifdef ESD_MEMORYPOOL_ALLOCATOR
	eve_printf_debug("[Esd MemoryPool] esd close, memory usage is %d\n", (int)Esd_MemoryPool_GetTotalUsed(Esd_MP));
	Esd_MemoryPool_Destroy(Esd_MP);
	Esd_MP = NULL;
#endif

	memset(ec, 0, sizeof(Esd_Context));
	Esd_CurrentContext = NULL;
	Esd_Host = NULL;
	Esd_GAlloc = NULL;
}

ESD_CORE_EXPORT void Esd_Release()
{
	EVE_Hal_release();
}

ESD_CORE_EXPORT void Esd_Loop(Esd_Context *ec)
{
	EVE_HalContext *phost = &ec->HalContext;
	Esd_SetCurrent(ec);
	(void)phost;

	if (!Esd_IsRunning__ESD() || ec->RequestStop)
		return;

	Esd_Start(ec);
	ec->RenderRequested = true; // Always draw the first application frame
	uint32_t lastRenderMs = ec->Millis;

	while (Esd_IsRunning__ESD() && !ec->RequestStop)
	{
		Esd_Update(ec);
		if (ec->EventDrivenRendering && ec->RenderIntervalMs && (uint32_t)(ec->Millis - lastRenderMs) >= ec->RenderIntervalMs)
		{
			ec->RenderRequested = true;
		}

		bool render = !ec->EventDrivenRendering || ec->RenderRequested || ec->ShowLogo || ec->ShowingLogo
		    || ec->SpinnerPopup || ec->SpinnerPopped;
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT815)
		render = render || (EVE_CHIPID >= EVE_BT815 && ec->AnimationChannelsActive);
#endif
		if (render)
		{
			// Consume the request before rendering so a later callback can
			// request another frame without losing it at the swap wait.
			ec->RenderRequested = false;
			Esd_Render(ec); // Build display list and issue CMD_SWAP
		}
		bool swapped = render && !ec->SpinnerPopped;
		if (!Esd_WaitSwap(ec))
			ec->RenderRequested = true;
		else if (swapped)
		{
			Esd_GpuAlloc_Update(Esd_GAlloc); // Reclaim assets absent from the completed display list
			lastRenderMs = EVE_millis();
		}
	}

	Esd_Stop(ec);
}

ESD_CORE_EXPORT void Esd_Start(Esd_Context *ec)
{
	Esd_SetCurrent(ec);

	// Initialize framework
	ec->Frame = 0;
	ec->UpdateCount = 0;
	ec->Millis = EVE_millis();
	EVE_HalContext *phost = &ec->HalContext;
	// Initialize storage
	EVE_Util_loadSdCard(phost);
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
		EVE_CoCmd_sdAttach(phost, 0);
#endif

	// Initialize application
	if (ec->Start)
	{
		ec->Start(ec->UserContext);
	}
}

ESD_CORE_EXPORT void Esd_Update(Esd_Context *ec)
{
	//printf("==============Esd_Update====================\n");
	uint32_t ms;

	EVE_HalContext *phost = &ec->HalContext;
	Esd_SetCurrent(ec);
	++ec->UpdateCount;

	// Restore initial frame values
	// EVE_CoCmd_loadIdentity(phost); // ?
	Esd_ProcessFree();
	phost->SuppressErrorOverlay = false; // Re-enable the debug error overlay each frame; managed loads re-suppress it before each load

	if (ec->ShowLogo)
		return;
	if (ec->ShowingLogo)
		ec->Millis = EVE_millis(); // Reset time

	// Verify initialization
	EVE_Util_loadSdCard(phost); // Does this really need phost???

	// Idle at least once every frame
	ec->LoopState = ESD_LOOPSTATE_IDLE;
	if (!ec->SwapIdled)
	{
		if (ec->Idle)
			ec->Idle(ec->UserContext);
		EVE_Hal_idle(phost);
	}

	// Update GUI state before render
	ec->LoopState = ESD_LOOPSTATE_UPDATE;
	ms = EVE_millis(); // Calculate frame time delta
	ec->DeltaMs = ms - ec->Millis;
	ec->Millis = ms;
	Esd_TouchTag_Update(NULL); // Update touch
	if (ec->AnimationChannelsSetup)
		ec->AnimationChannelsActive = EVE_Hal_rd32(phost, REG_ANIM_ACTIVE);
	else
		ec->AnimationChannelsActive = 0;
	if (ec->Update)
		ec->Update(ec->UserContext);
		// Esd_Timer_UpdateGlobal(); // TODO

#ifdef ESD_MEMORYPOOL_ALLOCATOR
	eve_printf_debug_once("[Esd MemoryPool] esd update, memory usage is %d\n", (int)Esd_MemoryPool_GetTotalUsed(Esd_MP));
#endif

	// Return to idle state inbetween
	ec->LoopState = ESD_LOOPSTATE_IDLE;
}

ESD_CORE_EXPORT void Esd_Render(Esd_Context *ec)
{
	printf("----------- Esd_Render ---------------\n\n");
	EVE_HalContext *phost = &ec->HalContext;
	Esd_SetCurrent(ec);

	if (ec->ShowLogo)
	{
		ec->ShowLogo = false;
		ec->ShowingLogo = true;
		Esd_BeginLogo();
		return;
	}

	if (ec->ShowingLogo)
	{
		ec->ShowingLogo = false;
		Esd_EndLogo();
	}

	if (ec->HalContext.CmdFault)
	{
		/* Don't process render if update faulted */
		return;
	}

	// Age bitmap handles only when building a replacement display list.
	Esd_BitmapHandle_FrameStart(&ec->HandleState);

	// Process all coprocessor commands
	ec->LoopState = ESD_LOOPSTATE_RENDER;
#if defined(_DEBUG)
	{
		// This will cause a dark red screen in case background video incorrectly swaps the display
		EVE_Hal_startTransfer(phost, EVE_TRANSFER_WRITE, RAM_DL);
		EVE_Hal_transfer32(phost, CLEAR_COLOR_RGB(0x40, 0x00, 0x20));
		EVE_Hal_transfer32(phost, CLEAR(1, 1, 1));
		EVE_Hal_transfer32(phost, DISPLAY());
		EVE_Hal_endTransfer(phost);
	}
#endif
	// Open the allocator epoch scope for the main frame DL segment. Assets
	// resolved while building the frame stay pinned against pressure
	// eviction until the frame's close sync completes. Render target
	// widgets nest their own scopes inside this one; this outer scope is
	// what keeps assets referenced before a render target stash pinned
	// while nested targets complete.
	Esd_GpuAlloc_OpenScope(Esd_GAlloc);

	EVE_CoCmd_dlStart(phost);
	Esd_CoWidget_Render();
	EVE_CoDl_clearColorRgb_ex(phost, ec->ClearColor); // Set CLEAR_COLOR_RGB from user var
	EVE_CoDl_clearTag(phost, EVE_TAG_NONE); // Always default to 255, so no touch = 0, touch non-tag = 255
	EVE_CoDl_clear(phost, true, true, true);
	if (ec->Render)
		ec->Render(ec->UserContext);

	if (ec->SpinnerPopup)
	{
		// Spinner used for switching longer loading pages with bitmaps etc
		EVE_CoDl_colorRgb_ex(phost, ~(ec->ClearColor));
		Esd_CoWidget_Spinner(Esd_Update, ec->SpinnerX, ec->SpinnerY, ec->SpinnerStyle, ec->SpinnerScale);
		ec->SpinnerPopup = false;
		ec->SpinnerPopped = true;
	}
	else if (ec->SpinnerPopped)
	{
		Esd_CoWidget_Stop(Esd_Update);
		ec->SpinnerPopped = false;
	}

	if (!ec->SpinnerPopped) // FIXME: On BT820, don't swap here if the spinner was just stopped, the DL was not actually written
	{
		EVE_CoDl_display(phost);
		EVE_CoDl_display(phost);//#215, append one extra Display instruction to avoid bitmap corruption issue caused by BT81x IC bug
		EVE_CoCmd_swap(phost);
		Esd_BitmapHandle_OnSwap(NULL, NULL); /* Call after swap, since this doesn't write any DL */
	}

	// Close the allocator epoch scope for the main frame DL segment
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
	{
		if (!ec->SpinnerPopped)
		{
			// The close sync must land after the render engine finished
			// sampling the frame's assets, hence the graphics finish. On a
			// coprocessor fault the sync is invalid and the epoch stays
			// pinned until Esd_WaitSwap's recovery barrier resolves it.
			EVE_CoCmd_graphicsFinish(phost);
			Esd_GpuAlloc_CloseScope(Esd_GAlloc, EVE_Cmd_sync(phost));
		}
		else
		{
			// Spinner takeover: CMD_SPINNER keeps re-rendering this DL
			// (render-to-texture needs a re-render + swap per animation
			// tick), so the frame's assets stay sampled until CMD_STOP. A
			// sync placed here would complete while the takeover is still
			// sampling them. Hold the scope open instead (open scopes pin
			// their assets against ScopedFree release, pressure eviction,
			// and SyncBarrier) and close it from the stop branch in the
			// next Esd_Render, after the takeover ends.
			ec->SpinnerScopeHeld = true;
		}
	}
	else
#endif
	{
		// Pre-BT820: scope tracking is a no-op (GA3 uses the Update sweep)
		Esd_GpuAlloc_CloseScope(Esd_GAlloc, EVE_CMD_SYNC_INVALID);
	}

	// Replacement for Ft_Gpu_Hal_WaitCmdfifo_empty(phost); with idle function
	ec->LoopState = ESD_LOOPSTATE_IDLE;

	// Advance frame count
	++ec->Frame;
}

ESD_CORE_EXPORT void Esd_ResetCoprocessor(Esd_Context *ec)
{
	EVE_HalContext *phost = &ec->HalContext;
	(void)phost; /* Unused on single-target builds where EVE_CHIPID collapses to a constant. */
	/* Reset the coprocessor and all cached ESD state after a fault. Caller must ensure the
	 * fault is isolated (command FIFO flushed clean before the faulting operation). */
#if defined(_DEBUG)
	/* The HAL shows a coprocessor-fault error overlay at fault detection; keep it on screen
	 * briefly before EVE_Util_resetCoprocessor restores RAM_G and clears it */
	if (phost->DebugMessageVisible)
		EVE_sleep(1000);
#endif
	EVE_Util_resetCoprocessor(phost);
	Esd_BitmapHandle_Reset(&ec->HandleState);
	ec->AnimationChannelsSetup = 0;
#ifdef ESD_LITTLEFS_FLASH
	if (ec->LittleFs.Unflushed)
	{
		ec->LittleFs.CmdFault = true;
		Esd_GpuAlloc_Free(Esd_GAlloc, ec->LittleFs.EraseHandle);
	}
#endif
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	/* Re-attach the SD card: the reset cleared the chip's FS state too, and
	 * the next CMD_FS* would silently fail otherwise. Idempotent if no card. */
	if (EVE_CHIPID >= EVE_BT820)
		EVE_CoCmd_sdAttach(phost, 0);
#endif
	ec->HasReset = true;
	ec->RenderRequested = true; // The active display list was lost in the reset

	// Post-reset recovery: nothing queued before the reset is in flight
	// anymore. Unsticks the deferred free queue and resolves any epochs
	// whose close sync never landed due to the fault.
	Esd_GpuAlloc_SyncBarrier(Esd_GAlloc);
}

ESD_CORE_EXPORT bool Esd_WaitSwap(Esd_Context *ec)
{
	EVE_HalContext *phost = &ec->HalContext;
	Esd_SetCurrent(ec);
	(void)phost;

	ec->SwapIdled = false;
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820 && !ec->SpinnerPopped)
		EVE_CoCmd_graphicsFinish(phost);
#endif
	EVE_Cmd_waitFlush(&ec->HalContext);
	ec->HasReset = false;

	/* Reset the coprocessor in case of fault */
	if (ec->HalContext.CmdFault)
	{
		Esd_ResetCoprocessor(ec);

		return false;
	}

	while (EVE_Hal_rd8(phost, REG_DLSWAP) != 0)
		; // TODO: Handle wait abort

	// Every placed sync has completed: the wait flush drained the FIFO, and
	// outside a spinner takeover the graphics finish covers the render
	// engine too. During a takeover the engine is still re-rendering the
	// held frame's DL, but that frame's scope is still open
	// (SpinnerScopeHeld: no close sync was placed), so the barrier leaves
	// its assets pinned. Retire epochs and deferred frees in one
	// declaration. (ESD's loop is stop-and-wait per frame; a future
	// pipelined loop would instead feed UpdateFree(EVE_Cmd_syncCompleted())
	// incrementally and drop this barrier.)
	Esd_GpuAlloc_SyncBarrier(Esd_GAlloc);
	// The loader's media FIFO is temporary and no coprocessor command is
	// using it after the flush. Release it even if no new frame was rendered.
	Esd_Loader_releaseMediaFifo(ec);

	return true;
}

ESD_CORE_EXPORT void Esd_Stop(Esd_Context *ec)
{
	Esd_SetCurrent(ec);

	// Cleanup application (generally unreachable)
	ec->LoopState = ESD_LOOPSTATE_NONE;
	// Esd_Timer_CancelGlobal(); // TODO
	if (ec->End)
		ec->End(ec->UserContext);
}

/* Implements a generic main function, for reference only */
/*
int Esd_Main(int argc, char *argv[])
{
    Esd_Initialize();

    Esd_Parameters ep;
    Esd_Defaults(&ep);
    ep.Start = Main_Start;
    ep.Update = Main_Update;
    ep.Render = Main_Render;
    ep.Idle = Main_Idle;
    ep.End = Main_End;
    Esd_Context ec;

    Esd_Open(&ec, &ep);
    Esd_Loop(&ec);
    Esd_Close(&ec);

    Esd_Release();
    return EXIT_SUCCESS;
}
*/

/* end of file */
