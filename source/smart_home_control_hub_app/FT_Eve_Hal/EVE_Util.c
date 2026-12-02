/**
 * @file EVE_Util.c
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

#include "EVE_Util.h"
#include "EVE_Platform.h"
#include "EVE_HalImpl.h"

#include <string.h>

/* BT820_DEBUG */
#define TEST_BOOT_DDR 0


EVE_HAL_EXPORT void EVE_CoDlImpl_resetCoState(EVE_HalContext *phost);

static eve_progmem_const uint8_t c_DlCodeBootupFT80X[3 * 4] = {
	0, 0, 0, 2, /* GPU instruction CLEAR_COLOR_RGB */
	7, 0, 0, 0x26, /* GPU instruction CLEAR */
	0, 0, 0, 0, /* GPU instruction DISPLAY */
};


/** @note Update `EVE_DISPLAY_T` in `EVE_Util.h` when adding display presets. */
static const uint16_t s_DisplayResolutions[EVE_DISPLAY_NB][4] = {
	/* width, height, refreshRate, hsfWidth */

	{ 480, 272, 60, 0 }, /* EVE_DISPLAY_DEFAULT (values ignored) */

	/* Landscape */
	{ 320, 240, 56, 0 }, /* EVE_DISPLAY_QVGA_320x240_56Hz */
	{ 480, 272, 60, 0 }, /* EVE_DISPLAY_WQVGA_480x272_60Hz */
	{ 800, 480, 74, 0 }, /* EVE_DISPLAY_WVGA_800x480_74Hz */
	{ 1024, 600, 59, 0 }, /* EVE_DISPLAY_WSVGA_1024x600_59Hz */
	{ 1280, 720, 58, 0 }, /* EVE_DISPLAY_HDTV_1280x720_58Hz */
	{ 1280, 800, 57, 0 }, /* EVE_DISPLAY_WXGA_1280x800_57Hz */
	{ 1920, 1080, 60, 0 }, /* EVE_DISPLAY_FHD_1920x1080_60Hz */
	{ 1920, 1200, 90, 0 }, /* EVE_DISPLAY_WUXGA_1920x1200_90Hz */
	{ 1920, 1200, 60, 0 }, /* EVE_DISPLAY_WUXGA_1920x1200_60Hz */

	/* Portrait */
	{ 320, 480, 60, 0 }, /* EVE_DISPLAY_HVGA_320x480_60Hz */

	/* IDM2040-7A, AT‐T070SWH‐51CP, HX8264-E, 60 to 90Hz capable */
	{ 860, 480, 60, 800 }, /* EVE_DISPLAY_WVGA_800x480_W860_60Hz */

	/* IDM2040-21R(FT800), */
	{ 480, 480, 48, 0 }, /* EVE_DISPLAY_WQVGA_480x480_48Hz */

	/* Riverdi */
	{ 320, 240, 62, 0 }, /* EVE_DISPLAY_RIVERDI_IPS35_62Hz */
	{ 480, 272, 58, 0 }, /* EVE_DISPLAY_RIVERDI_IPS43_58Hz */
	{ 800, 480, 63, 0 }, /* EVE_DISPLAY_RIVERDI_IPS50_63Hz */
	{ 1024, 600, 59, 0 }, /* EVE_DISPLAY_RIVERDI_IPS70_59Hz */
	{ 1280, 800, 59, 0 }, /* EVE_DISPLAY_RIVERDI_IPS101_59Hz */

};

/** VERIFY: Can the emulator handle this? */
#if EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT811)  || EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT813)
#define TOUCH_DATA_81X_LEN 1172
static eve_progmem_const uint8_t c_TouchData81xU8[TOUCH_DATA_81X_LEN] = {
	26, 255, 255, 255, 32, 32, 48, 0, 4, 0, 0, 0, 2, 0, 0, 0, 34,
	255, 255, 255, 0, 176, 48, 0, 120, 218, 237, 84, 255, 107, 92,
	69, 16, 159, 125, 155, 107, 141, 201, 121, 247, 106, 130, 9,
	225, 244, 238, 37, 246, 146, 52, 63, 53, 98, 172, 53, 48, 243,
	8, 36, 166, 182, 63, 136, 216, 246, 7, 205, 219, 75, 122, 119,
	185, 139, 196, 128, 34, 33, 136, 123, 65, 240, 7, 31, 44, 105,
	41, 69, 72, 12, 210, 166, 6, 17, 12, 104, 64, 165, 73, 133, 134,
	98, 80, 74, 43, 148, 22, 20, 133, 40, 20, 34, 233, 15, 82, 250,
	131, 10, 113, 246, 229, 106, 197, 191, 161, 111, 217, 55, 179,
	59, 59, 59, 243, 153, 47, 251, 135, 15, 58, 204, 11, 109, 114,
	89, 149, 84, 169, 242, 172, 2, 109, 10, 73, 53, 167, 92, 158,
	89, 21, 6, 89, 230, 236, 126, 86, 89, 206, 242, 169, 178, 61,
	187, 115, 62, 85, 190, 199, 133, 129, 44, 132, 249, 90, 12, 243,
	124, 67, 49, 169, 76, 81, 22, 195, 60, 211, 113, 40, 133, 249,
	253, 104, 114, 113, 148, 197, 131, 105, 169, 158, 3, 19, 132,
	65, 28, 187, 240, 25, 112, 3, 147, 99, 235, 163, 80, 98, 63, 10,
	123, 181, 208, 73, 213, 29, 24, 246, 226, 121, 112, 199, 146,
	74, 98, 56, 22, 195, 135, 245, 32, 14, 194, 17, 180, 182, 100,
	46, 169, 220, 114, 244, 103, 171, 114, 252, 41, 222, 143, 97,
	150, 53, 64, 167, 202, 110, 240, 86, 186, 45, 16, 90, 14, 191,
	158, 110, 196, 163, 216, 130, 241, 232, 159, 42, 251, 88, 4,
	169, 90, 80, 42, 163, 226, 248, 168, 206, 97, 132, 136, 169, 69,
	113, 20, 27, 245, 203, 40, 131, 12, 54, 87, 37, 143, 253, 43,
	105, 97, 137, 9, 172, 103, 181, 26, 172, 79, 163, 102, 184, 142,
	57, 83, 0, 61, 139, 144, 159, 79, 135, 193, 62, 61, 0, 157, 250,
	5, 20, 186, 67, 91, 255, 133, 238, 140, 104, 167, 30, 192, 197,
	72, 2, 85, 137, 221, 89, 134, 101, 140, 177, 191, 238, 137, 75,
	105, 137, 23, 97, 18, 226, 31, 175, 98, 31, 174, 165, 141, 90,
	193, 21, 88, 194, 117, 60, 207, 243, 115, 248, 202, 254, 171,
	171, 37, 248, 20, 87, 112, 17, 59, 180, 59, 246, 35, 199, 177,
	83, 175, 35, 140, 93, 224, 187, 172, 45, 169, 172, 108, 29, 47,
	192, 59, 186, 70, 159, 1, 208, 155, 136, 40, 71, 190, 195, 101,
	222, 117, 131, 221, 90, 142, 110, 48, 221, 85, 165, 177, 42,
	173, 169, 82, 89, 165, 78, 149, 138, 136, 110, 224, 13, 108,
	200, 0, 132, 1, 50, 103, 114, 55, 176, 145, 254, 51, 132, 208,
	183, 177, 137, 64, 111, 128, 192, 13, 104, 162, 86, 145, 165,
	198, 255, 141, 86, 209, 68, 79, 146, 84, 87, 33, 163, 95, 132,
	39, 120, 182, 242, 76, 115, 78, 123, 40, 142, 7, 200, 227, 21,
	103, 50, 103, 171, 109, 123, 27, 242, 115, 193, 0, 197, 176, 70,
	63, 141, 125, 212, 35, 14, 8, 95, 28, 20, 246, 116, 155, 30,
	132, 152, 118, 3, 40, 29, 162, 62, 60, 158, 9, 131, 8, 197, 120,
	49, 99, 115, 35, 39, 228, 200, 168, 48, 81, 197, 2, 175, 221,
	224, 205, 140, 173, 148, 4, 87, 13, 148, 94, 19, 235, 216, 205,
	62, 212, 179, 14, 199, 221, 234, 21, 223, 207, 112, 254, 163,
	90, 169, 197, 247, 50, 110, 249, 16, 249, 156, 113, 137, 83, 98,
	146, 163, 23, 215, 115, 16, 146, 173, 102, 142, 158, 74, 160,
	205, 181, 28, 217, 67, 93, 156, 121, 40, 156, 202, 76, 130, 169,
	184, 193, 12, 9, 125, 82, 132, 149, 121, 209, 65, 219, 198, 12,
	47, 80, 7, 15, 182, 163, 97, 52, 171, 206, 211, 20, 186, 229,
	195, 148, 42, 15, 137, 45, 116, 244, 29, 188, 138, 105, 177, 76,
	139, 149, 18, 113, 141, 160, 192, 1, 218, 222, 14, 131, 101, 90,
	224, 17, 195, 239, 51, 113, 156, 194, 111, 245, 21, 49, 137,
	171, 100, 61, 238, 21, 166, 50, 67, 95, 83, 63, 154, 202, 71,
	116, 141, 45, 205, 208, 37, 94, 133, 188, 186, 201, 177, 134,
	82, 86, 117, 84, 109, 46, 137, 52, 237, 214, 102, 248, 22, 253,
	82, 41, 137, 91, 148, 37, 29, 97, 147, 195, 86, 126, 89, 156,
	165, 45, 214, 188, 43, 54, 43, 160, 63, 36, 139, 169, 142, 17,
	73, 175, 31, 255, 230, 232, 164, 175, 244, 161, 197, 38, 71,
	118, 121, 70, 109, 226, 43, 252, 14, 100, 249, 142, 135, 180,
	156, 48, 185, 45, 172, 176, 247, 71, 244, 29, 104, 240, 25, 3,
	37, 216, 78, 179, 159, 101, 171, 9, 63, 225, 95, 166, 6, 126,
	71, 24, 29, 156, 165, 199, 253, 126, 108, 119, 88, 51, 146, 216,
	19, 191, 137, 102, 191, 107, 186, 68, 109, 78, 247, 244, 95,
	130, 99, 94, 134, 49, 183, 128, 158, 84, 207, 58, 245, 129, 9,
	220, 145, 78, 16, 218, 85, 102, 226, 94, 102, 142, 121, 247, 51,
	243, 146, 119, 63, 51, 3, 14, 71, 157, 94, 245, 86, 169, 151,
	134, 156, 99, 212, 206, 189, 148, 208, 9, 109, 239, 43, 242,
	125, 57, 135, 249, 19, 111, 120, 245, 182, 79, 121, 218, 62,
	110, 231, 222, 203, 57, 220, 245, 52, 237, 217, 126, 246, 253,
	183, 89, 95, 59, 59, 145, 238, 165, 15, 28, 91, 45, 86, 239,
	140, 215, 231, 199, 56, 34, 59, 239, 154, 239, 159, 244, 38, 57,
	63, 167, 156, 41, 126, 95, 14, 83, 82, 189, 203, 183, 244, 51,
	186, 33, 39, 12, 234, 244, 105, 156, 79, 111, 161, 100, 186,
	232, 37, 25, 187, 195, 253, 252, 137, 35, 245, 2, 243, 54, 207,
	243, 8, 176, 143, 109, 175, 225, 57, 92, 131, 71, 248, 220, 151,
	222, 113, 255, 28, 26, 114, 131, 139, 17, 130, 111, 24, 65, 63,
	235, 157, 198, 90, 188, 238, 213, 251, 63, 120, 130, 59, 151,
	187, 130, 95, 193, 207, 252, 26, 214, 221, 175, 215, 240, 186,
	211, 85, 217, 197, 107, 67, 123, 113, 15, 217, 42, 252, 201,
	155, 245, 133, 94, 131, 122, 255, 87, 207, 80, 143, 215, 238,
	91, 47, 126, 247, 106, 248, 204, 159, 153, 187, 116, 219, 49,
	116, 45, 115, 147, 182, 48, 242, 4, 190, 240, 127, 118, 224,
	193, 247, 224, 3, 89, 247, 15, 148, 99, 211, 103, 26, 255, 255,
	255, 20, 33, 48, 0, 4, 0, 0, 0, 15, 0, 0, 0, 26, 255, 255, 255,
	32, 32, 48, 0, 4, 0, 0, 0, 0, 0, 0, 0
};
#endif

#if EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT800)
#define TOUCH_DATA_80X_LEN 1620
static uint8_t c_TouchData80xU8[TOUCH_DATA_80X_LEN] = {
	26, 255, 255, 255, 84, 37, 16, 0, 4, 0, 0, 0, 1, 0, 0, 0, 26, 255, 255, 255, 224, 36, 16, 0, 4, 0, 0, 0, 1, 0, 0, 0, 26, 255, 255, 255, 0, 192, 28, 0, 8, 6, 0, 0, 201, 66, 0, 128, 140, 102, 1, 128, 143, 98, 2, 128, 143, 98, 39, 97, 16, 97, 29, 107, 156, 97, 16, 97, 39, 97, 16, 97, 29, 107, 140, 96, 0, 128, 143, 103, 16, 97, 157, 97, 17, 97, 157, 97, 3, 97, 143, 97, 39, 97, 39, 97, 20, 64, 29, 107, 29, 107, 7, 64, 39, 97, 7, 64, 29, 107, 140, 96, 29, 64, 22, 0, 39, 97, 140, 96, 39, 97, 17, 97, 29, 107, 156, 97, 3, 103, 140, 102, 16, 64, 140, 102, 0, 128, 143, 104, 46, 64, 140, 102, 0, 128, 16, 97, 143, 104, 3, 104, 140, 102, 51, 64, 140, 102, 16, 97, 143, 111, 0, 106, 140, 102, 59, 64, 143, 98, 17, 96, 46, 64, 67, 32, 59, 0, 140, 96, 20, 64, 3, 104, 73, 32, 3, 97, 74, 0, 143, 96, 140, 96, 20, 64, 51, 64, 70, 0, 17, 96, 143, 98, 1, 128, 143, 105, 17, 96, 0, 108, 16, 97, 3, 64, 140, 108, 10, 128, 51, 96, 143, 97, 7, 64, 87, 64, 51, 96, 143, 97, 17, 96, 46, 0, 1, 128, 0, 128, 7, 64, 3, 98, 39, 97, 17, 97, 3, 98, 17, 96, 7, 64, 3, 111, 110, 32, 29, 107, 3, 64, 111, 0, 29, 107, 140, 96, 0, 102, 16, 97, 0, 102, 16, 97, 96, 0, 17, 96, 46, 64, 121, 32, 112, 0, 140, 96, 39, 97, 0, 128, 0, 128, 29, 107, 17, 96, 141, 32, 36, 96, 1, 128, 3, 99, 134, 32, 24, 64, 98, 64, 29, 64, 20, 64, 98, 64, 29, 64, 29, 107, 80, 64, 126, 0, 3, 97, 34, 0, 1, 128, 16, 97, 51, 96, 143, 97, 0, 128, 16, 97, 51, 96, 143, 97, 0, 128, 143, 64, 0, 96, 0, 96, 0, 96, 0, 96, 0, 96, 0, 128, 147, 64, 0, 96, 0, 96, 0, 96, 140, 96, 0, 128, 17, 101, 169, 32, 3, 64, 165, 0, 22, 0, 1, 128, 143, 64, 9, 128, 0, 108, 3, 128, 3, 99, 3, 128, 3, 98, 151, 64, 0, 106, 0, 128, 0, 103, 178, 32, 3, 97, 1, 128, 147, 64, 151, 64, 151, 64, 151, 64, 151, 64, 151, 64, 151, 64, 151, 64, 151, 64, 151, 64, 151, 64, 3, 128, 140, 108, 20, 64, 19, 128, 82, 64, 7, 64, 122, 64, 39, 97, 39, 97, 17, 128, 82, 64, 7, 64, 122, 64, 29, 107, 29, 107, 98, 64, 21, 128, 82, 64, 98, 64, 3, 96, 11, 64, 25, 128, 82, 64, 7, 64, 122, 64, 39, 97, 39, 97, 23, 128, 82, 64, 7, 64, 122, 64, 29, 107, 29, 107, 98, 64, 27, 128, 82, 64, 98, 64, 143, 96, 120, 131, 4, 128, 51, 96, 143, 97, 186, 131, 4, 128, 51, 96, 143, 97, 184, 131, 4, 128, 51, 96, 143, 97, 189, 131, 4, 128, 51, 96, 143, 97, 188, 131, 4, 128, 51, 96, 143, 97, 185, 131, 4, 128, 51, 96, 143, 97, 184, 131, 4, 128, 51, 96, 143, 97, 248, 131, 4, 128, 51, 96, 143, 97, 4, 128, 0, 106, 17, 96, 16, 64, 11, 33, 143, 97, 10, 65, 10, 1, 144, 129, 16, 65, 16, 65, 0, 106, 17, 96, 16, 64, 19, 33, 3, 97, 0, 106, 17, 96, 16, 64, 18, 33, 143, 97, 2, 65, 16, 65, 250, 64, 16, 65, 246, 0, 254, 64, 16, 65, 2, 65, 16, 65, 250, 64, 16, 65, 246, 64, 16, 1, 254, 64, 16, 65, 246, 64, 16, 65, 250, 64, 16, 65, 2, 1, 170, 64, 9, 128, 143, 105, 254, 64, 16, 65, 6, 65, 51, 65, 57, 33, 16, 65, 2, 65, 51, 65, 254, 64, 16, 1, 72, 33, 254, 64, 10, 65, 2, 65, 16, 65, 254, 64, 10, 65, 78, 1, 246, 64, 10, 65, 250, 64, 16, 65, 246, 64, 10, 1, 140, 96, 17, 96, 128, 128, 3, 99, 64, 65, 78, 0, 254, 64, 10, 65, 79, 65, 79, 65, 79, 65, 79, 65, 79, 65, 79, 65, 79, 65, 79, 65, 3, 97, 54, 1, 78, 64, 54, 65, 143, 98, 0, 128, 96, 65, 96, 65, 96, 65, 96, 65, 96, 65, 96, 65, 96, 65, 96, 65, 16, 97, 64, 1, 113, 33, 0, 128, 36, 0, 140, 96, 44, 129, 18, 65, 0, 228, 31, 128, 51, 96, 3, 97, 44, 129, 18, 65, 17, 96, 31, 128, 51, 96, 3, 97, 114, 1, 140, 96, 0, 128, 99, 1, 128, 65, 8, 128, 3, 113, 128, 65, 143, 100, 255, 255, 0, 102, 157, 96, 135, 65, 20, 64, 20, 64, 20, 64, 20, 0, 31, 128, 51, 96, 3, 97, 35, 128, 51, 96, 3, 97, 34, 128, 90, 64, 33, 128, 90, 64, 30, 128, 90, 64, 32, 128, 90, 0, 31, 65, 112, 128, 84, 65, 110, 65, 84, 65, 110, 1, 1, 64, 99, 65, 3, 97, 44, 1, 36, 96, 0, 128, 3, 103, 174, 33, 32, 128, 90, 64, 207, 1, 17, 107, 1, 128, 3, 103, 181, 33, 30, 128, 90, 64, 207, 1, 17, 107, 2, 128, 3, 103, 188, 33, 33, 128, 90, 64, 207, 1, 17, 107, 3, 128, 3, 103, 195, 33, 34, 128, 90, 64, 207, 1, 17, 107, 4, 128, 3, 103, 206, 33, 31, 128, 51, 96, 3, 97, 35, 128, 51, 96, 3, 97, 207, 1, 22, 64, 12, 96, 140, 96, 17, 96, 5, 128, 3, 111, 218, 33, 1, 128, 16, 97, 3, 113, 3, 100, 219, 1, 143, 97, 140, 96, 39, 97, 17, 96, 229, 33, 16, 97, 17, 107, 36, 64, 16, 97, 0, 106, 221, 1, 3, 97, 12, 96, 163, 65, 17, 96, 0, 128, 17, 96, 5, 128, 3, 104, 251, 33, 39, 97, 17, 96, 1, 128, 3, 99, 16, 64, 247, 33, 135, 65, 17, 107, 167, 65, 80, 64, 29, 107, 3, 64, 234, 1, 22, 0, 130, 65, 255, 143, 3, 99, 130, 65, 17, 96, 255, 143, 3, 99, 16, 97, 12, 128, 3, 105, 15, 128, 3, 99, 39, 97, 130, 65, 3, 97, 198, 64, 17, 107, 167, 65, 29, 107, 209, 1, 1, 128, 157, 65, 44, 65, 31, 65, 113, 128, 84, 65, 110, 65, 128, 65, 3, 97, 0, 128, 128, 65, 252, 129, 220, 65, 143, 97, 1, 64, 1, 64, 255, 255, 0, 102, 17, 96, 255, 255, 140, 96, 31, 128, 51, 96, 3, 97, 32, 128, 90, 64, 20, 64, 30, 128, 90, 64, 33, 128, 90, 0, 2, 128, 157, 65, 44, 65, 31, 65, 113, 128, 84, 65, 110, 65, 128, 65, 66, 34, 130, 65, 255, 143, 3, 99, 130, 65, 255, 143, 3, 99, 20, 64, 198, 64, 200, 128, 67, 2, 30, 66, 163, 65, 37, 2, 1, 128, 37, 128, 51, 96, 143, 97, 234, 64, 16, 1, 11, 128, 0, 108, 0, 128, 3, 103, 143, 100, 73, 66, 17, 96, 36, 64, 75, 66, 110, 65, 51, 65, 16, 64, 81, 34, 143, 97, 73, 66, 17, 96, 36, 64, 75, 66, 110, 65, 51, 65, 90, 34, 143, 97, 13, 128, 0, 108, 0, 128, 143, 103, 97, 66, 140, 102, 101, 130, 80, 66, 16, 66, 69, 66, 101, 130, 89, 66, 103, 2, 140, 96, 0, 128, 39, 97, 97, 130, 80, 66, 47, 66, 69, 66, 97, 130, 89, 66, 113, 2, 140, 96, 31, 65, 232, 128, 84, 65, 110, 65, 84, 65, 110, 1, 128, 65, 0, 106, 39, 97, 130, 65, 130, 65, 130, 65, 3, 97, 198, 64, 17, 107, 167, 65, 29, 107, 209, 1, 31, 65, 233, 128, 84, 65, 110, 65, 0, 128, 128, 65, 7, 128, 3, 99, 127, 130, 220, 1, 31, 65, 233, 128, 84, 65, 110, 65, 128, 65, 7, 128, 3, 99, 169, 34, 128, 65, 128, 128, 3, 99, 163, 34, 30, 66, 168, 2, 130, 65, 130, 65, 20, 64, 198, 64, 200, 128, 170, 2, 30, 66, 163, 65, 37, 2, 97, 130, 80, 66, 97, 130, 89, 66, 149, 66, 69, 66, 172, 2, 140, 96, 0, 128, 101, 130, 80, 66, 101, 130, 89, 66, 139, 66, 18, 64, 3, 100, 190, 34, 69, 66, 181, 2, 140, 96, 73, 66, 0, 128, 3, 64, 32, 206, 3, 103, 51, 65, 3, 100, 194, 34, 143, 97, 242, 64, 11, 128, 0, 108, 0, 128, 42, 64, 202, 34, 101, 66, 17, 96, 213, 34, 30, 66, 37, 66, 215, 2, 138, 65, 143, 65, 69, 66, 238, 64, 9, 128, 0, 108, 4, 128, 3, 99, 16, 64, 228, 34, 5, 128, 18, 65, 242, 64, 44, 129, 18, 65, 101, 66, 42, 64, 110, 65, 1, 128, 18, 65, 31, 65, 112, 128, 84, 65, 44, 65, 16, 64, 244, 34, 101, 66, 243, 34, 111, 66, 244, 2, 103, 66, 192, 66, 31, 65, 232, 128, 84, 65, 44, 65, 16, 64, 0, 35, 101, 66, 255, 34, 172, 66, 0, 3, 180, 66, 10, 128, 18, 65, 1, 64, 110, 1, 26, 255, 255, 255, 84, 37, 16, 0, 4, 0, 0, 0, 0, 0, 0, 0, 26, 255, 255, 255, 28, 36, 16, 0, 4, 0, 0, 0, 0, 0, 0, 0
};
#endif

/**
 * @brief Upload touch firmware for FT800, FT811 and FT813 chip
 *
 * @param phost  Pointer to Hal context
 */
static inline void uploadTouchFirmware(EVE_HalContext *phost)
{
#if EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT800)
	eve_assert_do(EVE_Cmd_wrProgMem(phost, c_TouchData80xU8, TOUCH_DATA_80X_LEN));
	eve_assert_do(EVE_Cmd_waitFlush(phost));
#elif EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT811) || EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT813)
	eve_assert_do(EVE_Cmd_wrProgMem(phost, c_TouchData81xU8, TOUCH_DATA_81X_LEN));
	eve_assert_do(EVE_Cmd_waitFlush(phost));
#endif	

	(void)phost;
}


#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)

static const uint8_t plot_patch_data[] = {
#include "EVE_Patches.h"
};

static inline void uploadPlotPatch(EVE_HalContext *phost)
{
	eve_assert_do(EVE_Cmd_wr32(phost, CMD_LOADPATCH));
	eve_assert_do(EVE_Cmd_wr32(phost, 0));
	eve_assert_do(EVE_Cmd_wrMem(phost, plot_patch_data, sizeof(plot_patch_data)));
	eve_assert_do(EVE_Cmd_waitFlush(phost));
}
#endif

/**
 * @brief Clear the screen
 *
 * @param phost Pointer to Hal context
 */
EVE_HAL_EXPORT void EVE_Util_clearScreen(EVE_HalContext *phost)
{
	if (EVE_CHIPID < EVE_FT810)
	{
		EVE_Hal_wrProgMem(phost, RAM_DL, c_DlCodeBootupFT80X, sizeof(c_DlCodeBootupFT80X));
	}
	else
	{
	}
	EVE_Hal_wr8(phost, REG_DLSWAP, DLSWAP_FRAME);
}

void EVE_Hal_getNormalizedTouchTransform(
    EVE_HalContext *phost,
    int32_t *outA, int32_t *outB, int32_t *outC,
    int32_t *outD, int32_t *outE, int32_t *outF)
{
	uint32_t rotate, hsize, vsize;
	bool swapXY, mirrorX, mirrorY;
	int32_t a, b, c, d, e, f;

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
	{
		rotate = EVE_Hal_rd32(phost, REG_RE_ROTATE);
		hsize = EVE_Hal_rd32(phost, REG_RE_W);
		vsize = EVE_Hal_rd32(phost, REG_RE_H);
	}
	else
#endif
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		rotate = EVE_Hal_rd32(phost, REG_ROTATE);
		hsize = EVE_Hal_rd32(phost, REG_HSIZE);
		vsize = EVE_Hal_rd32(phost, REG_VSIZE);
#endif
	}

	swapXY = (rotate & 0x2) != 0;
	mirrorX = (((rotate & 0x1) != 0) ^ ((rotate & 0x4) != 0));
	mirrorY = (((rotate & 0x1) != 0) ^ ((rotate & 0x2) != 0));

	a = EVE_Hal_rd32(phost, REG_TOUCH_TRANSFORM_A);
	b = EVE_Hal_rd32(phost, REG_TOUCH_TRANSFORM_B);
	c = EVE_Hal_rd32(phost, REG_TOUCH_TRANSFORM_C);
	d = EVE_Hal_rd32(phost, REG_TOUCH_TRANSFORM_D);
	e = EVE_Hal_rd32(phost, REG_TOUCH_TRANSFORM_E);
	f = EVE_Hal_rd32(phost, REG_TOUCH_TRANSFORM_F);

	if (swapXY)
	{
		int32_t ta = a, tb = b, tc = c;
		a = d;
		b = e;
		c = f;
		d = ta;
		e = tb;
		f = tc;
	}

	if (mirrorY)
	{
		d = -d;
		e = -e;
		f = ((int32_t)(vsize - 1) << 16) - f;
	}

	if (mirrorX)
	{
		a = -a;
		b = -b;
		c = ((int32_t)(hsize - 1) << 16) - c;
	}

	*outA = a;
	*outB = b;
	*outC = c;
	*outD = d;
	*outE = e;
	*outF = f;
}

void EVE_Hal_setNormalizedTouchTransform(
    EVE_HalContext *phost,
    int32_t inA, int32_t inB, int32_t inC,
    int32_t inD, int32_t inE, int32_t inF)
{
	uint32_t rotate, hsize, vsize;
	bool swapXY, mirrorX, mirrorY;
	int32_t a, b, c, d, e, f;

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
	{
		rotate = EVE_Hal_rd32(phost, REG_RE_ROTATE);
		hsize = EVE_Hal_rd32(phost, REG_RE_W);
		vsize = EVE_Hal_rd32(phost, REG_RE_H);
	}
	else
#endif
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		rotate = EVE_Hal_rd32(phost, REG_ROTATE);
		hsize = EVE_Hal_rd32(phost, REG_HSIZE);
		vsize = EVE_Hal_rd32(phost, REG_VSIZE);
#endif
	}

	swapXY = (rotate & 0x2) != 0;
	mirrorX = (((rotate & 0x1) != 0) ^ ((rotate & 0x4) != 0));
	mirrorY = (((rotate & 0x1) != 0) ^ ((rotate & 0x2) != 0));

	a = inA;
	b = inB;
	c = inC;
	d = inD;
	e = inE;
	f = inF;

	if (mirrorX)
	{
		a = -a;
		b = -b;
		c = ((int32_t)(hsize - 1) << 16) - c;
	}

	if (mirrorY)
	{
		d = -d;
		e = -e;
		f = ((int32_t)(vsize - 1) << 16) - f;
	}

	if (swapXY)
	{
		int32_t ta = a, tb = b, tc = c;
		a = d;
		b = e;
		c = f;
		d = ta;
		e = tb;
		f = tc;
	}

	EVE_Hal_wr32(phost, REG_TOUCH_TRANSFORM_A, a);
	EVE_Hal_wr32(phost, REG_TOUCH_TRANSFORM_B, b);
	EVE_Hal_wr32(phost, REG_TOUCH_TRANSFORM_C, c);
	EVE_Hal_wr32(phost, REG_TOUCH_TRANSFORM_D, d);
	EVE_Hal_wr32(phost, REG_TOUCH_TRANSFORM_E, e);
	EVE_Hal_wr32(phost, REG_TOUCH_TRANSFORM_F, f);
}

/**
 * @brief
 *
 * @param phost  Pointer to Hal context
 * @param bootup
 */
EVE_HAL_EXPORT void EVE_Util_bootupDefaults(EVE_HalContext *phost, EVE_BootupParameters *bootup)
{
	int32_t chipId = EVE_CHIPID;
	(void)chipId;

	memset(bootup, 0, sizeof(EVE_BootupParameters));

	/* Board without external oscillator will not work when ExternalOsc is enabled */
	bootup->ExternalOsc = true;

#ifdef EVE_SYSTEM_CLOCK
	bootup->SystemClock = EVE_SYSTEM_CLOCK;
#else
	if (chipId >= EVE_FT800 && chipId <= EVE_BT820)
	{
		/* These are the default configured system clock settings for HAL, which may differ from the hardware defaults */
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT815)
		if (chipId >= EVE_BT815) /* EVE3 to EVE5 */
		{
			bootup->SystemClock = EVE_SYSCLK_72M; /* 72Mhz is default for BT8xx */
			/* For BT81x the hardware default is 60MHz, the default HAL configuration is 72MHz */
		}
		else
#endif
#if EVE_SUPPORT_CHIPID_RANGE(EVE_FT810, BT815)
		    if (chipId >= EVE_FT810) /* EVE2 */
		{
			bootup->SystemClock = EVE_SYSCLK_60M; /* 60Mhz is default for FT81x */
		}
		else
#endif
		{
#if EVE_SUPPORT_CHIPID_TO(EVE_FT810) /* EVE1 */
			bootup->SystemClock = EVE_SYSCLK_48M; /* 48Mhz is default for FT80x */
#endif
		}
	}
	else
	{
		/* If the chipid is not known yet, this will reconfigure the system clock during `EVE_Util_bootup`.
		Additional default clock overrides need to be implemented there as well. */
		bootup->SystemClock = EVE_SYSCLK_DEFAULT;
	}
#endif

}

#ifndef EVE_HARDCODED_DISPLAY_TIMINGS
#define EVE_HARDCODED_DISPLAY_TIMINGS 1
#endif


/**
 * @brief
 *
 * @param phost Pointer to Hal context
 * @param config
 * @param width
 * @param height
 * @param refreshRate
 * @param hsfWidth
 * @param freq The value of REG_FREQUENCY. On BT82X (LVDS support), the value of SYSPLL output instead
 * @return true True if successful
 * @return false False if error
 */
static bool configDefaultsEx(EVE_HalContext *phost, EVE_ConfigParameters *config, uint32_t width, uint32_t height, uint32_t refreshRate, uint32_t hsfWidth, uint32_t freq)
{
	/* Only false if the output resolution will be wrong.
	Not affected by unsupported HSF or refreshRate */
	uint32_t screenWidth;
	uint32_t pixels;
	uint32_t minCycles;
	uint32_t maxRate;
	uint32_t pclk;

	uint32_t cycles;
	uint32_t vcycle;
	uint32_t hcycle;
	uint32_t hoffset;
	uint32_t voffset;
	uint32_t hsync1;
	uint32_t vsync1;


	memset(config, 0, sizeof(EVE_ConfigParameters));

	/*
	Refresh rate is as follows:
	REG_VCYCLE * REG_HCYCLE * REG_PCLK is the number of clocks each frame takes,
	Divide REG_FREQUENCY by this number to get the frame refresh rate in Hz.
	REG_HCYCLE must be higher than REG_HSIZE, REG_VCYCLE must be higher than REG_VSIZE.

	By default, FT800 is at 48MHz, FT810 is at 60MHz, and BT815 is increased to 72MHz.
	User may configure this differently in `EVE_Util_bootup`.

	Clocks per frame by clock frequency at 60Hz:
	- 84MHz: 1400k
	- 72MHz: 1200k
	- 60MHz: 1000k
	- 48MHz: 800k
	- 36MHz: 600k
	- 24MHz: 400k

	Clocks required per frame by display resolution at 60Hz:
	Max PCLK at frequency: 24  36  48  60  72  84MHz
	- 320x240: 76.8k        5   7  10  13  15  18
	- 480x272: 130.56k      3   4   6   7   9  10
	*/

	/* Trim oversize displays */
	if (EVE_CHIPID >= EVE_FT810)
	{
		if (width > 2047)
		{
			eve_printf_debug("Line buffer width %i is too large for this configuration\n", (int)config->Width);
			width = 2047;
		}
		if (height > 2047)
		{
			eve_printf_debug("Screen height %i is too large for this configuration\n", (int)config->Height);
			height = 2047;
		}
	}
	else
	{
		if (width > 493)
		{
			/* 494 and up are not reliable */
			eve_printf_debug("Screen width %i is too large for this configuration\n", (int)config->Width);
			width = 493;
		}
		if (height > 511)
		{
			eve_printf_debug("Screen height %i is too large for this configuration\n", (int)config->Height);
			height = 511;
		}
	}

	    if (hsfWidth)
	{
		/* Use the screen width if HSF is not supported */
		config->Width = (int16_t)hsfWidth;
		eve_printf_debug("Display config specifies HSF but not supported on this platform\n");
	}
	else
	{
		config->Width = (int16_t)width;
	}
	config->Height = (int16_t)height;
	config->RefClkFreq = freq; /* Reference clock frequency */

	screenWidth = hsfWidth ? hsfWidth : width; /* Use screen width for calculation */
	pixels = screenWidth * height;

	/* Calculate maximum refresh rate */
	minCycles = pixels + (pixels >> 2); /* pixels * 1.25 */
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		maxRate = freq / minCycles;
#endif
	}

	/* If the refresh rate is too low, try with tighter settings */
	if (refreshRate > maxRate)
	{
		minCycles = pixels + (pixels >> 3); /* pixels * 1.125 */
		{
			maxRate = freq / minCycles;
		}
	}


	    if (maxRate < refreshRate)
	{
		/* Trim unsupported framerate */
		eve_printf_debug("Frame rate limited to %d\n", (unsigned int)maxRate);
		refreshRate = maxRate;

		{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
			pclk = 1;
#endif
		}
	}
	else
	{
		{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
			pclk = maxRate / refreshRate;
#endif
		}
	}
	config->PCLK = (uint8_t)pclk;

	/* Change PCLKPol if the right edge of the display is noisy,
	or if the display is showing jagged colors. Values 0 or 1.
	This toggles the polarity of the PCLK. */
	config->PCLKPol = 1; /* non-default */

	/* Approximate an average good setting */
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		cycles = freq / (refreshRate * pclk);
#endif
	}
	vcycle = height * cycles / pixels; /* max vcycle without blanking, on average 1.125x height, or 1.25x */
	vcycle = (vcycle + ((vcycle + height) >> 1) + height + height) >> 2; /* vcycle is 1.5 max vcycle + 2.5 height / 4, so on average 1.046875x height, or 1.09375x */
	hcycle = cycles / vcycle; /* cycles div by vcycle, on average 1.07375x, or 1.1425x */
	hoffset = (hcycle - screenWidth) >> 1;
	voffset = (vcycle - height) >> 1;
	hsync1 = hoffset >> 1;
	vsync1 = voffset >> 1;
	hoffset += hsync1;
	voffset += vsync1;
	config->HCycle = (int16_t)hcycle;
	config->HSync0 = 0;
	config->HSync1 = (int16_t)hsync1;
	config->HOffset = (int16_t)hoffset;
	config->VCycle = (int16_t)vcycle;
	config->VSync0 = 0;
	config->VSync1 = (int16_t)vsync1;
	config->VOffset = (int16_t)voffset;

	/* Verify */
	eve_assert(config->HSync1);
	eve_assert(config->HOffset > config->HSync1);
	eve_assert(config->HCycle > config->Width);
	eve_assert((config->HCycle - config->Width) > config->HOffset);
	eve_assert(config->VSync1);
	eve_assert(config->VOffset > config->VSync1);
	eve_assert(config->VCycle > config->Height);
	eve_assert((config->VCycle - config->Height) > config->VOffset);

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)



	/* Other options */
	/* Toggle CSpread if you see red and blue fringing on black and white edges */
	config->CSpread = 0; /* non-default */
	/* Change this if RGB colors are swapped */
	config->Swizzle = 0;

	if (EVE_CHIPID == EVE_FT812
	    || EVE_CHIPID == EVE_FT813
	    || EVE_CHIPID == EVE_BT882
	    || EVE_CHIPID == EVE_BT883
	    || EVE_CHIPID >= EVE_BT815)
	{
		config->Dither = 0;
		config->OutBitsR = 8;
		config->OutBitsG = 8;
		config->OutBitsB = 8;
	}
	else
	{
		config->Dither = 1;
		config->OutBitsR = 6;
		config->OutBitsG = 6;
		config->OutBitsB = 6;
	}

#endif

	return true;
}

static inline uint32_t getFreqOrPllOut(EVE_HalContext *phost)
{
	uint32_t freq;
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		freq = EVE_Hal_rd32(phost, REG_FREQUENCY);
#endif
	}
	return freq;
}

/**
 * @brief
 *
 * @param phost Pointer to Hal context
 * @param config
 * @param width
 * @param height
 * @param refreshRate
 * @param hsfWidth
 * @return true True if successful
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Util_configDefaultsEx(EVE_HalContext *phost, EVE_ConfigParameters *config, uint32_t width, uint32_t height, uint32_t refreshRate, uint32_t hsfWidth)
{
	uint32_t freq = getFreqOrPllOut(phost);
	bool res = configDefaultsEx(phost, config, width, height, refreshRate, hsfWidth, freq);
#ifdef _DEBUG
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
			eve_printf_debug("Display refresh rate set to %f Hz\n", (float)((double)freq / ((double)config->HCycle * (double)config->VCycle * (double)config->PCLK)));
#endif
	}
#endif
	return res;
}

/**
 * @brief
 *
 * @param phost Pointer to Hal context
 * @param config
 * @param display
 */
EVE_HAL_EXPORT void EVE_Util_configDefaults(EVE_HalContext *phost, EVE_ConfigParameters *config, EVE_DISPLAY_T display)
{
	uint32_t freq = getFreqOrPllOut(phost);

	memset(config, 0, sizeof(EVE_ConfigParameters));
	config->RefClkFreq = freq;


#ifdef EVE_DISPLAY_CONFIG_GENERATED
	/* Use the project-local LCD snapshot generated by EVE Screen Designer. */
	config->Width = EVE_DISPLAY_WIDTH;
	config->Height = EVE_DISPLAY_HEIGHT;
	config->HCycle = EVE_DISPLAY_HCYCLE;
	config->HOffset = EVE_DISPLAY_HOFFSET;
	config->HSync0 = EVE_DISPLAY_HSYNC0;
	config->HSync1 = EVE_DISPLAY_HSYNC1;
	config->VCycle = EVE_DISPLAY_VCYCLE;
	config->VOffset = EVE_DISPLAY_VOFFSET;
	config->VSync0 = EVE_DISPLAY_VSYNC0;
	config->VSync1 = EVE_DISPLAY_VSYNC1;
	config->PCLK = EVE_DISPLAY_PCLK;
	config->PCLKPol = EVE_DISPLAY_PCLK_POL;
#ifdef EVE_DISPLAY_SWIZZLE
	config->Swizzle = EVE_DISPLAY_SWIZZLE;
#endif
#ifdef EVE_DISPLAY_CSPREAD
	config->CSpread = EVE_DISPLAY_CSPREAD;
#endif
#ifdef EVE_DISPLAY_DITHER
	config->Dither = EVE_DISPLAY_DITHER;
#endif
#ifdef EVE_DISPLAY_OUTBITS_R
	config->OutBitsR = EVE_DISPLAY_OUTBITS_R;
	config->OutBitsG = EVE_DISPLAY_OUTBITS_G;
	config->OutBitsB = EVE_DISPLAY_OUTBITS_B;
#endif
#if defined(EVE_DISPLAY_PCLK_FREQ) && EVE_SUPPORT_CHIPID_RANGE(EVE_BT817, EVE_BT820)
	config->PClkFreq = EVE_DISPLAY_PCLK_FREQ;
#endif
#if defined(EVE_DISPLAY_ADAPTIVE_FRAMERATE) && EVE_SUPPORT_CHIPID_FROM(EVE_BT815)
	config->AdaptiveFramerate = EVE_DISPLAY_ADAPTIVE_FRAMERATE;
#endif
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT817)
#ifdef EVE_DISPLAY_PCLK_2X
	config->PClk2X = EVE_DISPLAY_PCLK_2X;
#endif
#ifdef EVE_DISPLAY_AH_HCYCLE_MAX
	config->AhHCycleMax = EVE_DISPLAY_AH_HCYCLE_MAX;
#endif
#endif
#endif

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
#endif

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
#if EVE_SO_FORMAT_RGB8
	config->SwapchainFormat = RGB8;
#elif EVE_SO_FORMAT_RGB6
	config->SwapchainFormat = RGB6;
#else
	config->SwapchainFormat = YCBCR; /* Fixme: Default value is YCBCR or RGB8 */
#endif
#endif

#ifdef _DEBUG
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
			eve_printf_debug("Display refresh rate set to %f Hz\n", (float)((double)freq / ((double)config->HCycle * (double)config->VCycle * (double)config->PCLK)));
#endif
	}
#endif

#if 0
	eve_printf_debug("Width: %i\n", (int)config->Width);
	eve_printf_debug("Height: %i\n", (int)config->Height);
	eve_printf_debug("HCycle: %i\n", (int)config->HCycle);
	eve_printf_debug("HOffset: %i\n", (int)config->HOffset);
	eve_printf_debug("HSync0: %i\n", (int)config->HSync0);
	eve_printf_debug("HSync1: %i\n", (int)config->HSync1);
	eve_printf_debug("VCycle: %i\n", (int)config->VCycle);
	eve_printf_debug("VOffset: %i\n", (int)config->VOffset);
	eve_printf_debug("VSync0: %i\n", (int)config->VSync0);
	eve_printf_debug("VSync1: %i\n", (int)config->VSync1);
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
	eve_printf_debug("PCLK: %i\n", (int)config->PCLK);
	eve_printf_debug("Swizzle: %i\n", (int)config->Swizzle);
#endif
	eve_printf_debug("PCLKPol: %i\n", (int)config->PCLKPol);
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
	eve_printf_debug("CSpread: %i\n", (int)config->CSpread);
	eve_printf_debug("OutBitsR: %i\n", (int)config->OutBitsR);
	eve_printf_debug("OutBitsG: %i\n", (int)config->OutBitsG);
	eve_printf_debug("OutBitsB: %i\n", (int)config->OutBitsB);
	eve_printf_debug("Dither: %i\n", (int)config->Dither);
#endif
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	eve_printf_debug("SwapchainFormat: %i\n", (int)config->SwapchainFormat);
#endif
#endif
}

#define EXTRACT_CHIPID(romChipId) EVE_extendedChipId((((romChipId) >> 8) & 0xFF) | (((romChipId) & (0xFF)) << 8))

/**
 * @brief Validates a boot status code format
 *
 * @param bootStatus The 32-bit boot status code to validate
 * @return true if format is valid, false otherwise
 */
bool EVE_Util_isValidBootStatus(uint32_t bootStatus)
{
	/* First character is uppercase, second any alpha or period
	 * Third and last characters are numeric or period
	 */
	const uint8_t highLevel = bootStatus >> 24;
	if (!(highLevel >= 'A' && highLevel <= 'Z'))
		return false;

	/* Check second byte (alpha or period) */
	const uint8_t secondByte = (bootStatus >> 16) & 0xFF;
	if (!((secondByte >= 'A' && secondByte <= 'Z') || (secondByte >= 'a' && secondByte <= 'z') || secondByte == '.'))
		return false;

	/* Check third byte (numeric or period) */
	const uint8_t thirdByte = (bootStatus >> 8) & 0xFF;
	if (!((thirdByte >= '0' && thirdByte <= '9') || thirdByte == '.'))
		return false;

	/* Check fourth byte (numeric or period) */
	const uint8_t lastByte = bootStatus & 0xFF;
	if (!((lastByte >= '0' && lastByte <= '9') || lastByte == '.'))
		return false;

	return true;
}

/**
 * @brief
 *
 * @param phost Pointer to Hal context
 * @param bootup
 * @return true True if successful
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Util_bootup(EVE_HalContext *phost, EVE_BootupParameters *bootup)
{
	/* IMPORTANT: Do not use EVE_CoCmd functions here, as they can be overridden by hooks */
	if (EVE_HOST == EVE_HOST_MPSSE && EVE_CHIPID >= EVE_CHIPID_BT820)
	{
		/* REVIEW: Verify if this is still necessary on the current HAL revision */
		EVE_Host_powerModeSwitch(phost, EVE_POWERDOWN_M);
		EVE_sleep(40);
	}

	const uint32_t expectedChipId = EVE_CHIPID;
	uint8_t engineStatus;
	uint32_t chipId;
	uint8_t id;
	uint32_t freq;

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	uint32_t sysPll; /* this is using 'double' in reference code? */
	uint32_t freqByte;

	EVE_CMD_SYS_CLK_DIV sysClkDiv = { 0 };
	EVE_CMD_BOOT_CFG bootCfg = { 0 };
	EVE_CMD_BOOT_CFG_EN bootCfgEn = { 0 };
	EVE_CMD_DDR_TYPE ddrType = { 0 };
	EVE_CMD_GPREG gpReg = { 0 };
#endif

#if (defined(_WIN32) || defined(__linux__))
	int totalTries = -1;
#endif
	do
	{
		int tries = 0;
#if (defined(_WIN32) || defined(__linux__))
		if (bootup->StatusResult)
		{
			*bootup->StatusResult = EVE_BOOTUP_STATUS_FAILED;
			if (bootup->Resume != EVE_BOOTUP_RESUME_CONTINUE && totalTries != -1)
			{
				if (totalTries >= 100)
				{
					*bootup->StatusResult = EVE_BOOTUP_STATUS_PENDING;
					return false;
				}
				++totalTries;
			}
		}
#endif

		/* EVE will be in SPI Single channel after POR */
		if (!EVE_Hal_powerCycle(phost, true))
		{
			return false;
		}

		/* Host commands for pre-BT820 generation.
		On BT820 when multi graphics target is used, these are hopefully ignored,
		since they are only 3 bytes which is invalid in the BT820 SPI protocol.
		Conversely, BT820 host commands start with 0xFF, which is invalid
		in the previous generation SPI protocol. */

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		if (bootup->ExternalOsc)
		{
			/* Set the clk to external clock. Must disable it when no external clock source on the board */
			EVE_Hal_hostCommand(phost, EVE_EXTERNAL_OSC);
			EVE_sleep(10);
		}
		else
		{
			/* Send CLKINT explicitly to play safe for all EVE series chip*/
			EVE_Hal_hostCommand(phost, EVE_INTERNAL_OSC);
			EVE_sleep(10);
		}

		/* Update system clock as per user selected */
		if (bootup->SystemClock)
		{
			EVE_Host_selectSysClk(phost, bootup->SystemClock);
		}

		EVE_Host_coreReset(phost);

		/* Access address 0 to wake up the FT800, this transfers 3 zeroes.
		Under multi target we can skip this, since the effect of 5 zeroes should be the same */
		EVE_Hal_hostCommand(phost, EVE_ACTIVE_M);
#endif
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
		/*EVE_Hal_hostCommand5(phost, 0xE9, 0xC1, 0x00, 0x00);
		 *EVE_Hal_hostCommand5(phost, 0xE8, 0xE0, 0x00, 0x00);
		 *EVE_Hal_hostCommand5(phost, 0xEB, 0x00, 0x00, 0x00);
		 */

		/*EVE_Hal_hostCommand5(phost, 0xE9, 0xC0, 0x00, 0x00);
		 *EVE_Hal_hostCommand5(phost, 0xE6, 0x17, 0x00, 0x00);
		 */

		/* Host commands for BT820 series bootup */
#if 0
		EVE_Hal_hostCommand5(phost, 0xE9, 0xC1, 0x00, 0x00);
		/* EVE_Hal_hostCommand5(phost, 0xE8, 0xE0, 0x00, 0x00); // f0
		 * EVE_Hal_hostCommand5(phost, 0xEB, 0x00, 0x00, 0x00); // 0a
		 */
		EVE_Hal_hostCommand5(phost, 0xE8, 0xF0, 0x00, 0x00);
		EVE_Hal_hostCommand5(phost, 0xEB, 0x08, 0x00, 0x00);
		/* EVE_Hal_hostCommand5(phost, 0xEC, 0x00, 0x00, 0x00); */
		EVE_Hal_hostCommand5(phost, 0xE9, 0xC0, 0x00, 0x00);
		EVE_Hal_hostCommand5(phost, 0xE6, 0x17, 0x00, 0x00);
#else
		/* REVIEW: Check if this matches the above settings!!! */
		bootCfgEn.boot = 1;
		bootCfgEn.ddrType = 1;
		bootCfgEn.gpReg = 0;
		bootCfgEn.enable = 1;
		EVE_Host_bootCfgEn(phost, bootCfgEn);
		bootCfg.ddr = 1;
		bootCfg.jt = 1;
		bootCfg.audio = 1;
		bootCfg.watchdog = 1;
		bootCfg.source = 0;
		EVE_Host_setBootCfg(phost, bootCfg); /* REG_BOOT_CONTROL settings: DDR(0) JT(1) AUD(1) WD(0) reserved source(0) */
		ddrType.speed = 0; /* 1333 */
		ddrType.type = 1;
		ddrType.size = 0; /* 128MB */
		EVE_Host_setDdrType(phost, ddrType);
		gpReg.mode = 0;
		EVE_Host_setGpReg(phost, gpReg); /* SPI Master slow mode(0) */
		bootCfgEn.boot = 1;
		bootCfgEn.ddrType = 1;
		bootCfgEn.gpReg = 0;
		bootCfgEn.enable = 0;
		EVE_Host_bootCfgEn(phost, bootCfgEn); /* enable(0) */
		sysPll = 576000000UL;
		freqByte = (uint32_t)((sysPll / EVE_FREQUENCY_DEFAULT) - 1); /* TODO: Does this need to take bootConfig system clock option into account??? also EVE_SYSTEM_CLOCK */
		sysClkDiv.sysPllCps = 1; /* default b'001' */
		sysClkDiv.freq = freqByte; /* system clock: 72MHz or 36MHz */
		EVE_Host_setClkDiv(phost, sysClkDiv);
#endif

		/* Transfer 5 zeroes to wake up BT820 */
		EVE_Hal_hostCommand5(phost, EVE_82X_ACTIVE, 0, 0, 0);
#endif
		EVE_sleep(300);

		/* Wait for valid chip ID */
		chipId = EVE_Hal_rd32(phost, ROM_CHIPID);
		while (EXTRACT_CHIPID(chipId) < EVE_FT800
		    || EXTRACT_CHIPID(chipId) > EVE_BT820)
		{
			eve_printf_debug("EVE ROM_CHIPID after wake up %lx\n", (unsigned long)chipId);
#if (defined(_WIN32) || defined(__linux__))
			if (totalTries == -1)
				totalTries = 0;
#endif

			++tries;
			EVE_sleep(20);
			if (phost->CbCmdWait && !phost->CbCmdWait(phost))
			{
				return false;
			}

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
			/* If we can read a valid boot status, assume BT820 - ROM_CHIPID is only set once the coprocessor is initialized */
			const uint32_t bootStatus = EVE_Hal_rd32(phost, BOOT_STATUS);
			const bool validBootStatus = EVE_Util_isValidBootStatus(bootStatus);
			eve_printf_debug("EVE BOOT_STATUS after wake up %lx\n", (unsigned long)bootStatus);
			if (validBootStatus)
				EVE_sleep(300); /* Sleep longer, may be running emulator in debug mode */
#endif


			chipId = EVE_Hal_rd32(phost, ROM_CHIPID);

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
#endif
		}
	} while (!chipId);
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	phost->ReadTimeoutOccured = false;
#endif

	/* Validate chip ID to ensure the correct HAL is used */
	/* ROM_CHIPID is valid across all EVE devices */
	if (expectedChipId && EXTRACT_CHIPID(chipId) != expectedChipId)
		eve_printf_debug("Mismatching EVE chip id %lx, expect model %lx\n", (unsigned long)((chipId >> 8) & 0xFF) | ((chipId & 0xFF) << 8), (unsigned long)expectedChipId);
	eve_printf_debug("EVE chip id %lx %lx.%lx (EVE gen %i)\n", (unsigned long)EVE_shortChipId(EXTRACT_CHIPID(chipId)), (unsigned long)((chipId >> 16) & 0xFF), (unsigned long)((chipId >> 24) & 0xFF), EVE_gen(EXTRACT_CHIPID(chipId)));

	/* Switch to the proper chip ID if applicable */

	/* Turn off previous audio playback (in case powerdown is not connected) */
	EVE_Hal_wr32(phost, REG_PLAYBACK_LENGTH, 0);


	/* Read Register ID to check if EVE is ready. */
	while ((id = EVE_Hal_rd8(phost, REG_ID)) != 0x7C)
	{
		eve_printf_debug("EVE register ID after wake up %x\n", (unsigned int)id);

		EVE_sleep(20);
		if (phost->CbCmdWait && !phost->CbCmdWait(phost))
			return false;
	}
	eve_printf_debug("EVE register ID after wake up %x\n", (unsigned int)id);
	eve_assert(chipId == EVE_Hal_rd32(phost, ROM_CHIPID));

	/* Read REG_CPURESET to check if engines are ready.
	    Bit 0 for coprocessor engine,
	    Bit 1 for touch engine,
	    Bit 2 for audio engine.
	*/
	while ((engineStatus = EVE_Hal_rd8(phost, REG_CPURESET)) != 0x00)
	{
		if (engineStatus & 0x01)
		{
			eve_printf_debug("Coprocessor engine is not ready\n");
		}
		if (engineStatus & 0x02)
		{
			eve_printf_debug("Touch engine is not ready\n");
		}
		if (engineStatus & 0x04)
		{
			eve_printf_debug("Audio engine is not ready\n");
		}

		if (EVE_HOST == EVE_HOST_BT8XXEMU && engineStatus == 0x02)
		{
			/* FIXME: Emulator behaviour of REG_CPURESET and touch engine */
			break;
		}

		EVE_sleep(20);
		if (phost->CbCmdWait && !phost->CbCmdWait(phost))
			return false;
	}
	eve_printf_debug("All engines are ready\n");

	/* Update REG_FREQUENCY as per user selected */
	if (bootup->SystemClock != EVE_SYSCLK_DEFAULT)
	{
		uint32_t clockMHz = bootup->SystemClock * 12;
		freq = clockMHz * 1000 * 1000;
		EVE_Hal_wr32(phost, REG_FREQUENCY, freq);
		EVE_Hal_flush(phost);
		eve_printf_debug("EVE clock frequency set to %d MHz\n", (unsigned int)clockMHz);
	}
	else
	{
		freq = EVE_Hal_rd32(phost, REG_FREQUENCY);
		eve_printf_debug("EVE default clock is %d MHz\n", (unsigned int)(freq / 1000000));
	}

	/* Switch to configured default SPI channel mode */

	/* Sanity check after SPI change */
	if (EVE_Hal_rd32(phost, REG_FREQUENCY) != freq)
	{
		eve_printf_debug("SPI channel configuration change failed\n");
		return false;
	}

	/* In some cases, for example, QSPI on MM817EV board with MM930LITE,
	   the drive strength is required to adjust for better signal integrity.
	   Setting to max current 20mA here is to play safe.  Users may adjust the
	   corresponding bits of REG_GPIOX according to their own situation. */
	/* FIXME: Is this the correct comment? */
	{
		if (EVE_CHIPID >= EVE_FT810)
		{
			EVE_Hal_wr16(phost, REG_GPIOX_DIR, 0xffff);
			EVE_Hal_wr16(phost, REG_GPIOX, 0xffff);
		}
		else
		{
			EVE_Hal_wr8(phost, REG_GPIO_DIR, 0xff);
			EVE_Hal_wr8(phost, REG_GPIO, 0xff);
		}
	}

	/* Update touch firmware */
#if EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT811) || EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT813)
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 6285)
#endif
	if ((EVE_CHIPID == EVE_FT811 || EVE_CHIPID == EVE_FT813) && (EVE_HOST != EVE_HOST_BT8XXEMU))
#ifdef _MSC_VER
#pragma warning(pop)
#endif
	{
		/* Download new firmware to fix pen up issue */
		/* It may cause resistive touch not working any more*/
		uploadTouchFirmware(phost);
		EVE_Hal_flush(phost);
		EVE_sleep(100);
	}
#endif

#if EVE_SUPPORT_CHIPID_SPECIFIC(EVE_FT800)
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 6285)
#endif
	if ((EVE_CHIPID == EVE_FT800) && (EVE_HOST != EVE_HOST_BT8XXEMU))
#ifdef _MSC_VER
#pragma warning(pop)
#endif
	{
		uploadTouchFirmware(phost);
		EVE_Hal_flush(phost);
		EVE_sleep(100);
	}
#endif

#if EVE_SUPPORT_CHIPID_RANGE(EVE_BT815, EVE_BT820)
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 6285)
#endif
	if ((EVE_CHIPID == EVE_BT815 || EVE_CHIPID == EVE_BT817) && (EVE_HOST != EVE_HOST_BT8XXEMU))
#ifdef _MSC_VER
#pragma warning(pop)
#endif
	{
	}
#endif



#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (phost->ReadTimeoutOccured)
	{
		eve_printf_debug("Read timeout occured\n");
		return false;
	}
	eve_printf_debug("RamGSize: %x \n", phost->RamGSize);
#endif

#if (defined(_WIN32) || defined(__linux__))
	if (bootup->StatusResult)
		*bootup->StatusResult = EVE_BOOTUP_STATUS_SUCCESS;
#endif
	return true;
}

/**
 * @brief
 *
 * @param phost Pointer to Hal context
 * @param config
 * @return true True if successful
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Util_config(EVE_HalContext *phost, EVE_ConfigParameters *config)
{
	/* IMPORTANT: Do not use EVE_CoCmd functions here, as they can be overridden by hooks */

	bool reconfigure = phost->PCLK;
	if (reconfigure)
	{
		/* If PCLK is already set, we're reconfiguring. Quiet flush first */
		eve_printf_debug("Reconfiguring\n");
		EVE_Cmd_waitFlush(phost);
	}

	const bool swapXY =
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	    (EVE_CHIPID >= EVE_BT820) ? EVE_Hal_rd8(phost, REG_RE_ROTATE) & 0x2 :
#endif
#if EVE_SUPPORT_CHIPID_RANGE(EVE_FT810, EVE_BT820)
	                              ((EVE_CHIPID >= EVE_FT810) ? EVE_Hal_rd8(phost, REG_ROTATE) & 0x2 : false);
#else
	    false;
#endif
	uint16_t wp;
	uint16_t rp;

#if EVE_SUPPORT_CHIPID_TO(EVE_FT810)
	if (EVE_CHIPID < EVE_FT810)
	{
		eve_assert(config->Width < 512);
		eve_assert(config->Height < 512);
	}
	else
#endif
	{
		eve_assert(config->Width < 2048);
		eve_assert(config->Height < 2048);
	}

	/* Turn off display output */
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
	{
		EVE_Hal_wr32(phost, REG_DISP, 0);
		EVE_Hal_wr32(phost, REG_SO_EN, 0);
	}
	else
#endif
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		EVE_Hal_wr8(phost, REG_PCLK, 0);
#endif
	}
	phost->PCLK = 0;

	EVE_Hal_wr16(phost, REG_HCYCLE, config->HCycle);
	EVE_Hal_wr16(phost, REG_HOFFSET, config->HOffset);
	EVE_Hal_wr16(phost, REG_HSYNC0, config->HSync0);
	EVE_Hal_wr16(phost, REG_HSYNC1, config->HSync1);
	EVE_Hal_wr16(phost, REG_VCYCLE, config->VCycle);
	EVE_Hal_wr16(phost, REG_VOFFSET, config->VOffset);
	EVE_Hal_wr16(phost, REG_VSYNC0, config->VSync0);
	EVE_Hal_wr16(phost, REG_VSYNC1, config->VSync1);
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
	if (EVE_CHIPID < EVE_BT820)
	{
		EVE_Hal_wr8(phost, REG_SWIZZLE, config->Swizzle);
	}
#endif
	EVE_Hal_wr8(phost, REG_PCLK_POL, config->PCLKPol);
	EVE_Hal_wr16(phost, REG_HSIZE, config->Width);
	EVE_Hal_wr16(phost, REG_VSIZE, config->Height);
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
	if (EVE_CHIPID < EVE_BT820)
	{
		EVE_Hal_wr16(phost, REG_CSPREAD, config->CSpread);
		EVE_Hal_wr16(phost, REG_DITHER, config->Dither);
		EVE_Hal_wr16(phost, REG_OUTBITS,
		    (uint16_t)(((config->OutBitsR & 0x7) << 6)
		        | ((config->OutBitsG & 0x7) << 3)
		        | (config->OutBitsB & 0x7)));
	}
#endif
	if (swapXY)
	{
		phost->Width = config->Height;
		phost->Height = config->Width;
	}
	else
	{
		phost->Width = config->Width;
		phost->Height = config->Height;
	}

#if EVE_SUPPORT_CHIPID_RANGE(EVE_BT817, EVE_BT820)
	bool pclk2X = false;
	if (EVE_CHIPID >= EVE_BT817 && EVE_CHIPID < EVE_BT820)
	{
		uint32_t freq = EVE_Hal_rd32(phost, REG_FREQUENCY);
		uint16_t pclkFreq = config->PClkFreq;
		if (!pclkFreq)
		{
			/* If not configured, match system frequency, in case a legacy configuration with PClk 1 is specified */
			/* PClk Freq is 60MHz by default, but we raise the system frequency to 72MHz during bootup */
			uint32_t refMul = freq / 6000000;
			uint32_t pllFreq = 12 * refMul;
			uint32_t range = pllFreq >= 160 ? 3 : (pllFreq >= 80 ? 2 : (pllFreq >= 40 ? 1 : 0));
			pclkFreq = 1 | ((refMul & 0x3F) << 4) | (range << 10);
		}
		EVE_Hal_wr32(phost, REG_PCLK_FREQ, pclkFreq);
		if (config->PClk2X)
		{
			/* User forces 2X */
			EVE_Hal_wr8(phost, REG_PCLK_2X, 1);
		}
		else if (config->PCLK == 1)
		{
			/* Send two pixels per system clock to the EXTSYNC block if PCLK_frequency > SystemClock */
			uint32_t pclkFrequency = getFreqFromPClkFreq(pclkFreq);
			pclk2X = pclkFrequency > freq;
			EVE_Hal_wr8(phost, REG_PCLK_2X, pclk2X);
		}
		else
		{
			EVE_Hal_wr8(phost, REG_PCLK_2X, 0);
		}
	}
#endif

#if EVE_SUPPORT_CHIPID_RANGE(EVE_BT815, EVE_BT820)
	if (EVE_CHIPID >= EVE_BT815 && EVE_CHIPID < EVE_BT820)
	{
		EVE_Hal_wr8(phost, REG_ADAPTIVE_FRAMERATE, config->AdaptiveFramerate);
	}
#endif

#if EVE_SUPPORT_CHIPID_RANGE(EVE_BT817, EVE_BT820)
	if (EVE_CHIPID >= EVE_BT817 && EVE_CHIPID < EVE_BT820)
	{
		EVE_Hal_wr16(phost, REG_AH_HCYCLE_MAX, config->AhHCycleMax);
	}
#endif


	/* TODO: Check if this goes after the HSF SUPPORT section, rather than here!! */
	/* Check duplicate register options!!! */
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820 && config->SwapchainFormat != -1)
	{
		/* Set up swapchain at the back,
		last 0x280000 bytes are reserved by coprocessor,
		store available RAM_G size somewhere too */

		int32_t scanoutSrcStride;
		uint32_t endAddr = phost->RamGSize - RAM_G_RESERVED;
		int swapchainFormat = config->SwapchainFormat;
		switch (swapchainFormat)
		{
		case RGB6:
			scanoutSrcStride = ((config->Width * 9) + 3) >> 2;
			break;
		case YCBCR:
			scanoutSrcStride = config->Width;
			break;
		default:
			swapchainFormat = RGB8;
		case RGB8:
			scanoutSrcStride = config->Width * 3;
			break;
		}

		int32_t bufferSize = scanoutSrcStride * config->Height;
		eve_printf_debug("Swapchain format: %i, stride: %i, buffer size: 2x %i bytes\n", swapchainFormat, scanoutSrcStride, bufferSize);
		uint32_t buffer0 = endAddr - bufferSize;
		uint32_t buffer1 = buffer0 - bufferSize;
		phost->RamGAvailable = buffer1;

		/* FIXME: Does this belong in the display configuration??? */
		EVE_Hal_wr32(phost, REG_I2S_CTL, 0);
		EVE_Hal_wr32(phost, REG_I2S_CFG, 0x400);
		EVE_Hal_wr32(phost, REG_I2S_EN, 1);
		EVE_Hal_wr32(phost, REG_I2S_FREQ, 0x3CF0);

		/* Configure two buffers */
		EVE_Hal_wr32(phost, REG_SC0_SIZE, 2);
		EVE_Hal_wr32(phost, REG_SC0_PTR0, buffer0);
		EVE_Hal_wr32(phost, REG_SC0_PTR1, buffer1);
		eve_printf_debug("REG_SC0_PTR0: %x \n", buffer0);
		eve_printf_debug("REG_SC0_PTR1: %x \n", buffer1);

		/* Set the RE (render engine) destination (REG_RE_DEST) to SWAPCHAIN_0 */
		EVE_Hal_wr32(phost, REG_RE_DEST, SWAPCHAIN_0);
		EVE_Hal_wr32(phost, REG_RE_FORMAT, swapchainFormat);
		EVE_Hal_wr32(phost, REG_RE_W, phost->Width);
		EVE_Hal_wr32(phost, REG_RE_H, phost->Height);
#if (EVE_CMD_CACHE_RENDER_TARGET)
		phost->CoRenderTargetDst = SWAPCHAIN_0;
		phost->CoRenderTargetFmt = swapchainFormat;
		phost->CoRenderTargetW = phost->Width;
		phost->CoRenderTargetH = phost->Height;
#endif

		/* Set the scanout source (REG_SO_SOURCE) to SWAPCHAIN_0 */
		EVE_Hal_wr32(phost, REG_SO_SOURCE, SWAPCHAIN_0);
		EVE_Hal_wr32(phost, REG_SO_FORMAT, swapchainFormat);
#if 0
		EVE_Hal_wr32(phost, REG_SO_MODE, 3); /* FIXME_BT820: DUPLICATE & calculated??? */
		EVE_Hal_wr32(phost, REG_SO_EN, 1); /* FIXME_BT820: DUPLICATE */
		EVE_Cmd_waitFlush(phost); /* FIXME: Duplicate??? */
#endif
	}
#endif

	EVE_Util_clearScreen(phost);

	/* Refresh fifo */
	wp = EVE_Cmd_wp(phost);
	rp = EVE_Cmd_rp(phost);
	EVE_Cmd_space(phost);
#if EVE_SUPPORT_CHIPID_FROM(EVE_FT810)
	if (EVE_CHIPID >= EVE_FT810)
	{
		phost->MediaFifoAddress = 0;
		phost->MediaFifoSize = 0;
	}
#endif

	/* Coprocessor needs a reset */
	if (reconfigure ? EVE_CMD_FAULT(rp) : (wp || rp))
	{
		/* If this occurs after powerdown and bootup, powerdown is not working */
		eve_printf_debug("Coprocessor fifo not empty\n");
		if (!EVE_Util_resetCoprocessor(phost))
			return false;
	}
	else
	{
		/* Setup coprocessor defaults */
		eve_printf_debug("Configure coprocessor defaults\n");
		EVE_Cmd_wr32(phost, CMD_DLSTART);
		EVE_Cmd_wr32(phost, CMD_COLDSTART);

		/* Set the latest API level.
		CMD_APILEVEL applicable since BT817. */
#if EVE_SUPPORT_CHIPID_RANGE(EVE_BT817, EVE_BT820)
		if (EVE_CHIPID >= EVE_BT817 && EVE_CHIPID < EVE_BT820)
		{
			EVE_Cmd_wr32(phost, CMD_APILEVEL);
			EVE_Cmd_wr32(phost, 2);
		}
#endif


		EVE_CoDlImpl_resetCoState(phost);
	}


	EVE_Hal_flush(phost);
	if (!EVE_Cmd_waitFlush(phost))
		return false;

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
	{
		uint32_t lvdsPllCfg = EVE_Hal_rd32(phost, LVDSPLL_CFG);
		lvdsPllCfg &= ~0xFUL;
		lvdsPllCfg |= (config->PCLK - 1); /* PCLK is used to store TXCLKDIV+1 */
		uint32_t lvdsCtlClk = ((config->RefClkFreq / config->PCLK) / 2) * 7; /* TODO: Verify if value 7 is NS from bit 10-4 or hardcoded */
		uint32_t lvdsCks = lvdsCtlClk < 400000000 ? 1 : 2;
		lvdsPllCfg &= ~(0x3UL << 11);
		lvdsPllCfg |= (lvdsCks << 11); /* LVDS clock range selection */
		EVE_Hal_wr32(phost, LVDSPLL_CFG, lvdsPllCfg);
		/* In 2 pixel per clock mode, also possible to select between 1 and 2 (single and dual channel) but defaults to dual here */
		uint32_t scanoutMode = (config->PixelsPerClock == 1 ? 0 : (config->PixelsPerClock == 2 ? 2 : 3));

		EVE_Hal_wr32(phost, REG_SO_MODE, scanoutMode);
		if (config->SwapchainFormat != -1)
		{
			EVE_Hal_wr32(phost, REG_SO_EN, 1); /* After this display is visible on the LCD */
			EVE_Hal_wr32(phost, REG_DISP, 1);
			EVE_Hal_wr32(phost, REG_PWM_DUTY, 128);
			phost->PCLK = 1;

			/* uint8_t TXPLLDiv = 0x03;
			 * EVE_Hal_wr32(phost, REG_LVDS_PLLCFG, (TXPLLDiv > 4 ? (0x00300870 + TXPLLDiv) : (0x00301070 + TXPLLDiv)));
			 */

			EVE_Hal_wr32(phost, REG_LVDS_EN, 0); /* TODO_REVIEW: Hardcoded configuration for BT812 */
			EVE_Hal_wr32(phost, REG_LVDS_EN, 7);
			/* EVE_Hal_wr32(phost, REG_LVDSTX_EN, LVDS_CH1_EN | LVDS_CH0_EN); <--- this one? */
			EVE_sleep(10);
		}

		/* !!!!!!!!!!! */
		/* TODO_REVIEW: Hardcoded configuration for BT812 */
		/* !!!!!!!!!!! */
		/*eve_printf_debug("lvdsPllCfg: %x \n", lvdsPllCfg);*/
		eve_printf_debug("LVDS_EN: %x \n", EVE_Hal_rd32(phost, LVDS_EN));
		eve_printf_debug("LVDSPLL_CFG: %x \n", EVE_Hal_rd32(phost, LVDSPLL_CFG));
		eve_printf_debug("LVDS_CTRL_CH0: %x \n", EVE_Hal_rd32(phost, LVDS_CTRL_CH0));
		eve_printf_debug("LVDS_CTRL_CH1: %x \n", EVE_Hal_rd32(phost, LVDS_CTRL_CH1));
		eve_printf_debug("LVDS_STAT is %x \n", EVE_Hal_rd32(phost, LVDS_STAT));
		eve_printf_debug("LVDS_ERR_STAT is %x \n", EVE_Hal_rd32(phost, LVDS_ERR_STAT));
	}
	else
#endif
	{
#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
		EVE_Hal_wr8(phost, REG_PCLK, config->PCLK); /* After this display is visible on the LCD */
		phost->PCLK = config->PCLK;
#endif
	}




	EVE_IDM2040_21R_RP2040_bootup();
	eve_printf_debug("after ILI9488 RP2040 bootup\n");
	EVE_Hal_restoreSPI(phost);

#if 0
	eve_printf_debug("REG_HSIZE: %i\n", (int)EVE_Hal_rd16(phost, REG_HSIZE));
	eve_printf_debug("REG_VSIZE: %i\n", (int)EVE_Hal_rd16(phost, REG_VSIZE));
	eve_printf_debug("REG_HCYCLE: %i\n", (int)EVE_Hal_rd16(phost, REG_HCYCLE));
	eve_printf_debug("REG_HOFFSET: %i\n", (int)EVE_Hal_rd16(phost, REG_HOFFSET));
	eve_printf_debug("REG_HSYNC0: %i\n", (int)EVE_Hal_rd16(phost, REG_HSYNC0));
	eve_printf_debug("REG_HSYNC1: %i\n", (int)EVE_Hal_rd16(phost, REG_HSYNC1));
	eve_printf_debug("REG_VCYCLE: %i\n", (int)EVE_Hal_rd16(phost, REG_VCYCLE));
	eve_printf_debug("REG_VOFFSET: %i\n", (int)EVE_Hal_rd16(phost, REG_VOFFSET));
	eve_printf_debug("REG_VSYNC0: %i\n", (int)EVE_Hal_rd16(phost, REG_VSYNC0));
	eve_printf_debug("REG_VSYNC1: %i\n", (int)EVE_Hal_rd16(phost, REG_VSYNC1));
	eve_printf_debug("REG_PCLK: %i\n", (int)EVE_Hal_rd16(phost, REG_PCLK));
	eve_printf_debug("REG_SWIZZLE: %i\n", (int)EVE_Hal_rd16(phost, REG_SWIZZLE));
	eve_printf_debug("REG_PCLK_POL: %i\n", (int)EVE_Hal_rd16(phost, REG_PCLK_POL));
	eve_printf_debug("REG_CSPREAD: %i\n", (int)EVE_Hal_rd16(phost, REG_CSPREAD));
	eve_printf_debug("REG_OUTBITS: %i\n", (int)EVE_Hal_rd16(phost, REG_OUTBITS));
	eve_printf_debug("REG_DITHER: %i\n", (int)EVE_Hal_rd16(phost, REG_DITHER));
#endif

#if 1
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	eve_printf_debug("LVDS_EN: %x \n", EVE_Hal_rd32(phost, REG_LVDS_EN));
	eve_printf_debug("LVDSPLL_CFG: %x \n", EVE_Hal_rd32(phost, REG_LVDS_PLLCFG));
	eve_printf_debug("LVDS_CTRL_CH0: %x \n", EVE_Hal_rd32(phost, REG_LVDS_CTRL_CH0));
	eve_printf_debug("LVDS_CTRL_CH1: %x \n", EVE_Hal_rd32(phost, REG_LVDS_CTRL_CH1));
	eve_printf_debug("LVDS_STAT: %x \n", EVE_Hal_rd32(phost, REG_LVDS_STAT));
	eve_printf_debug("LVDS_ERR_STAT: %x \n", EVE_Hal_rd32(phost, REG_LVDS_ERR_STAT));
	eve_printf_debug("REG_SO_EN: %x \n", EVE_Hal_rd32(phost, REG_SO_EN));
	eve_printf_debug("REG_SO_MODE: %x \n", EVE_Hal_rd32(phost, REG_SO_MODE));
#endif
#endif

#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
	{ /* TODO: Need a mechanism to include an auto-built patch combination */

		eve_printf_debug("Loading Patch...\n");
		uploadPlotPatch(phost); /* Load Plot Patch Data */

		char msg[128];
		EVE_Hal_rdMem(phost, msg, RAM_HIMEM, 128); /* read 128 bytes from RAM_REPORT */
		eve_printf_debug("Patch Report: %s\n", msg);

		EVE_Hal_parsePatchReport(phost, msg, sizeof(msg));

		EVE_Hal_startTransfer(phost, EVE_TRANSFER_WRITE, RAM_HIMEM);
		for (int i = 0; i < 128; i++)
			EVE_Hal_transfer8(phost, 0); /* Clear RAM_REPORT */
		EVE_Hal_endTransfer(phost);
	}
#endif

	eve_printf_debug("EVE configuration ready\n");

	return true;
}

/**
 * @brief
 *
 * @param phost Pointer to Hal context
 */
EVE_HAL_EXPORT void EVE_Util_shutdown(EVE_HalContext *phost)
{
	{
		if (EVE_CHIPID >= EVE_FT810 && (EVE_CHIPID < EVE_BT880 || EVE_CHIPID > EVE_BT883))
		{
			EVE_Hal_wr16(phost, REG_GPIOX_DIR, 0xffff);
			EVE_Hal_wr16(phost, REG_GPIOX, 0);
		}
		else
		{
			EVE_Hal_wr8(phost, REG_GPIO_DIR, 0xff);
			EVE_Hal_wr8(phost, REG_GPIO, 0);
		}
	}
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
	{
		EVE_Hal_wr8(phost, REG_SO_EN, 0);
	}
	else
#endif
	{
		EVE_Hal_wr8(phost, REG_PCLK, 0);
	}
	EVE_Hal_flush(phost);
	EVE_Hal_powerCycle(phost, false);
}


/**
Patch: OTP needs to be reactivated when the coprocessor is reset during CMD_LOGO
Applicable to: FT81X-series
*/
#define EVE_SUBPATCH_PTR 0x7ffeU /* NOTE: This address is only valid for FT81X */
/**
 * @brief
 *
 * @param phost Pointer to Hal context
 * @return bool
 */
static inline bool EVE_Util_needsSubPatch(EVE_HalContext *phost)
{
	return (EVE_CHIPID >= EVE_FT810) && (EVE_CHIPID <= EVE_FT813);
}

/**
Patch: Video patch from OTP needs to be reapplied after coprocessor reset
Applicable to: BT81X-series
*/
#define EVE_VIDEOPATCH_ADDR 0x309162UL /* NOTE: This address is only valid for BT815 and BT816 */
/**
 * @brief
 *
 * @param phost Pointer to Hal context
 * @return bool
 */
static inline bool EVE_Util_needsVideoPatch(EVE_HalContext *phost)
{
	return (EVE_CHIPID >= EVE_BT815) && (EVE_CHIPID <= EVE_BT816);
}


#if defined(_DEBUG)
/**
 * @brief Backup the last 128 bytes of RAM_G, which may be used for an error message
 *
 * @param phost Pointer to Hal context
 */
void debugBackupRamG(EVE_HalContext *phost)
{
	if (!phost->DebugMessageVisible)
	{
		EVE_Hal_rdMem(phost, phost->DebugBackup, RAM_G + RAM_G_SIZE - sizeof(phost->DebugBackup), sizeof(phost->DebugBackup));
		phost->DebugMessageVisible = true;
	}
}
/**
 * @brief
 *
 * @param phost Pointer to Hal context
 */
static void debugRestoreRamG(EVE_HalContext *phost)
{
	if (phost->DebugMessageVisible)
	{
		EVE_Hal_wrMem(phost, RAM_G + RAM_G_SIZE - sizeof(phost->DebugBackup), phost->DebugBackup, sizeof(phost->DebugBackup));
		phost->DebugMessageVisible = false;
	}
}
#endif

/**
 * @brief Reset Coprocessor
 *
 * @param phost Pointer to Hal context
 * @return true True if successful
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Util_resetCoprocessor(EVE_HalContext *phost)
{
	/* IMPORTANT: Do not use EVE_CoCmd functions here, as they can be overridden by hooks */

	const bool needsVideoPatch = EVE_Util_needsVideoPatch(phost);
	uint16_t videoPatchVector;
	bool ready;
	uint16_t rd;
	uint16_t wr;
	(void)rd;
	(void)wr;

	eve_printf_debug("Reset coprocessor\n");

	if (needsVideoPatch)
	{
		/* BT81X video patch */
		videoPatchVector = EVE_Hal_rd16(phost, EVE_VIDEOPATCH_ADDR);
	}

	/* Set REG_CPURESET to 1, to hold the coprocessor in the reset condition */
	EVE_Hal_wr8(phost, REG_CPURESET, 1);
	EVE_Hal_flush(phost);
	EVE_sleep(100);

	/* Set REG_CMD_READ and REG_CMD_WRITE to zero */
	EVE_Hal_wr16(phost, REG_CMD_READ, 0);
	EVE_Hal_wr16(phost, REG_CMD_WRITE, 0);
	EVE_Hal_wr16(phost, REG_CMD_DL, 0);
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
	if (EVE_CHIPID >= EVE_BT820)
	{
		EVE_Hal_wr8(phost, REG_SO_EN, phost->PCLK);
	}
	else
#endif
	{
		EVE_Hal_wr8(phost, REG_PCLK, phost->PCLK); /* j1 will set the pclk to 0 for that error case */
	}

	/* Stop playing audio in case video with audio was playing during reset */
	EVE_Hal_wr8(phost, REG_PLAYBACK_PLAY, 0);

	if (EVE_Util_needsSubPatch(phost))
	{
		/* Enable patched rom in case the reset is requested while CMD_LOGO is running.
		This is necessary as CMD_LOGO may swap to the other rom page */
		EVE_Hal_wr8(phost, REG_ROMSUB_SEL, 3);
	}

	/* Default */
	phost->CmdFault = false;

	/* Set REG_CPURESET to 0, to restart the coprocessor */
	EVE_Hal_wr8(phost, REG_CPURESET, 0);
	EVE_Hal_flush(phost);
	EVE_sleep(100);
	eve_assert((wr = EVE_Hal_rd16(phost, REG_CMD_WRITE)) == 0);
	eve_assert((rd = EVE_Hal_rd16(phost, REG_CMD_READ)) == 0);

	/* Refresh fifo */
	EVE_Cmd_waitFlush(phost);

	if (EVE_Util_needsSubPatch(phost))
	{
		/* Clear cmd with CMD_STOP, exiting CMD_EXECUTE may loop over, depending on OTP */
		EVE_Hal_startTransfer(phost, EVE_TRANSFER_WRITE, RAM_CMD);
		for (unsigned int i = 0; i < EVE_CMD_FIFO_SIZE; i += 4)
			EVE_Hal_transfer32(phost, CMD_STOP);
		EVE_Hal_endTransfer(phost);

		/* Go back into the patched coprocessor main loop */
		EVE_Hal_wr8(phost, REG_ROMSUB_SEL, 3);
		EVE_Cmd_startFunc(phost);
		EVE_Cmd_wr32(phost, (4294967047UL));
		EVE_Cmd_wr32(phost, EVE_SUBPATCH_PTR);
		EVE_Cmd_wr32(phost, 0);
		EVE_Cmd_endFunc(phost);
		EVE_Hal_flush(phost);
		eve_assert((wr = EVE_Hal_rd16(phost, REG_CMD_WRITE)) == 12);
		eve_assert((rd = EVE_Hal_rd16(phost, REG_CMD_READ)) == 0);

		/* Difficult to check when CMD_EXECUTE is processed when there's an OTP,
		since the read pointer keeps looping back to 0. */
		EVE_sleep(100);
		eve_assert((wr = EVE_Hal_rd16(phost, REG_CMD_WRITE)) == 12);
		eve_assert((rd = EVE_Hal_rd16(phost, REG_CMD_READ)) == 0);

		/* Need to manually stop previous command from repeating infinitely,
		however, this may cause the coprocessor to overshoot the command fifo,
		hence it's been filled with harmless CMD_STOP commands. */
		EVE_Hal_wr16(phost, REG_CMD_WRITE, 0);
		EVE_Hal_flush(phost);
		EVE_sleep(100);

		/* Refresh fifo */
		EVE_Cmd_waitFlush(phost);
		eve_assert((wr = EVE_Hal_rd16(phost, REG_CMD_WRITE)) == 0);
		eve_assert((rd = EVE_Hal_rd16(phost, REG_CMD_READ)) == 0);
	}

	if (needsVideoPatch)
	{
		/* BT81X video patch */
		EVE_Hal_wr16(phost, EVE_VIDEOPATCH_ADDR, videoPatchVector);
	}

	/* Cold start. Ensure that the coprocessor is ready. */
	EVE_Cmd_wr32(phost, CMD_DLSTART);
	EVE_Cmd_wr32(phost, CMD_COLDSTART);

	/* Set the latest API level.
	CMD_APILEVEL applicable since BT817. */


	/* Wait for coprocessor to be ready */
	ready = EVE_Cmd_waitFlush(phost);
	if (phost->CbCoprocessorReset) /* Notify */
		phost->CbCoprocessorReset(phost, !ready);

#if defined(_DEBUG)
	debugRestoreRamG(phost);
#endif
	EVE_CoDlImpl_resetCoState(phost);
	return ready;
}

/**
 * @brief Bootup Coprocessor
 *
 * @param phost Pointer to Hal context
 * @return true True if successful
 * @return false False if error
 */
EVE_HAL_EXPORT bool EVE_Util_bootupConfig(EVE_HalContext *phost)
{
	EVE_BootupParameters bootup;
	EVE_ConfigParameters config;

	EVE_Util_bootupDefaults(phost, &bootup);
	if (!EVE_Util_bootup(phost, &bootup))
	{
		return false;
	}

	EVE_Util_configDefaults(phost, &config, EVE_DISPLAY_DEFAULT);
	if (!EVE_Util_config(phost, &config))
	{
		EVE_Util_shutdown(phost);
		return false;
	}

	return true;
}

/**
 * @brief
 *
 * @param phost Pointer to Hal context
 * @param err
 */
void EVE_Util_forceFault(EVE_HalContext *phost, const char *err)
{
	/* Check if we're already in fault state */
	if (!EVE_Cmd_waitSpace(phost, 0))
		return;
#if 1
	/* Go into reset state and mimic a fault */
	EVE_Hal_wr8(phost, REG_CPURESET, 1);
	EVE_Hal_flush(phost);
	EVE_sleep(100);
	EVE_Hal_wr16(phost, REG_CMD_READ, 0xFFF);
	EVE_Hal_wr16(phost, REG_CMD_WRITE, 0xFFF);
#else
	/* TODO: Clean this up a bit */
	if (!EVE_Util_resetCoprocessor(phost))
		return;
	EVE_CoCmd_dlStart(phost);
	for (int i = 0; i < EVE_DL_COUNT; ++i)
		EVE_Cmd_wr32(phost, DISPLAY());
	EVE_Cmd_waitFlush(phost);
	EVE_Cmd_wr32(phost, DISPLAY());
	EVE_Hal_flush(phost);
	EVE_sleep(100);
#endif
	/* Fault state now */
	EVE_Cmd_waitFlush(phost);
#if 0
#if defined(_DEBUG)
#endif
#endif
}

bool EVE_Util_isRunning(EVE_HalContext *phost)
{
	return true;
}

/* end of file */
