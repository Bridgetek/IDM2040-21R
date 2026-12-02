/**
 * @file EVE_LoadFile.h
 * @brief Eve_Hal framework APIs for loading file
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

#ifndef EVE_LOADFILE__H
#define EVE_LOADFILE__H
#include "EVE_Platform.h"


/*
On Windows platform, filenames are assumed to be in the local character set.
The unicode variants of the functions can be used for unicode paths.
On Linux platform, filenames are assumed to be in UTF-8.
On embedded platforms, filename character set depends on the filesystem library.
*/

typedef enum
{
	SDHOST_OK = 0, /**< 0, OK */
	SDHOST_ERROR, /**< general error */
	SDHOST_CARD_INSERTED, /**< card inserted */
	SDHOST_CARD_REMOVED, /**< card removed */
	SDHOST_INVALID_RESPONSE_TYPE, /**< invalid response */
	SDHOST_CMD_TIMEOUT, /**< command timeout */
	SDHOST_UNUSABLE_CARD, /**< card is unusable */
	SDHOST_CMD2_FAILED, /**< command 2 (get CID) failed */
	SDHOST_CMD3_FAILED, /**< command 3 (get RCA) failed */
	SDHOST_CMD8_FAILED, /**< command 8 (voltage check) failed */
	SDHOST_CMD9_FAILED, /**< command 9 (send CSD) failed */
	SDHOST_CMD55_FAILED, /**< command 55 (app cmd) failed */
	SDHOST_ACMD41_FAILED, /**< command 41 failed */
	SDHOST_CANNOT_ENTER_TRANSFER_STATE, /**< cannot enter transfer state */
	SDHOST_CANNOT_SET_CARD_BUS_WIDTH, /**< cannot set bus width */
	SDHOST_RESPONSE_ERROR, /**< response error */
	SDHOST_WRITE_ERROR, /**< read error */
	SDHOST_READ_ERROR, /**< write error */
	SDHOST_NOT_INITIALISED, /**< host is not initialised by driver */
	SDHOST_CARD_NOT_INITIALISED, /**< card is not initialised by driver */
} SDHOST_STATUS;

/* Load Host SD card */
EVE_HAL_EXPORT bool EVE_Util_loadSdCard(EVE_HalContext *phost);
EVE_HAL_EXPORT bool EVE_Util_sdCardReady(EVE_HalContext *phost);

EVE_HAL_EXPORT bool EVE_Util_loadRawFile(EVE_HalContext *phost, uint32_t address, const char *filename);
EVE_HAL_EXPORT bool EVE_Util_loadInflateFile(EVE_HalContext *phost, uint32_t address, const char *filename);

/** Same as EVE_Util_loadInflateFile, but with an options field. Pass OPT_MEDIAFIFO
to route the deflate payload through a RAM_G media fifo (caller must EVE_MediaFifo_set
first) instead of the cocmd FIFO, providing defense in depth against malformed/malicious
compressed input that could hide trailing coprocessor commands past end-of-stream.
OPT_MEDIAFIFO with CMD_INFLATE requires BT820+ (where CMD_INFLATE carries an
options field); pre-BT820 callers passing OPT_MEDIAFIFO get a debug warning and
false return. */
EVE_HAL_EXPORT bool EVE_Util_loadInflateFile_ex(EVE_HalContext *phost, uint32_t address, const char *filename, uint32_t options);

/** Load a relocatable asset (.reloc) into RAM_G using CMD_LOADASSET, streaming the file
through the command buffer (same mechanism as CMD_INFLATE). BT820+ only; false otherwise. */
EVE_HAL_EXPORT bool EVE_Util_loadAssetFile(EVE_HalContext *phost, uint32_t address, const char *filename);

/** Same as EVE_Util_loadAssetFile, but with an options field. Pass OPT_MEDIAFIFO
to source the asset bundle via a media fifo (caller must EVE_MediaFifo_set first)
instead of the cocmd FIFO, for the same defense-in-depth rationale as the _ex inflate
variant. BT820+. */
EVE_HAL_EXPORT bool EVE_Util_loadAssetFile_ex(EVE_HalContext *phost, uint32_t address, const char *filename, uint32_t options);

/** Load a file using CMD_LOADIMAGE.
The image format is provided as output to the optional format argument.
Pass OPT_MEDIAFIFO in options to route the JPEG/PNG payload through a RAM_G
media fifo (caller must EVE_MediaFifo_set first) instead of the cocmd FIFO,
defending against malformed/malicious image input that could hide coprocessor
commands past the decoder's end-of-stream marker. */
EVE_HAL_EXPORT bool EVE_Util_loadImageFile_ex(EVE_HalContext *phost, uint32_t address, const char *filename, uint32_t *format, uint32_t options);
static inline bool EVE_Util_loadImageFile(EVE_HalContext *phost, uint32_t address, const char *filename, uint32_t *format)
{
	return EVE_Util_loadImageFile_ex(phost, address, filename, format, OPT_NODL);
}

/** Load a file into the coprocessor FIFO */
EVE_HAL_EXPORT bool EVE_Util_loadCmdFile(EVE_HalContext *phost, const char *filename, uint32_t *transfered);

/** Read a file into a buffer, returns the number of bytes read */
EVE_HAL_EXPORT size_t EVE_Util_readFile(EVE_HalContext *phost, uint8_t *buffer, size_t size, const char *filename);

/** List a directory into a buffer as a sequence of zero-terminated names followed
by an empty string, matching the result layout of EVE_CoCmd_fsDir (the EVE SD card
listing). The path must end with a directory separator; an empty path lists the
filesystem root (the working directory on desktop platforms).
Returns 0 on success, 2 (ENOENT) if the directory cannot be opened, 5 (EIO) on a
filesystem error, or 12 (ENOMEM) if the buffer is too small for the listing. */
EVE_HAL_EXPORT uint32_t EVE_Util_readDir(EVE_HalContext *phost, uint8_t *dst, uint32_t num, const char *path);


#ifdef _WIN32

EVE_HAL_EXPORT bool EVE_Util_loadRawFileW(EVE_HalContext *phost, uint32_t address, const wchar_t *filename);
EVE_HAL_EXPORT bool EVE_Util_loadInflateFileW(EVE_HalContext *phost, uint32_t address, const wchar_t *filename);
EVE_HAL_EXPORT bool EVE_Util_loadInflateFileW_ex(EVE_HalContext *phost, uint32_t address, const wchar_t *filename, uint32_t options);
EVE_HAL_EXPORT bool EVE_Util_loadAssetFileW(EVE_HalContext *phost, uint32_t address, const wchar_t *filename);
EVE_HAL_EXPORT bool EVE_Util_loadAssetFileW_ex(EVE_HalContext *phost, uint32_t address, const wchar_t *filename, uint32_t options);

/** Load a file using CMD_LOADIMAGE.
The image format is provided as output to the optional format argument */
EVE_HAL_EXPORT bool EVE_Util_loadImageFileW_ex(EVE_HalContext *phost, uint32_t address, const wchar_t *filename, uint32_t *format, uint32_t options);
inline bool EVE_Util_loadImageFileW(EVE_HalContext *phost, uint32_t address, const wchar_t *filename, uint32_t *format)
{
	return EVE_Util_loadImageFileW_ex(phost, address, filename, format, OPT_NODL);
}

/** Load a file into the coprocessor FIFO */
EVE_HAL_EXPORT bool EVE_Util_loadCmdFileW(EVE_HalContext *phost, const wchar_t *filename, uint32_t *transfered);

/** Read a file into a buffer, returns the number of bytes read */
EVE_HAL_EXPORT size_t EVE_Util_readFileW(EVE_HalContext *phost, uint8_t *buffer, size_t size, const wchar_t *filename);


#endif

#endif /* EVE_LOADFILE__H */
/* end of file */
