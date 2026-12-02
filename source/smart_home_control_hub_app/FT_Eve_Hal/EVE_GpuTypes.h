/**
 * @file EVE_GpuTypes.h
 * @brief Defines EVE hardware values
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

#ifndef EVE_GPU_TYPES__H
#define EVE_GPU_TYPES__H
#include "EVE_Config.h"

/***********
** MACROS **
***********/

#define EVE_GPU_NUMCHAR_PERFONT (128)
#define EVE_GPU_FONT_TABLE_SIZE (148)

/** @name SPI channel options */
/** @{ */

typedef enum EVE_SPI_CHANNELS_T
{
	EVE_SPI_SINGLE_CHANNEL = 0x00, /**< 0x00 */
	EVE_SPI_DUAL_CHANNEL = 0x01, /**< 0x01 */
	EVE_SPI_QUAD_CHANNEL = 0x02, /**< 0x02 */
} EVE_SPI_CHANNELS_T;

typedef enum EVE_SPI_DUMMY_BYTES_T
{
	EVE_SPI_ONE_DUMMY_BYTE = 0x00, /**< 0x00 */
	EVE_SPI_TWO_DUMMY_BYTES = 0x04, /**< 0x04 */
} EVE_SPI_DUMMY_BYTES_T;

/** @} */

/** @name APIs for Host Commands */
/** @{ */

typedef enum EVE_PLL_SOURCE_T
{
	EVE_INTERNAL_OSC = 0x48, /**< 0x48, default */
	EVE_EXTERNAL_OSC = 0x44, /**< 0x44 */
} EVE_PLL_SOURCE_T;

typedef enum EVE_PLL_FREQ_T
{
	EVE_PLL_48M = 0x62, /**< 0x62, default */
	EVE_PLL_36M = 0x61, /**< 0x61 */
	EVE_PLL_24M = 0x64, /**< 0x64 */
} EVE_PLL_FREQ_T;

typedef enum EVE_POWER_MODE_T
{
	EVE_ACTIVE_M = 0x00, /**< 0x00 */
	EVE_STANDBY_M = 0x41, /**< 0x41, default */
	EVE_SLEEP_M = 0x42, /**< 0x42 */
	EVE_POWERDOWN_M = 0x50, /**< 0x50 */
} EVE_POWER_MODE_T;

/** @} */

typedef enum EVE_81X_PLL_FREQ_T
{
	EVE_SYSCLK_DEFAULT = 0x00, /**< 0x00, default 60mhz on ft810,
	48mhz on ft800 */
	EVE_SYSCLK_48M = 0x04, /**< 0x04 */
	EVE_SYSCLK_36M = 0x03, /**< 0x03 */
	EVE_SYSCLK_24M = 0x02, /**< 0x02 */
} EVE_81X_PLL_FREQ_T;


#define EVE_CORE_RESET (0x68)

/** @name BT82X Host Commands */
/** @{ */

typedef enum EVE_82X_SPI_PREFIX_T
{
	EVE_82X_SPI_ACTIVE = 0x00,
	EVE_82X_SPI_COMMAND = 0xFF,
} EVE_82X_SPI_PREFIX_T;

/**
 * BT82X host commands are 5 bytes, start with 0xFF (EVE_82X_SPI_COMMAND), followed by the command,
 * and then 3 bytes of arguments. Commands are ignored in Dual and Quad channel mode. */
typedef enum EVE_82X_SPI_COMMANDS_T
{
	/** Wake up the system. Activate 150µs after power-on. First byte is 0x00 (EVE_82X_SPI_ACTIVE) rather than 0xFF */
	EVE_82X_ACTIVE = 0x00,
	/** Place the system into Standby mode. Clocks stop. Call ACTIVE to wake up */
	EVE_82X_STANDBY = 0xE0,
	/** TODO: DOC */
	EVE_82X_SLEEP = 0xE1,
	/** Place the system into Power Down mode. SPI remains active. Call ACTIVE to wake up */
	EVE_82X_POWERDOWN = 0xE2,
	/** TODO: DOC */
	EVE_82X_TESTCFG = 0xE3,
	/** Program System PLL memory */
	EVE_82X_SETPLLSP1 = 0xE4,
	/** Program System PLL lock period */
	EVE_82X_SETPLLLOCK1 = 0xE5,
	/** Program 4-bit clock divider setting for the system clock */
	EVE_82X_SETCLKDIV = 0xE6,
	/** Reset, see EVE_82X_RESET_OPTIONS_T */
	EVE_82X_RESET = 0xE7,
	/** Program the boot sequence configuration register */
	EVE_82X_SETBOOTCFG = 0xE8,
	/** Control the handling of the booth sequence configuration register */
	EVE_82X_BOOTCFGEN = 0xE9,
	/** Program a delay when PSW is switched on */
	EVE_82X_PSW_ON_DELAY = 0xEA,
	/** Program the DDR DRAM type definition register, SPIS_DDRTYPE. Used to bypass OTP configured OTP_DDRTYPE */
	EVE_82X_SETDDRTYPE = 0xEB,
	/** Program a general purpose register, SPIS_GPREG */
	EVE_82X_SETGPREG = 0xEC,
} EVE_82X_SPI_COMMANDS_T;

typedef enum EVE_82X_RESET_OPTIONS_T
{
	/** System reset pulse */
	EVE_82X_RESET_PULSE = 0x00,
	/** Hold system reset active */
	EVE_82X_RESET_ACTIVE = 0x02,
	/** Release the system reset */
	EVE_82X_RESET_REMOVAL = 0x20,
} EVE_82X_RESET_OPTIONS_T;

/** @} */

/** FT81x and FT80x font table structure
 * \n Font table address in ROM can be found by reading the address from 0xFFFFC location.
 * \n 16 font tables are present at the address read from location 0xFFFFC
 * \n All the values are in bytes
 */
typedef struct EVE_Gpu_Fonts
{
	/* All the values are in bytes */
	/** Width of each character font from 0 to 127 */
	uint8_t FontWidth[EVE_GPU_NUMCHAR_PERFONT];
	/** Bitmap format of font wrt bitmap formats supported by FT800 - L1, L4, L8 */
	uint32_t FontBitmapFormat;
	/** Font line stride in FT800 ROM */
	uint32_t FontLineStride;
	/** Font width in pixels */
	uint32_t FontWidthInPixels;
	/** Font height in pixels */
	uint32_t FontHeightInPixels;
	/** Pointer to font graphics raw data */
	uint32_t PointerToFontGraphicsData;
} EVE_Gpu_Fonts;


#endif /* #ifndef EVE_GPU_TYPES__H */

/* end of file */