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

#include "EVE_Config.h"

#if defined(_DEBUG)
#include "Esd_Base.h"
#include "Esd_GpuAlloc.h"

#include "Esd_FontInfo.h"

void Esd_CheckTypeSizes()
{
	eve_printf("sizeof(Esd_GpuHandle): %i\n", (int)sizeof(Esd_GpuHandle));
	eve_printf("sizeof(Esd_ResourceInfo): %i\n", (int)sizeof(Esd_ResourceInfo));
	eve_printf("sizeof(Esd_FontInfo): %i\n", (int)sizeof(Esd_FontInfo));
	eve_printf("sizeof(Esd_RomFontInfo): %i\n", (int)sizeof(Esd_RomFontInfo));
}

#endif

/* end of file */
