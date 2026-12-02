/**
 * @file EVE_MediaFifo.h
 * @brief EVE's mediafifo controller
 *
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

#ifndef EVE_MEDIAFIFO__H
#define EVE_MEDIAFIFO__H
#include "EVE_HalDefs.h"

/**************************
** COPROCESSOR MEDIAFIFO **
***************************/


#define EVE_MediaFifo_set(phost, address, size) (false)
#define EVE_MediaFifo_close(phost) ((void)0)
#define EVE_MediaFifo_rp(phost) (0)
#define EVE_MediaFifo_wp(phost) (0)
#define EVE_MediaFifo_space(phost) (~0)
#define EVE_MediaFifo_wrMem(phost, buffer, size, transfered) (false)
#define EVE_MediaFifo_wrProgMem(phost, buffer, size, transfered) (false)
#define EVE_MediaFifo_waitFlush(phost) (false)
#define EVE_MediaFifo_waitSpace(phost, size) (false)


#endif /* #ifndef EVE_HAL_INCL__H */

/* end of file */