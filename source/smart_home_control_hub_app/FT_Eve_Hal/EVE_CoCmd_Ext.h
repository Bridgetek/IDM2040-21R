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

/* Generated using ESE/reference/patch_parser */

#ifndef EVE_CO_CMD_EXT__H
#define EVE_CO_CMD_EXT__H

#include "EVE_CoCmd.h"

// error : inserted by coan: "#define EVE_COCMD_PATCH_BASE 0" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_CoCmd_Ext.h(72)

#ifdef EVE_COCMD_PATCH_BLUR
#if EVE_COCMD_PATCH_BLUR

#define CMD_BLURIMAGE (0xFFFFFF00 | 0xA3)
static inline void EVE_CoCmd_blurImage(EVE_HalContext *phost, uint32_t src, uint32_t dst, uint16_t fmt, uint16_t w, uint16_t h)
{
	EVE_MULTI_TARGET_CHECK(CMD_BLURIMAGE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dddwww(phost, CMD_BLURIMAGE, src, dst, fmt, w, h);
}

#define CMD_BLURSCREEN (0xFFFFFF00 | 0xA4)
static inline void EVE_CoCmd_blurScreen(EVE_HalContext *phost)
{
	EVE_MULTI_TARGET_CHECK(CMD_BLURSCREEN, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_d(phost, CMD_BLURSCREEN);
}

#define CMD_BLURDRAW (0xFFFFFF00 | 0xA5)
static inline void EVE_CoCmd_blurDraw(EVE_HalContext *phost)
{
	EVE_MULTI_TARGET_CHECK(CMD_BLURDRAW, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_d(phost, CMD_BLURDRAW);
}

#endif /* EVE_COCMD_PATCH_BLUR */
#else
#define EVE_COCMD_PATCH_BLUR 0
#endif /* EVE_COCMD_PATCH_BLUR */

#ifdef EVE_COCMD_PATCH_DIALOGS
#if EVE_COCMD_PATCH_DIALOGS

#define CMD_MESSAGEBOX (0xFFFFFF00 | 0x99)
static inline void EVE_CoCmd_messageBox(EVE_HalContext *phost, int16_t font, uint16_t options, const char *s)
{
	EVE_MULTI_TARGET_CHECK(CMD_MESSAGEBOX, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwz(phost, CMD_MESSAGEBOX, font, options, s);
}

#define CMD_TOOLTIP (0xFFFFFF00 | 0x9A)
static inline void EVE_CoCmd_toolTip(EVE_HalContext *phost, int16_t x, int16_t y, int16_t font, uint16_t options, const char *s)
{
	EVE_MULTI_TARGET_CHECK(CMD_TOOLTIP, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwwwz(phost, CMD_TOOLTIP, x, y, font, options, s);
}

#define CMD_TEXTSIZE (0xFFFFFF00 | 0xAA)
static inline void EVE_CoCmd_textSize(EVE_HalContext *phost, int16_t font, uint16_t options, const char *s, uint16_t w, uint16_t h)
{
	EVE_MULTI_TARGET_CHECK(CMD_TEXTSIZE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwzww(phost, CMD_TEXTSIZE, font, options, s, w, h);
}

#define OPT_MSGBGALPHA (0x00ff)
#define OPT_MSGTOP (0x0200)
#define OPT_MSGBOTTOM (0x0400)
#define OPT_MSGEDGE (0x0800)

#endif /* EVE_COCMD_PATCH_DIALOGS */
#else
#define EVE_COCMD_PATCH_DIALOGS 0
#endif /* EVE_COCMD_PATCH_DIALOGS */

#ifdef EVE_COCMD_PATCH_FEEDBACKICON
#if EVE_COCMD_PATCH_FEEDBACKICON

#define CMD_FEEDBACKICON (0xFFFFFF00 | 0xA8)
static inline void EVE_CoCmd_feedbackIcon(EVE_HalContext *phost, int16_t x, int16_t y, uint16_t r1, uint16_t r2, int16_t h)
{
	EVE_MULTI_TARGET_CHECK(CMD_FEEDBACKICON, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwwww(phost, CMD_FEEDBACKICON, x, y, r1, r2, h);
}

#endif /* EVE_COCMD_PATCH_FEEDBACKICON */
#else
#define EVE_COCMD_PATCH_FEEDBACKICON 0
#endif /* EVE_COCMD_PATCH_FEEDBACKICON */

#ifdef EVE_COCMD_PATCH_FSSNAPSHOT
#if EVE_COCMD_PATCH_FSSNAPSHOT

#define CMD_FSWRITE (0xFFFFFF00 | 0x91)
static inline void EVE_CoCmd_fsWrite(EVE_HalContext *phost, uint32_t dst, const char *filename, uint32_t result)
{
	EVE_MULTI_TARGET_CHECK(CMD_FSWRITE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddzd(phost, CMD_FSWRITE, dst, filename, result);
}

#define CMD_FSFILE (0xFFFFFF00 | 0x92)
static inline void EVE_CoCmd_fsFile(EVE_HalContext *phost, uint32_t size, const char *filename, uint32_t result)
{
	EVE_MULTI_TARGET_CHECK(CMD_FSFILE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddzd(phost, CMD_FSFILE, size, filename, result);
}

#define CMD_FSSNAPSHOT (0xFFFFFF00 | 0x93)
static inline void EVE_CoCmd_fsSnapshot(EVE_HalContext *phost, uint32_t tmp, const char *filename, uint32_t result)
{
	EVE_MULTI_TARGET_CHECK(CMD_FSSNAPSHOT, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddzd(phost, CMD_FSSNAPSHOT, tmp, filename, result);
}

#define CMD_FSCROPSHOT (0xFFFFFF00 | 0x94)
static inline void EVE_CoCmd_fsCropShot(EVE_HalContext *phost, uint32_t tmp, const char *filename, int16_t x, int16_t y, uint16_t w, uint16_t h, uint32_t result)
{
	EVE_MULTI_TARGET_CHECK(CMD_FSCROPSHOT, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddzwwwwd(phost, CMD_FSCROPSHOT, tmp, filename, x, y, w, h, result);
}

#endif /* EVE_COCMD_PATCH_FSSNAPSHOT */
#else
#define EVE_COCMD_PATCH_FSSNAPSHOT 0
#endif /* EVE_COCMD_PATCH_FSSNAPSHOT */

#ifdef EVE_COCMD_PATCH_FSWRITE
#if EVE_COCMD_PATCH_FSWRITE

#define CMD_FSWRITE (0xFFFFFF00 | 0x91)
static inline void EVE_CoCmd_fsWrite(EVE_HalContext *phost, uint32_t dst, const char *filename, uint32_t result)
{
	EVE_MULTI_TARGET_CHECK(CMD_FSWRITE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddzd(phost, CMD_FSWRITE, dst, filename, result);
}

#define CMD_FSFILE (0xFFFFFF00 | 0x92)
static inline void EVE_CoCmd_fsFile(EVE_HalContext *phost, uint32_t size, const char *filename, uint32_t result)
{
	EVE_MULTI_TARGET_CHECK(CMD_FSFILE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddzd(phost, CMD_FSFILE, size, filename, result);
}

#endif /* EVE_COCMD_PATCH_FSWRITE */
#else
#define EVE_COCMD_PATCH_FSWRITE 0
#endif /* EVE_COCMD_PATCH_FSWRITE */

#ifdef EVE_COCMD_PATCH_KEYBOARD
#if EVE_COCMD_PATCH_KEYBOARD

#define CMD_KEYBOARD (0xFFFFFF00 | 0x9B)
static inline void EVE_CoCmd_keyboard(EVE_HalContext *phost, int16_t x, int16_t y, uint16_t w, uint16_t h, int16_t font, uint16_t options, const char *s)
{
	EVE_MULTI_TARGET_CHECK(CMD_KEYBOARD, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwwwwwz(phost, CMD_KEYBOARD, x, y, w, h, font, options, s);
}

#define KEY_RETURN (13)
#define KEY_DEL (8)
#define KEY_TAB (9)
#define KEY_ESC (27)
#define KEY_SHIFT (1)
#define KEY_ALPHA (2)
#define KEY_NUMBER (3)
#define KEY_SYMBOLNUM (4)
#define KEY_SYMBOLS (5)
#define KEY_CAPS (6)
#define KEY_ALT (11)
#define KEY_CTRL (12)
#define OPT_EXTEND_EDGE (0x1000)
#define OPT_NO_EXTEND_SPACE (0x2000)
#define OPT_MAP_SPECIAL_KEYS (0x4000)
#define OPT_INVERT_SPECIAL (0x8000)
#define OPT_PRESSED (0x00ff)

#endif /* EVE_COCMD_PATCH_KEYBOARD */
#else
#define EVE_COCMD_PATCH_KEYBOARD 0
#endif /* EVE_COCMD_PATCH_KEYBOARD */

#ifdef EVE_COCMD_PATCH_LEDS
#if EVE_COCMD_PATCH_LEDS

#define CMD_LEDROUND (0xFFFFFF00 | 0xA6)
static inline void EVE_CoCmd_ledRound(EVE_HalContext *phost, int16_t x, int16_t y, uint16_t r, uint16_t options)
{
	EVE_MULTI_TARGET_CHECK(CMD_LEDROUND, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwww(phost, CMD_LEDROUND, x, y, r, options);
}

#define CMD_LEDRECT (0xFFFFFF00 | 0xA7)
static inline void EVE_CoCmd_ledRect(EVE_HalContext *phost, int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t options)
{
	EVE_MULTI_TARGET_CHECK(CMD_LEDRECT, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwwww(phost, CMD_LEDRECT, x, y, w, h, options);
}

#endif /* EVE_COCMD_PATCH_LEDS */
#else
#define EVE_COCMD_PATCH_LEDS 0
#endif /* EVE_COCMD_PATCH_LEDS */

#ifdef EVE_COCMD_PATCH_LVDS
#if EVE_COCMD_PATCH_LVDS

#define CMD_LVDSSETUP (0xFFFFFF00 | 0x9F)
static inline void EVE_CoCmd_lvdsSetup(EVE_HalContext *phost, uint16_t setup, uint16_t ctrl)
{
	EVE_MULTI_TARGET_CHECK(CMD_LVDSSETUP, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dww(phost, CMD_LVDSSETUP, setup, ctrl);
}

#define CMD_LVDSCONN (0xFFFFFF00 | 0xA0)
static inline void EVE_CoCmd_lvdsConn(EVE_HalContext *phost, uint32_t connected)
{
	EVE_MULTI_TARGET_CHECK(CMD_LVDSCONN, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dd(phost, CMD_LVDSCONN, connected);
}

#define CMD_LVDSSTOP (0xFFFFFF00 | 0xA1)
static inline void EVE_CoCmd_lvdsStop(EVE_HalContext *phost)
{
	EVE_MULTI_TARGET_CHECK(CMD_LVDSSTOP, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_d(phost, CMD_LVDSSTOP);
}

#define CMD_LVDSSTART (0xFFFFFF00 | 0xA2)
static inline void EVE_CoCmd_lvdsStart(EVE_HalContext *phost)
{
	EVE_MULTI_TARGET_CHECK(CMD_LVDSSTART, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_d(phost, CMD_LVDSSTART);
}

#endif /* EVE_COCMD_PATCH_LVDS */
#else
#define EVE_COCMD_PATCH_LVDS 0
#endif /* EVE_COCMD_PATCH_LVDS */

#ifdef EVE_COCMD_PATCH_MEMORY
#if EVE_COCMD_PATCH_MEMORY

#define CMD_MEMORYINIT (0xFFFFFF00 | 0x9C)
static inline void EVE_CoCmd_memoryInit(EVE_HalContext *phost, uint32_t address, uint32_t size)
{
	EVE_MULTI_TARGET_CHECK(CMD_MEMORYINIT, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddd(phost, CMD_MEMORYINIT, address, size);
}

#define CMD_MEMORYMALLOC (0xFFFFFF00 | 0x9D)
static inline void EVE_CoCmd_memoryMalloc(EVE_HalContext *phost, uint32_t size, uint32_t address)
{
	EVE_MULTI_TARGET_CHECK(CMD_MEMORYMALLOC, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddd(phost, CMD_MEMORYMALLOC, size, address);
}

#define CMD_MEMORYFREE (0xFFFFFF00 | 0x9E)
static inline void EVE_CoCmd_memoryFree(EVE_HalContext *phost, uint32_t address, uint32_t size)
{
	EVE_MULTI_TARGET_CHECK(CMD_MEMORYFREE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_ddd(phost, CMD_MEMORYFREE, address, size);
}

#define CMD_MEMORYBITMAP (0xFFFFFF00 | 0xA9)
static inline void EVE_CoCmd_memoryBitmap(EVE_HalContext *phost, uint16_t fmt, uint16_t w, uint16_t h, uint16_t reserved, uint32_t addr)
{
	EVE_MULTI_TARGET_CHECK(CMD_MEMORYBITMAP, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwwwd(phost, CMD_MEMORYBITMAP, fmt, w, h, reserved, addr);
}

#endif /* EVE_COCMD_PATCH_MEMORY */
#else
#define EVE_COCMD_PATCH_MEMORY 0
#endif /* EVE_COCMD_PATCH_MEMORY */

#ifdef EVE_COCMD_PATCH_NAND
#if EVE_COCMD_PATCH_NAND

/* Status bits returned by CMD_NFLASHSTATUS. */
#define NFLASH_STATUS_ERASE_FAIL (0x04)
#define NFLASH_STATUS_PROGRAM_FAIL (0x08)
#define NFLASH_STATUS_ECC_RECOVER (0x10)
#define NFLASH_STATUS_ECC_UNRECOVER (0x20)

#define CMD_NFLASHERASEBLOCK (0xFFFFFF00 | 0xB0)
static inline void EVE_CoCmd_nflashEraseBlock(EVE_HalContext *phost, uint32_t block)
{
	EVE_MULTI_TARGET_CHECK(CMD_NFLASHERASEBLOCK, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dd(phost, CMD_NFLASHERASEBLOCK, block);
}

#define CMD_NFLASHISBLOCKBAD (0xFFFFFF00 | 0xB1)
EVE_HAL_EXPORT bool EVE_CoCmd_nflashIsBlockBad(EVE_HalContext *phost, uint32_t block, uint32_t *status);

#define CMD_NFLASHPARAMETERS (0xFFFFFF00 | 0xB2)
static inline void EVE_CoCmd_nflashParameters(EVE_HalContext *phost, uint32_t addr)
{
	EVE_MULTI_TARGET_CHECK(CMD_NFLASHPARAMETERS, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dd(phost, CMD_NFLASHPARAMETERS, addr);
}

#define CMD_NFLASHSTATUS (0xFFFFFF00 | 0xB3)
EVE_HAL_EXPORT bool EVE_CoCmd_nflashStatus(EVE_HalContext *phost, uint32_t *status);

#define CMD_NFLASHMAP (0xFFFFFF00 | 0xB4)
EVE_HAL_EXPORT bool EVE_CoCmd_nflashMap(EVE_HalContext *phost, uint32_t addr, uint32_t *page);

#define CMD_NFLASHSETBLOCKBAD (0xFFFFFF00 | 0xB5)
static inline void EVE_CoCmd_nflashSetBlockBad(EVE_HalContext *phost, uint32_t block)
{
	EVE_MULTI_TARGET_CHECK(CMD_NFLASHSETBLOCKBAD, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dd(phost, CMD_NFLASHSETBLOCKBAD, block);
}

#endif /* EVE_COCMD_PATCH_NAND */
#else
#define EVE_COCMD_PATCH_NAND 0
#endif /* EVE_COCMD_PATCH_NAND */

// error : inserted by coan: "#define EVE_COCMD_PATCH_PLOTGRAPH 0" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_CoCmd_Ext.h(415)

// error : inserted by coan: "#define EVE_COCMD_PATCH_QUERY 0" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_CoCmd_Ext.h(562)

#ifdef EVE_COCMD_PATCH_SEVENSEG
#if EVE_COCMD_PATCH_SEVENSEG

#define CMD_SEVENSEG (0xFFFFFF00 | 0x98)
static inline void EVE_CoCmd_sevenSeg(EVE_HalContext *phost, int16_t x, int16_t y, int16_t s, uint16_t n)
{
	EVE_MULTI_TARGET_CHECK(CMD_SEVENSEG, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwww(phost, CMD_SEVENSEG, x, y, s, n);
}

#define OPT_DECIMAL (0x10)
#define OPT_TIMECOLON (0x20)
#define OPT_NUMBER (0x0f)
#define OPT_SEGMENTMASK (0x2030)

#endif /* EVE_COCMD_PATCH_SEVENSEG */
#else
#define EVE_COCMD_PATCH_SEVENSEG 0
#endif /* EVE_COCMD_PATCH_SEVENSEG */

#ifdef EVE_COCMD_PATCH_TEXTANGLE
#if EVE_COCMD_PATCH_TEXTANGLE

#define CMD_TEXTANGLE (0xFFFFFF00 | 0x96)
static inline void EVE_CoCmd_textAngle(EVE_HalContext *phost, int16_t x, int16_t y, int16_t font, uint16_t options, uint32_t angle, const char *s)
{
	EVE_MULTI_TARGET_CHECK(CMD_TEXTANGLE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwwwdz(phost, CMD_TEXTANGLE, x, y, font, options, angle, s);
}

#endif /* EVE_COCMD_PATCH_TEXTANGLE */
#else
#define EVE_COCMD_PATCH_TEXTANGLE 0
#endif /* EVE_COCMD_PATCH_TEXTANGLE */

#ifdef EVE_COCMD_PATCH_TEXTSCALE
#if EVE_COCMD_PATCH_TEXTSCALE

#define CMD_TEXTSCALE (0xFFFFFF00 | 0x95)
static inline void EVE_CoCmd_textScale(EVE_HalContext *phost, int16_t x, int16_t y, int16_t font, uint16_t options, uint32_t scale, const char *s)
{
	EVE_MULTI_TARGET_CHECK(CMD_TEXTSCALE, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwwwdz(phost, CMD_TEXTSCALE, x, y, font, options, scale, s);
}

#endif /* EVE_COCMD_PATCH_TEXTSCALE */
#else
#define EVE_COCMD_PATCH_TEXTSCALE 0
#endif /* EVE_COCMD_PATCH_TEXTSCALE */

#ifdef EVE_COCMD_PATCH_TEXTTICKER
#if EVE_COCMD_PATCH_TEXTTICKER

#define CMD_TEXTTICKER (0xFFFFFF00 | 0x97)
static inline void EVE_CoCmd_textTicker(EVE_HalContext *phost, int16_t x, int16_t y, uint16_t w, uint16_t h, int16_t font, uint16_t options, uint32_t pos, const char *s)
{
	EVE_MULTI_TARGET_CHECK(CMD_TEXTTICKER, EVE_CHIPID >= EVE_BT820);
	EVE_CoCmd_dwwwwwwdz(phost, CMD_TEXTTICKER, x, y, w, h, font, options, pos, s);
}

#endif /* EVE_COCMD_PATCH_TEXTTICKER */
#else
#define EVE_COCMD_PATCH_TEXTTICKER 0
#endif /* EVE_COCMD_PATCH_TEXTTICKER */

#ifdef EVE_COCMD_PATCH_TOUCH
#if EVE_COCMD_PATCH_TOUCH

#endif /* EVE_COCMD_PATCH_TOUCH */
#else
#define EVE_COCMD_PATCH_TOUCH 0
#endif /* EVE_COCMD_PATCH_TOUCH */

#endif /* EVE_CO_CMD_EXT__H */

/* end of file */
