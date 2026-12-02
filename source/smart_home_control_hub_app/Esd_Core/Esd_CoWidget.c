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


#include "Esd_CoWidget.h"
#include "Esd_Context.h"

void Esd_CoWidget_Spinner(void *owner, int16_t x, int16_t y, uint16_t style, uint16_t scale)
{
	Esd_CurrentContext->CmdOwner = owner;
	Esd_CurrentContext->CmdIsSpinner = true;
	EVE_CoDl_vertexFormat(Esd_GetHost(), 4);
	EVE_CoCmd_spinner(Esd_GetHost(), x, y, style, scale);
}

void Esd_CoWidget_ScreenSaver(void *owner)
{
	Esd_CurrentContext->CmdOwner = owner;
	EVE_CoCmd_screenSaver(Esd_GetHost());
}

void Esd_CoWidget_Sketch(void *owner, Esd_Rect16 globalRect, uint32_t addr, uint16_t format)
{
	Esd_CurrentContext->CmdOwner = owner;
	EVE_CoCmd_sketch(Esd_GetHost(), globalRect.X, globalRect.Y, globalRect.Width, globalRect.Height, addr, format);
}

void Esd_CoWidget_Stop(void *owner)
{
	if ((owner == Esd_CurrentContext->CmdOwner) || !owner)
	{
		EVE_CoCmd_stop(Esd_GetHost());
		Esd_CurrentContext->CmdOwner = NULL;
		Esd_CurrentContext->CmdIsSpinner = false;
	}
}

void Esd_CoWidget_PopupSpinner()
{
	EVE_HalContext *phost = Esd_GetHost();
	Esd_Context *ec = Esd_CurrentContext;
	ec->SpinnerX = phost->Width >> 1;
	ec->SpinnerY = phost->Height >> 1;
	ec->SpinnerStyle = 0; // Default spinner style
	ec->SpinnerScale = 0; // Default spinner scale
	ec->SpinnerPopup = true;
}

void Esd_CoWidget_PopupSpinnerEx(int16_t x, int16_t y, uint16_t style, uint16_t scale)
{
	Esd_Context *ec = Esd_CurrentContext;
	ec->SpinnerX = x;
	ec->SpinnerY = y;
	ec->SpinnerStyle = style;
	ec->SpinnerScale = scale;
	ec->SpinnerPopup = true;
}

void Esd_CoWidget_StopBgVideo()
{
}

static void Esd_CoWidget_LoadBgVideoFrame()
{
}

void Esd_CoWidget_Render()
{
	Esd_CoWidget_LoadBgVideoFrame();
}

/* Plays the specified Esd_BitmapInfo video in the background.
Video only, not applicable to bitmap cell animation.
Only one video can play in the background at a time.
Background play will be interrupted when any other video is started, and cannot be resumed. */
bool Esd_CoWidget_PlayBgVideo(Esd_BitmapCell video)
{
	eve_printf_debug("Video is not supported\n");
	return false;
}

bool Esd_CoWidget_PlayVideoFile(const char *filename, uint16_t options)
{
	eve_printf_debug("Video is not supported\n");
	return false;
}

bool Esd_CoWidget_PlayVideoFlash(uint32_t addr, uint16_t options)
{
	eve_printf_debug("Video from flash storage is not supported\n");
	return false;
}

bool Esd_CoWidget_PlayVideoSd(const char *filename, uint16_t options)
{
	eve_printf_debug("Video from the EVE SD card is not supported\n");
	return false;
}

bool Esd_CoWidget_PlayVideoProgMem(eve_progmem_const uint8_t *data, uint32_t size, uint16_t options)
{
	eve_printf_debug("Video is not supported\n");
	return false;
}

bool Esd_CoWidget_PlayVideo(Esd_BitmapCell video, uint16_t options)
{
	eve_printf_debug("Video is not supported\n");
	return false;
}
/* end of file */
