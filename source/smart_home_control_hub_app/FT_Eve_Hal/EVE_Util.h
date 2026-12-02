/**
 * @file EVE_Util.h
 * @brief EVE HAL framework utilities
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

#ifndef EVE_UTIL__H
#define EVE_UTIL__H
#include "EVE_HalDefs.h"

/***************
** PARAMETERS **
***************/

#if (defined(_WIN32) || defined(__linux__))
typedef enum EVE_BOOTUP_RESUME
{
	EVE_BOOTUP_RESUME_NORMAL = 0,
	EVE_BOOTUP_RESUME_CONTINUE,
	/* EVE_BOOTUP_RESUME_ABORT, */
} EVE_BOOTUP_RESUME;

typedef enum EVE_BOOTUP_STATUS
{
	EVE_BOOTUP_STATUS_FAILED = 0,
	EVE_BOOTUP_STATUS_SUCCESS,
	EVE_BOOTUP_STATUS_PENDING,
} EVE_BOOTUP_STATUS;
#endif

typedef struct EVE_BootupParameters
{
	/** Clock PLL multiplier (ft81x: 5, 60MHz, bt81x: 6, 72MHz) */
	EVE_81X_PLL_FREQ_T SystemClock;

	/** External oscillator (default: false) */
	bool ExternalOsc;

	/** SPI */

#if (defined(_WIN32) || defined(__linux__))
	EVE_BOOTUP_STATUS *StatusResult; /**< Defer bootup sequence intermediately in case of delay or failure */
	EVE_BOOTUP_RESUME Resume;
#endif

} EVE_BootupParameters;

typedef struct EVE_ConfigParameters
{
	/** @name Display configuration */
	/** @{ */

	int16_t Width; /**< Line buffer width (pixels) */
	int16_t Height; /**< Screen and render height (lines) */
	int16_t HCycle;
	int16_t HOffset;
	int16_t HSync0;
	int16_t HSync1;
	int16_t VCycle;
	int16_t VOffset;
	int16_t VSync0;
	int16_t VSync1;
	uint8_t PCLK; /**< Pixel clock divisor (0 = disable), REG_PCLK. On BT820 (LVDS support) this refers to TXCLKDIV+1 */
	int8_t PCLKPol;

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	/** Pixels per clock, multiplier. 1, 2, or 4 */
	uint8_t PixelsPerClock;
#endif

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
	int8_t Swizzle;
	int8_t CSpread;
	uint8_t OutBitsR;
	uint8_t OutBitsG;
	uint8_t OutBitsB;
	bool Dither;
#endif

	uint32_t RefClkFreq; /**< Reference clock frequency (system clock 60MHz, 72MHz, etc on BT8xx, or pixel clock 572Mhz etc on BT82x) */

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT815)
	bool AdaptiveFramerate;
#endif

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT817)
	bool PClk2X;
	uint16_t PClkFreq;
	int16_t AhHCycleMax;
#endif


#endif

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	/** Allocate a swapchain at the back of RAM_G, ahead of any RAM_G used by the extracted coprocessor ROM */
	int16_t SwapchainFormat;
#endif

	/** @} */

} EVE_ConfigParameters;

/** Display resolution presets.
@note Also update `s_DisplayResolutions` and `s_DisplayNames` in EVE_Util.c around ln 50,
as well as `EVE_Util_configDefaults` around ln 500, when adding display presets. */
typedef enum EVE_DISPLAY_T
{
	EVE_DISPLAY_DEFAULT = 0, /**< 0 */

	/** Landscape */
	EVE_DISPLAY_QVGA_320x240_56Hz,
	EVE_DISPLAY_WQVGA_480x272_60Hz, /**< Landscape */
	EVE_DISPLAY_WVGA_800x480_74Hz, /**< Landscape */
	EVE_DISPLAY_WSVGA_1024x600_59Hz, /**< Landscape */
	EVE_DISPLAY_HDTV_1280x720_58Hz, /**< Landscape */
	EVE_DISPLAY_WXGA_1280x800_57Hz, /**< Landscape */
	EVE_DISPLAY_FHD_1920x1080_60Hz, /**< Landscape */
	EVE_DISPLAY_WUXGA_1920x1200_90Hz, /**< Landscape */
	EVE_DISPLAY_WUXGA_1920x1200_60Hz, /**< Landscape (maximum refresh rate) */

	/** Portrait */
	EVE_DISPLAY_HVGA_320x480_60Hz,

	/** IDM2040 */
	EVE_DISPLAY_WVGA_800x480_W860_60Hz,
	EVE_DISPLAY_WQVGA_480x480_48Hz,

	/** Riverdi */
	EVE_DISPLAY_RIVERDI_IPS35_62Hz,
	EVE_DISPLAY_RIVERDI_IPS43_58Hz, /**< Riverdi */
	EVE_DISPLAY_RIVERDI_IPS50_63Hz, /**< Riverdi */
	EVE_DISPLAY_RIVERDI_IPS70_59Hz, /**< Riverdi */
	EVE_DISPLAY_RIVERDI_IPS101_59Hz, /**< Riverdi */

	EVE_DISPLAY_NB,

} EVE_DISPLAY_T;

/**********************
** INIT AND SHUTDOWN **
**********************/

/** @name INIT AND SHUTDOWN */
/** @{ */

/** Get the default bootup parameters. */
EVE_HAL_EXPORT void EVE_Util_bootupDefaults(EVE_HalContext *phost, EVE_BootupParameters *bootup);

/** Boot up the device. Obtains the chip Id. Sets up clock and SPI speed. */
EVE_HAL_EXPORT bool EVE_Util_bootup(EVE_HalContext *phost, EVE_BootupParameters *bootup);

/** Get the default configuration parameters for the specified display. */
EVE_HAL_EXPORT void EVE_Util_configDefaults(EVE_HalContext *phost, EVE_ConfigParameters *config, EVE_DISPLAY_T display);

/** Get the default configuration parameters for the specified display parameters. */
EVE_HAL_EXPORT bool EVE_Util_configDefaultsEx(EVE_HalContext *phost, EVE_ConfigParameters *config, uint32_t width, uint32_t height, uint32_t refreshRate, uint32_t hsfWidth);

/** Boot up the device. Configures the display, resets or initializes coprocessor state. */
EVE_HAL_EXPORT bool EVE_Util_config(EVE_HalContext *phost, EVE_ConfigParameters *config);

/** Complementary of bootup. Does not close the HAL context. */
EVE_HAL_EXPORT void EVE_Util_shutdown(EVE_HalContext *phost);

/** Sets the display list to a blank cleared screen. */
EVE_HAL_EXPORT void EVE_Util_clearScreen(EVE_HalContext *phost);

/** Get the current touch transform matrix, unrotated and unmirrored. */
EVE_HAL_EXPORT void EVE_Util_getNormalizedTouchTransform(
    EVE_HalContext *phost,
    int32_t *outA, int32_t *outB, int32_t *outC,
    int32_t *outD, int32_t *outE, int32_t *outF);

/** Apply a touch transform in normalized (no swap, no mirror) form to the current display rotation and size. */
EVE_HAL_EXPORT void EVE_Util_setNormalizedTouchTransformFrom(
    EVE_HalContext *phost,
    int32_t inA, int32_t inB, int32_t inC,
    int32_t inD, int32_t inE, int32_t inF);

/** Resets the coprocessor.
To be used after a coprocessor fault, or to exit CMD_LOGO.
After a reset, flash will be in attached state (not in full speed).
Coprocessor will be set to the latest API level. */
EVE_HAL_EXPORT bool EVE_Util_resetCoprocessor(EVE_HalContext *phost);

/** Calls EVE_Util_bootup and EVE_Util_config using the default parameters */
EVE_HAL_EXPORT bool EVE_Util_bootupConfig(EVE_HalContext *phost);
/** @} */

/**********************
** INTERACTIVE SETUP **
**********************/

/** @name INTERACTIVE SETUP */
/** @{ */

/** Command line device selection utility */
#if (defined(_WIN32) || defined(__linux__))
EVE_HAL_EXPORT void EVE_Util_selectDeviceInteractive(EVE_CHIPID_T *chipId, size_t *deviceIdx);
#else
static inline void EVE_Util_selectDeviceInteractive(EVE_CHIPID_T *chipId, size_t *deviceIdx)
{
	*chipId = EVE_SUPPORT_CHIPID;
	*deviceIdx = -1;
}
#endif

/** Command line display selection utility */
static inline void EVE_Util_selectDisplayInteractive(EVE_DISPLAY_T *display)
{
	*display = EVE_DISPLAY_DEFAULT;
}

static inline void EVE_Util_selectFlashFileInteractive(eve_tchar_t *flashPath, size_t flashPathSize, bool *updateFlash, bool *updateFlashFirmware, const EVE_HalParameters *params, const eve_tchar_t *flashFile)
{
	flashPath[0] = '\0';
	*updateFlash = false;
	*updateFlashFirmware = false;
}

static inline void EVE_Util_uploadFlashFileInteractive(EVE_HalContext *phost, const eve_tchar_t *flashPath, bool updateFlashFirmware)
{
	/* no-op */
}


/** Command line device selection utility.
Provides selection of flash file, and option to write the flash file to the device.
Parameter `flashFile` is only relevant for Windows build.
Falls back to no interactivity on FT9XX platform */
EVE_HAL_EXPORT bool EVE_Util_openDeviceInteractive(EVE_HalContext *phost, const eve_tchar_t *flashFile);

/** Calls EVE_Util_bootup and EVE_Util_config using the default parameters.
Falls back to no interactivity on FT9XX platform */
EVE_HAL_EXPORT bool EVE_Util_bootupConfigInteractive(EVE_HalContext *phost, EVE_DISPLAY_T display);

/** Forces a coprocessor fault, useful for triggering a delayed reset (TODO: Remove this) */
EVE_HAL_EXPORT void EVE_Util_forceFault(EVE_HalContext *phost, const char *err);

/** @} */

/* Check if the host is still running. Returns false when the emulator
window has been closed. Always returns true for hardware hosts. */
EVE_HAL_EXPORT bool EVE_Util_isRunning(EVE_HalContext *phost);

#endif /* #ifndef EVE_HAL_INCL__H */

/* end of file */
