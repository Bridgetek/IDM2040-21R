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

/**
 * @file Esd_LittleFS.h
 * @brief Shim mapping the legacy Esd_LittleFS API onto eve_extras' EVE_LittleFs.
 *
 * Each macro expands to the EVE_ call with &Esd_CurrentContext->LittleFs
 * (plus HalContext / GpuAlloc for Mount). Consumers must have Esd_Context.h
 * in scope; it includes this file, so the usual include suffices.
 */

#ifndef ESD_LITTLEFS__H
#define ESD_LITTLEFS__H

#include "EVE_LittleFS.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ESD_LITTLEFS_FLASH

#define Esd_LittleFS_Mount() \
	EVE_LittleFS_Mount(&Esd_CurrentContext->LittleFs, &Esd_CurrentContext->HalContext, &Esd_CurrentContext->GpuAlloc)

#define Esd_LittleFS_Unmount() \
	EVE_LittleFS_Unmount(&Esd_CurrentContext->LittleFs)

#define Esd_LittleFs_ReadMetadataFile(metadata, resourceFile) \
	EVE_LittleFs_ReadMetadataFile(&Esd_CurrentContext->LittleFs, (metadata), (resourceFile))

#endif /* ESD_LITTLEFS_FLASH */

#define Esd_LittleFs_LoadFlashAddress(addr, file, metadata) (FA_INVALID)

#ifdef __cplusplus
}
#endif

#endif /* ESD_LITTLEFS__H */
