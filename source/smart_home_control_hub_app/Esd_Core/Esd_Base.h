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

#ifndef ESD_BASE__H
#define ESD_BASE__H

/*
Type definition

ESD_TYPE(uint32_t, Native = UInt32, Edit = Int)

ESD_TYPE(char *, Native = Latin1, Edit = String)

ESD_TYPE(Esd_BitmapCell *, Native = Pointer, Edit = Library)

typedef int32_t esd_int32_f4_t;
ESD_TYPE(esd_int32_f4_t, Native = Int32, Edit = Fixed4)

*/

#define ESD_TYPE(name, ...)
#define ESD_SYMBOL(name, ...)

/*
Enum definition.
Parses the enum identifiers, does not care about the integer or any other type of values

Usage examples:

ESD_ENUM(BitmapFormat, Type = uint32_t)
#define RGB 1
#define ARGB 2
ESD_END()

ESD_ENUM(BitmapFormat)
enum BitmapFormat
{
RGB = 1,
ARGB
};
ESD_END()

*/

#define ESD_ENUM(name, ...)
#define ESD_IDENTIFIER(name, ...)
#define ESD_END()

/* Node definition

Usage examples:

ESD_FUNCTION(testPrint, DisplayName = "Test Print", Icon = ":/icons/card-address.png")
ESD_PARAMETER(message, Type = char *)
void testPrint(char *message);

ESD_FUNCTION(EVE_CoCmd_dl, Include = "EVE_Hal.h")
ESD_PARAMETER(phost, Type = EVE_HalContext *, Default = "Esd_GetHost()", Hidden, Internal)
ESD_PARAMETER(dl, Type = uint32_t)

*/

#define ESD_GLOBAL(name, ...)

#define ESD_FUNCTION(name, ...)
#define ESD_METHOD(name, ...)
#define ESD_UPDATE(name, ...)
#define ESD_RENDER(name, ...)

#define ESD_LOGIC(name, ...)
#define ESD_ACTOR(name, ...)
#define ESD_WIDGET(name, ...)
#define ESD_PAGE(name, ...)
#define ESD_APPLICATION(name, ...)

#define ESD_PARAMETER(name, ...)

#define ESD_SLOT(name, ...)
#define ESD_SIGNAL(name, ...)
#define ESD_INPUT(name, ...)
#define ESD_ARRAY_INPUT(name, ...)
#define ESD_OUTPUT(name, ...)
#define ESD_VARIABLE(name, ...)
#define ESD_WRITER(name, ...)

#define ESD_CATEGORY(name, ...)

#include <stdlib.h>

#include <EVE_Hal.h>

#ifdef __cplusplus
extern "C" {
#endif

ESD_TYPE(void, Native = Void)
ESD_TYPE(char, Native = Char, Edit = String)
ESD_TYPE(signed char, Native = Int8, Edit = Integer)
ESD_TYPE(short, Native = Int16, Edit = Integer)
ESD_TYPE(int, Native = Int32, Edit = Integer)
ESD_TYPE(long, Native = Int32, Edit = Integer)
ESD_TYPE(long long, Native = Int64, Edit = Integer)
ESD_TYPE(unsigned char, Native = UInt8, Edit = Integer)
ESD_TYPE(unsigned short, Native = UInt16, Edit = Integer)
ESD_TYPE(unsigned int, Native = UInt32, Edit = Integer)
ESD_TYPE(unsigned long, Native = UInt32, Edit = Integer)
ESD_TYPE(unsigned long long, Native = UInt64, Edit = Integer)
ESD_TYPE(float, Native = Float, Edit = Real)
ESD_TYPE(double, Native = Double, Edit = Real)
ESD_TYPE(_Bool, Native = Bool, Edit = Boolean)
ESD_TYPE(char *, Native = Utf8, Edit = String)
ESD_TYPE(const char *, Native = Utf8, Edit = String)
ESD_TYPE(void *, Native = Pointer, Edit = None)

ESD_TYPE(int8_t, Native = Int8, Edit = Integer)
ESD_TYPE(uint8_t, Native = UInt8, Edit = Integer)
ESD_TYPE(int16_t, Native = Int16, Edit = Integer)
ESD_TYPE(uint16_t, Native = UInt16, Edit = Integer)
ESD_TYPE(int32_t, Native = Int32, Edit = Integer)
ESD_TYPE(uint32_t, Native = UInt32, Edit = Integer)
ESD_TYPE(int64_t, Native = Int64, Edit = Integer)
ESD_TYPE(uint64_t, Native = UInt64, Edit = Integer)
ESD_TYPE(ptrdiff_t, Native = IntPtr, Edit = Integer)
ESD_TYPE(size_t, Native = UIntPtr, Edit = Integer)
ESD_TYPE(bool, Native = Bool, Edit = Boolean)

ESD_TYPE(eve_tag_t, Native = UInt32, Edit = Integer)

ESD_TYPE(esd_int32_f16_t, Native = Int32, Edit = Fixed16)
typedef int32_t esd_int32_f16_t;

ESD_TYPE(esd_int32_f8_t, Native = Int32, Edit = Fixed8)
typedef int32_t esd_int32_f8_t;

ESD_TYPE(esd_int32_f4_t, Native = Int32, Edit = Fixed4)
typedef int32_t esd_int32_f4_t;

ESD_TYPE(esd_int32_f3_t, Native = Int32, Edit = Fixed3)
typedef int32_t esd_int32_f3_t;

ESD_TYPE(esd_int32_f2_t, Native = Int32, Edit = Fixed2)
typedef int32_t esd_int32_f2_t;

ESD_TYPE(esd_int16_f8_t, Native = Int16, Edit = Fixed8)
typedef int16_t esd_int16_f8_t;

ESD_TYPE(esd_int16_f4_t, Native = Int16, Edit = Fixed4)
typedef int16_t esd_int16_f4_t;

ESD_TYPE(esd_int16_f2_t, Native = Int16, Edit = Fixed2)
typedef int16_t esd_int16_f2_t;

ESD_TYPE(esd_argb32_t, Native = UInt32, Edit = ColorARGB)
typedef uint32_t esd_argb32_t;

ESD_TYPE(esd_rgb32_t, Native = UInt32, Edit = ColorRGB)
typedef uint32_t esd_rgb32_t;

ESD_TYPE(esd_fonticon_t, Native = FontIcon, Edit = String)
typedef const char *esd_fonticon_t;

ESD_TYPE(esd_classid_t, Native = UInt32, Edit = Library)
typedef uint32_t esd_classid_t;

ESD_TYPE(cstring, Native = CString, Edit = String)
typedef const char *cstring;

#ifdef ESD_EXTERN_LIBARY
#ifdef ESD_CORE_EXPORT
#undef ESD_CORE_EXPORT
#endif
#define ESD_CORE_EXPORT ESD_EXTERN_LIBARY
#else
#define ESD_CORE_EXPORT
#endif

#ifdef ESD_MEMORYPOOL_ALLOCATOR
#ifndef esd_malloc
#define esd_malloc(size) Esd_MemoryPool_Alloc(Esd_MP, size)
#endif
#ifndef esd_free
#define esd_free(ptr) Esd_MemoryPool_Free(Esd_MP, ptr)
#endif
#endif

#ifdef ESD_LITTLEFS_FLASH
#undef ESD_LITTLEFS_FLASH
#endif

#ifndef esd_malloc
#define esd_malloc(size) malloc(size)
#endif
#ifndef esd_free
#define esd_free(ptr) free(ptr)
#endif

#ifndef esd_scope
#define esd_scope eve_scope
#endif

ESD_TYPE(EVE_HalContext *, Native = Pointer, Edit = Library)

ESD_CATEGORY(EsdUtilities, DisplayName = "ESD Utilities")
ESD_CATEGORY(EsdRenderable, DisplayName = "ESD Render Functions")
ESD_CATEGORY(EveRenderFunctions, DisplayName = "Display List", Category = EsdRenderable)

/* A generic callback with context pointer */
typedef void (*Esd_Callback)(void *context);

ESD_FUNCTION(Esd_Noop, Attributes = ESD_CORE_EXPORT, Category = _GroupHidden)
ESD_PARAMETER(context, Type = void *)
ESD_CORE_EXPORT void Esd_Noop(void *context);

#define ESD_LOOPSTATE_NONE 0
#define ESD_LOOPSTATE_IDLE 1
#define ESD_LOOPSTATE_UPDATE 2
#define ESD_LOOPSTATE_RENDER 3

#define Esd_LogMessage(s) \
	do                    \
	{                     \
	} while (0)
#define Esd_LogWarning(s) \
	do                    \
	{                     \
	} while (0)
#define Esd_LogError(s) \
	do                  \
	{                   \
	} while (0)

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ESD_BASE__H */

/* end of file */
