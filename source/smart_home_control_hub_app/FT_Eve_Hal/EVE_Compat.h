/**
 * @file EVE_Compat.h
 * @brief EVE HAL compatibility utilities
 *
 * @author Bridgetek
 *
 * @date 2024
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

/*

This header file provides inline convenience functions to provide an easy mechanism
to port between different EVE generations.

*/

#ifndef EVE_COMPAT__H
#define EVE_COMPAT__H
#include "EVE_HalDefs.h"
#include "EVE_GpuDefs.h"

/**
 * @brief Read the touch co-ordinates for touch 4
 *
 * Reads from REG_CTOUCH_TOUCH4_XY on BT820, or REG_CTOUCH_TOUCH4_X and REG_CTOUCH_TOUCH4_Y on earlier EVE generations.
 *
 * @param phost Pointer to Hal context
 *
 * @return 32-bit value containing the touch co-ordinates
 */
static inline uint32_t EVE_Compat_rdRegCTouchTouch4XY(EVE_HalContext *phost)
{
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		return ((uint32_t)EVE_Hal_rd16(phost, REG_CTOUCH_TOUCH4_X) << 16)
		    | (EVE_Hal_rd16(phost, REG_CTOUCH_TOUCH4_Y));
#endif
	}
}

/**
 * @brief Read the volume for the playback channel
 *
 * Reads from REG_VOL_L_PB on BT820, or REG_VOL_PB on earlier EVE generations.
 *
 * @param phost Pointer to Hal context
 *
 * @return 8-bit value containing the volume
 */
static inline int32_t EVE_Compat_rdRegVolPB(EVE_HalContext *phost)
{
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		return EVE_Hal_rd8(phost, REG_VOL_PB);
#endif
	}
}

/**
 * @brief Write the volume for the playback channel
 *
 * Writes to REG_VOL_L_PB and REG_VOL_R_PB on BT820, or REG_VOL_PB on earlier EVE generations.
 *
 * @param phost Pointer to Hal context
 * @param vol 8-bit value containing the volume
 */
static inline void EVE_Compat_wrRegVolPB(EVE_HalContext *phost, uint8_t vol)
{
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		EVE_Hal_wr8(phost, REG_VOL_PB, vol);
#endif
	}
}

#endif /* #ifndef EVE_HAL_INCL__H */

/* end of file */
