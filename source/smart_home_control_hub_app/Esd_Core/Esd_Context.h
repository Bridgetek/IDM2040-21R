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

#ifndef ESD_CONTEXT___H
#define ESD_CONTEXT___H

#include "Esd_Base.h"
#include "Esd_GpuAlloc.h"
#include "Esd_LittleFS.h"
#include "Esd_Scissor.h"
#include "Esd_BitmapHandle.h"
#include "Esd_TouchTag.h"

#ifdef ESD_MEMORYPOOL_ALLOCATOR
#include "Esd_MemoryPool.h"
#endif

#define ESD_MULTIGRADIENT_CACHE

#ifdef __cplusplus
extern "C" {
#endif

/* Runtime context of ESD */
typedef struct
{
	EVE_HalContext HalContext; //< Pointer to current s_Host
	Esd_GpuAlloc GpuAlloc; //< Pointer to current s_GAlloc
	uint32_t Millis; //< Time in milliseconds for current frame
	uint32_t DeltaMs; //< Delta time in milliseconds between frames
	uint32_t Frame; //< Number of times Render has been called
	uint32_t UpdateCount; //< Number of times Update has been called, including skipped render cycles
	bool RenderRequested; //< A visible change requires a new display list
	bool EventDrivenRendering; //< Enabled by ESD_EVENT_DRIVEN_RENDERING in generated project startup
	uint32_t RenderIntervalMs; //< Event-driven mode: periodic render interval; zero is infinite (default 100 ms)
	esd_rgb32_t ClearColor; //< Screen clear color (default is 0x212121)
	uint8_t LoopState; //< Current state of loop

	bool RequestStop; //< Flag to stop the loop

	bool ShowLogo; //< True to pop up logo during next render
	bool SpinnerPopup;
	uint16_t SpinnerX;
	uint16_t SpinnerY;
	uint16_t SpinnerStyle;
	uint16_t SpinnerScale;

	bool HasReset; //< True if the coprocessor reset during in the previous frame
	bool SwapIdled; //< True if idled during swap
	bool SpinnerPopped; //< Spinner launched through SpinnerPopup is currently visible
	bool SpinnerScopeHeld; //< BT820: frame allocator scope held open across the spinner takeover; closed by the stop branch in Esd_Render
	bool ShowingLogo; //< Logo is currently showing (animation already finished)
	void *CmdOwner; //< Owner of currently long-running coprocessor function (sketch, spinner, etc.)
	bool CmdIsSpinner; //< Whether the current running function is the spinner

	void *DeferredFree;

	Esd_HandleState HandleState;

	Esd_GpuHandle MultiGradientGpuHandle; //< Multi gradient rendering bitmap
	uint16_t MultiGradientCell; //< Next available cell in the bitmap
#ifdef ESD_MULTIGRADIENT_CACHE
	int16_t MultiGradientCacheIdx;
	struct
	{
		uint16_t Values[16];
		bool Alpha;
	} MultiGradientCache[8];
#endif


	uint32_t AnimationChannelsReserved; //< Reserved animation channels, bitfield
	uint32_t AnimationChannelsSetup; //< Channels which have been set up, may be reset due to coprocessor fault
	uint32_t AnimationChannelsActive; //< Channels which are active (from register REG_ANIM_ACTIVE)




#ifdef ESD_LITTLEFS_FLASH
	EVE_LittleFs LittleFs; //< Self-contained LittleFS state (moved out of Esd_Context)
#endif

	/* Callbacks called by Esd_Loop */
	Esd_Callback Start;
	Esd_Callback Update;
	Esd_Callback Render;
	Esd_Callback Idle;
	Esd_Callback End;
	void *UserContext;

} Esd_Context;


/* Size of the RAM_G ring buffer that ESD Core's resource loader uses as the
 * staging area for MEDIAFIFO-backed asset loads (INFLATE / LOADIMAGE / LOADASSET
 * from FILE and PROGMEM sources). Routing the asset payload through a RAM_G
 * fifo instead of the cocmd FIFO isolates trailing bytes from the command
 * stream, defending against malformed/malicious JPEG/PNG/deflate inputs that
 * could otherwise hide coprocessor commands past the decoder's end-of-stream
 * marker. 32 KB is enough to keep the decoder fed across the round-trip
 * latency of a USB-to-SPI host bridge; can be overridden by the build system
 * for tighter RAM_G budgets or to amortize larger reads. */
#ifndef ESD_LOADER_MEDIAFIFO_SIZE
#define ESD_LOADER_MEDIAFIFO_SIZE (32u * 1024u)
#endif

#ifdef ESD_FLASH_FILES
#define ESD_FLASH_BT815 (EVE3 - EVE3)
#define ESD_FLASH_BT816 (EVE3 - EVE3)
#define ESD_FLASH_NB 1
#endif

/// Parameters for initializing an ESD context
typedef struct
{
	/* Callbacks called by Esd_Loop */
	Esd_Callback Start;
	Esd_Callback Update;
	Esd_Callback Render;
	Esd_Callback Idle;
	Esd_Callback End;
	void *UserContext;
	bool EventDrivenRendering; //< Use event-driven rendering; false renders every loop iteration
	uint32_t RenderIntervalMs; //< Event-driven mode: periodic redraw interval; zero renders every loop (default 100 ms)

	/* Run the emulator (BT8XXEMU) without creating a graphics window, and
	 * without audio. Ignored on real-hardware platforms. Intended for
	 * headless/CI runs (e.g. the LittleFS test suite) where no display or
	 * audio device is available and window/audio init would stall. */
	bool Headless;

#ifdef ESD_FLASH_FILES
	/* Flash file path */
	eve_tchar_t FlashFilePaths[ESD_FLASH_NB][260];
#endif

#ifdef ESD_MEMORYPOOL_ALLOCATOR
	/* Memory pool settings */
	size_t MaxPoolMemory;
	size_t IdealPoolMemory;
#endif
} Esd_Parameters;

extern ESD_CORE_EXPORT Esd_Context *Esd_CurrentContext; //< Pointer to current ESD context
extern ESD_CORE_EXPORT EVE_HalContext *Esd_Host; //< Pointer to current EVE hal context
extern ESD_CORE_EXPORT Esd_GpuAlloc *Esd_GAlloc; //< Pointer to current allocator

#ifdef ESD_MEMORYPOOL_ALLOCATOR
extern ESD_CORE_EXPORT Esd_MemoryPool *Esd_MP; //< Pointer to current allocator
#endif

#define ESD_CO_SCRATCH_HANDLE EVE_CO_SCRATCH_HANDLE

ESD_CORE_EXPORT void Esd_SetCurrent(Esd_Context *ec);

ESD_CORE_EXPORT void Esd_Initialize();
ESD_CORE_EXPORT void Esd_Release();

ESD_CORE_EXPORT void Esd_Defaults(Esd_Parameters *ep);
ESD_CORE_EXPORT bool Esd_Open(Esd_Context *ec, Esd_Parameters *ep);
ESD_CORE_EXPORT void Esd_Close(Esd_Context *ec);

/* Main loop, calls Esd_Start, Esd_Update, Esd_WaitSwap, and Esd_Stop */
ESD_CORE_EXPORT void Esd_Loop(Esd_Context *ec);

ESD_CORE_EXPORT void Esd_Start(Esd_Context *ec);
ESD_CORE_EXPORT void Esd_Update(Esd_Context *ec);
ESD_CORE_EXPORT void Esd_Render(Esd_Context *ec);
ESD_CORE_EXPORT bool Esd_WaitSwap(Esd_Context *ec);
ESD_CORE_EXPORT void Esd_Stop(Esd_Context *ec);

/// Reset the coprocessor and all cached ESD state after a fault, and set HasReset.
/// Only safe to call when the fault is isolated (the command FIFO was flushed clean beforehand).
ESD_CORE_EXPORT void Esd_ResetCoprocessor(Esd_Context *ec);

/// Ensure the loader-owned media fifo (ESD_LOADER_MEDIAFIFO_SIZE bytes in RAM_G,
/// allocated at Esd_Open) is configured as the active media fifo and OR OPT_MEDIAFIFO
/// into `extraOptions` for the caller to pass to an EVE_HAL *_ex loader. Returns
/// `extraOptions` unchanged if the loader fifo isn't available (unsupported chip,
/// allocation failed, EVE_SUPPORT_MEDIAFIFO not defined, or media fifo set failed).
///
/// Re-issues EVE_MediaFifo_set every call so the loader's buffer is re-established
/// after background video temporarily took over the media fifo registers. The
/// underlying EVE_MediaFifo_set is a no-op when address/size are already current.
ESD_CORE_EXPORT uint32_t Esd_Loader_setupMediaFifo(uint32_t extraOptions);

/// A function to get milliseconds for current frame
ESD_FUNCTION(Esd_GetMillis, Type = uint32_t, DisplayName = "Get Milliseconds", Category = EsdUtilities, Inline, Include = "Esd_Core.h")
static inline uint32_t Esd_GetMillis() { return Esd_CurrentContext->Millis; }

/// A function to get the difference in milliseconds since last frame Update call
ESD_FUNCTION(Esd_GetDeltaMs, Type = uint32_t, DisplayName = "Get Delta Ms", Category = EsdUtilities, Inline, Include = "Esd_Core.h")
static inline uint32_t Esd_GetDeltaMs() { return Esd_CurrentContext->DeltaMs; }

/// A function to get the current HAL context data structure
ESD_FUNCTION(Esd_GetHost, Type = EVE_HalContext *, DisplayName = "Get EVE Host", Category = EsdUtilities, Inline, Include = "Esd_Core.h")
static inline EVE_HalContext *Esd_GetHost() { return Esd_Host; }

ESD_FUNCTION(Esd_RequestRender, Type = void, DisplayName = "Request Render", Category = EsdUtilities, Inline, Include = "Esd_Core.h")
static inline void Esd_RequestRender(void)
{
	if (Esd_CurrentContext)
	{
		//printf("%s:%d: RenderRequested = true\n", __FUNCTION__, __LINE__);
		Esd_CurrentContext->RenderRequested = true;
	}
}

#ifdef ESD_MEMORYPOOL_ALLOCATOR
// ESD_FUNCTION(Esd_GetMemoryPool, Type = Esd_MemoryPool *, DisplayName = "Get EVE Memory Pool", Category = EsdUtilities, Inline, Include = "Esd_Core.h")
static inline Esd_MemoryPool *Esd_GetMemoryPool() { return Esd_MP; }
#endif

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ESD_CONTEXT__H */

/* end of file */
