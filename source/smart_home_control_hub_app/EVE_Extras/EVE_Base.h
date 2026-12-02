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
 * @file EVE_Base.h
 * @brief eve_extras shared base: EVE_EXTRAS_EXPORT, ESD metadata stubs,
 *        and EVE_Platform.h pull-in. Must not include anything from esd_core.
 */

#ifndef EVE_BASE_H
#define EVE_BASE_H

#include <stdint.h>
#include <stdbool.h>

#include "EVE_Platform.h"

/* ESD metadata stubs. Only the esd_core scanner predefines these. */
#ifndef ESD_TYPE
#define ESD_TYPE(name, ...)
#endif
#ifndef ESD_FUNCTION
#define ESD_FUNCTION(name, ...)
#endif
#ifndef ESD_PARAMETER
#define ESD_PARAMETER(name, ...)
#endif

/* EVE_EXTRAS_EXPORT: dllexport when building eve_extras, dllimport for
 * consumers. CMake predefines it (empty) on the build side. */
#ifndef EVE_EXTRAS_EXPORT
#define EVE_EXTRAS_EXPORT
#endif

#endif /* EVE_BASE_H */
