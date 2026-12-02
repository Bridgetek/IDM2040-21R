/**
 * @file EVE_LoadFile_FATFS.c
 * @brief Eve_Hal framework APIs for loading file with FATFS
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

#include "EVE_LoadFile.h"
#include "EVE_Platform.h"

#define MOUNT_POINT ""


/**
 * @brief Mount the SDcard
 *
 * @param phost Pointer to Hal context
 * @return true True if ok
 * @return false False if error
 */
bool EVE_Util_loadSdCard(EVE_HalContext *phost)
{
	return false;
}

EVE_HAL_EXPORT bool EVE_Util_sdCardReady(EVE_HalContext *phost)
{
	/* no-op */
	return false;
}

/**
 * @brief Load a raw file into RAM_G
 *
 * @param phost  Pointer to Hal context
 * @param address Address in RAM_G
 * @param filename File to load
 * @return true True if ok
 * @return false False if error
 */
bool EVE_Util_loadRawFile(EVE_HalContext *phost, uint32_t address, const char *filename)
{
	eve_printf_debug("No filesystem support, cannot open: \"%s\"\n", filename);
	return false;
}

/**
 * @brief Load file into RAM_G by CMD_INFLATE
 *
 * @param phost  Pointer to Hal context
 * @param address Address to write
 * @param filename File to load
 * @return true True if ok
 * @return false False if error
 */
static bool loadInflateFile(EVE_HalContext *phost, uint32_t address, const char *filename, bool asset, uint32_t options)
{
	eve_printf_debug("No filesystem support, cannot open: \"%s\"\n", filename);
	return false;
}

bool EVE_Util_loadInflateFile(EVE_HalContext *phost, uint32_t address, const char *filename)
{
	return loadInflateFile(phost, address, filename, false, 0);
}

bool EVE_Util_loadInflateFile_ex(EVE_HalContext *phost, uint32_t address, const char *filename, uint32_t options)
{
	return loadInflateFile(phost, address, filename, false, options);
}

bool EVE_Util_loadAssetFile(EVE_HalContext *phost, uint32_t address, const char *filename)
{
	return loadInflateFile(phost, address, filename, true, 0);
}

bool EVE_Util_loadAssetFile_ex(EVE_HalContext *phost, uint32_t address, const char *filename, uint32_t options)
{
	return loadInflateFile(phost, address, filename, true, options);
}

/**
 * @brief Load image into RAM_G
 *
 * @param phost  Pointer to Hal context
 * @param address Address in RAM_G
 * @param filename File to load
 * @param format Target format of image
 * @return true True if ok
 * @return false False if error
 */
bool EVE_Util_loadImageFile_ex(EVE_HalContext *phost, uint32_t address, const char *filename, uint32_t *format, uint32_t options)
{
	eve_printf_debug("No filesystem support, cannot open: \"%s\"\n", filename);
	return false;
}

bool EVE_Util_loadCmdFile(EVE_HalContext *phost, const char *filename, uint32_t *transfered)
{
	eve_printf_debug("No filesystem support, cannot open: \"%s\"\n", filename);
	return false;
}

size_t EVE_Util_readFile(EVE_HalContext *phost, uint8_t *buffer, size_t size, const char *filename)
{
	/* Read up to `size` number of bytes from the file into `buffer`, then return the number of read bytes */
	eve_printf_debug("No filesystem support, cannot open: \"%s\"\n", filename);
	return 0;
}

uint32_t EVE_Util_readDir(EVE_HalContext *phost, uint8_t *dst, uint32_t num, const char *path)
{
	/* List the directory as a sequence of zero-terminated names followed by an
	empty string, using the same result layout and codes as EVE_CoCmd_fsDir */
	eve_printf_debug("No filesystem support, cannot list: \"%s\"\n", path);
	return 2; /* ENOENT */
}

bool EVE_Util_loadMediaFile(EVE_HalContext *phost, const char *filename, uint32_t *transfered)
{

	eve_printf_debug("No filesystem support, cannot open: \"%s\"\n", filename);
	return false;
}

void EVE_Util_closeFile(EVE_HalContext *phost)
{
}

bool EVE_Util_loadFile(EVE_HalContext *phost, uint32_t address, uint32_t size, const char *filename, uint32_t *transfered)
{
	eve_printf_debug("No filesystem support, cannot open: \"%s\"\n", filename);
	return false;
}


/* end of file */
