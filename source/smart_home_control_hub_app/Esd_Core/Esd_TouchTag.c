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


#include "Esd_TouchTag.h"
#include "Esd_Context.h"
#include "Esd_RenderTargetState.h"

#ifndef ESD_TOUCHTAG_DEBUG
#define ESD_TOUCHTAG_DEBUG 0
#endif

static uint32_t s_LastTagUpdate = ~0;
#if defined(_MSC_VER) && (_MSC_VER < 1800)
/* Designated initializers not supported in older Visual Studio versions */
static Esd_TouchTag s_NullTag = {
	NULL,
	Esd_Noop,
	Esd_Noop,
	Esd_Noop,
	0,
	false
};
#else
static Esd_TouchTag s_NullTag = {
	.Down = Esd_Noop,
	.Up = Esd_Noop,
	.Tap = Esd_Noop,
	.Tag = 0,
	.Set = false
};
#endif
static bool s_SuppressCurrentTags = 0;
static uint8_t s_GpuRegTouchTag = 0;
static uint8_t s_TagDown = 0;
static uint8_t s_TagUp = 0;
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
static bool s_LiveTouchActive = false;
#endif
typedef union
{
	uint32_t XY;
	struct
	{
		int16_t Y;
		int16_t X;
	};
} Esd_TouchPos_t;
static Esd_TouchPos_t s_TouchPos = { 0 };
int16_t s_TouchPosXDelta = 0;
int16_t s_TouchPosYDelta = 0;

static Esd_TouchTag *s_TagHandlers[256] = {
	&s_NullTag, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, &s_NullTag
};

ESD_CORE_EXPORT void Esd_TouchTag__Initializer(Esd_TouchTag *context)
{
	*context = s_NullTag;
}

ESD_CORE_EXPORT void Esd_TouchTag_Start(Esd_TouchTag *context)
{
	int i;


	if (context->Tag)
	{
		Esd_TouchTag_End(context);
	}

	// Allocate tag
	for (i = 1; i < 255; ++i)
	{
		if (!s_TagHandlers[i])
		{
			s_TagHandlers[i] = context;
			context->Tag = i;
			break;
		}
	}
}

ESD_CORE_EXPORT void Esd_TouchTag_Update(Esd_TouchTag *context)
{
	EVE_HalContext *phost = Esd_GetHost();
	(void)phost;
	if (s_LastTagUpdate != Esd_CurrentContext->UpdateCount)
	{
		uint32_t regTouchXY;
		uint8_t regTouchTag;
		uint32_t prevTouchXY = s_TouchPos.XY;
		uint8_t prevGpuRegTouchTag = s_GpuRegTouchTag;
		uint8_t prevTagDown = s_TagDown;
		uint8_t prevTagUp = s_TagUp;
		bool requestRender;
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820) || ESD_TOUCHTAG_DEBUG
		uint32_t liveTouchXY;
#endif
#if ESD_TOUCHTAG_DEBUG
		static bool logInitialized = false;
		static uint32_t lastLogMs = 0;
		static uint32_t lastLiveTouchXY = 0;
		static uint32_t lastTagXY = 0;
		static uint32_t lastHardwareTag = 0;
		static bool lastRequestRender = false;
		uint32_t hardwareTag;
		uint32_t logMs;
#endif

		// Global tag update
		s_LastTagUpdate = Esd_CurrentContext->UpdateCount;

		// Read registers
		regTouchXY = EVE_Hal_rd32(Esd_Host, REG_TOUCH_TAG_XY);
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820) || ESD_TOUCHTAG_DEBUG
		// Live coordinates can change while BT82x tag lookup is waiting for a render.
		liveTouchXY = EVE_Hal_rd32(phost, REG_TOUCH_SCREEN_XY);
#endif
#if ESD_TOUCHTAG_DEBUG
		hardwareTag = EVE_Hal_rd32(phost, REG_TOUCH_TAG);
#endif
		if (regTouchXY & 0x80008000)
		{
			// No touch
			regTouchTag = 0;
			s_TouchPosXDelta = 0;
			s_TouchPosYDelta = 0;
		}
		else
		{
			Esd_TouchPos_t prevPos;
			regTouchTag = EVE_Hal_rd8(Esd_Host, REG_TOUCH_TAG);
			if (!regTouchTag)
			{
				// Fallback when touching but touch tag 0 reported, stick to the last recorded tag
				// Happens when REG_TOUCH_TAG_XY is ahead of REG_TOUCH_TAG (tag is only detected after render), previous recorded tag will be 0 after no touch because of 0x80008000
				// Can also happen in case the user improperly draws a tag 0 somewhere, this causes issue when initial touch down occurs on a tag 0. Swiping over a tag 0 should cause no issue
				regTouchTag = s_GpuRegTouchTag;
			}
			if (regTouchTag && s_SuppressCurrentTags)
			{
				regTouchTag = 255;
			}
			prevPos = s_TouchPos;
			s_TouchPos.XY = regTouchXY;
			if (s_GpuRegTouchTag)
			{
				s_TouchPosXDelta = s_TouchPos.X - prevPos.X;
				s_TouchPosYDelta = s_TouchPos.Y - prevPos.Y;
			}
		}

		// Update up and down tags
		if (!s_TagDown)
		{
			s_TagDown = regTouchTag;
		}

		if (!regTouchTag)
		{
			s_TagUp = s_GpuRegTouchTag;
			s_TagDown = 0;
			s_SuppressCurrentTags = 0;
		}

		s_GpuRegTouchTag = regTouchTag;
		requestRender = prevTouchXY != s_TouchPos.XY || prevGpuRegTouchTag != s_GpuRegTouchTag
		    || prevTagDown != s_TagDown || prevTagUp != s_TagUp
		    || !(regTouchXY & 0x80008000) || s_TagDown;
#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
		if (EVE_CHIPID >= EVE_BT820)
		{
			bool liveTouchActive = !(liveTouchXY & 0x80008000);
			// Start tag evaluation on a new press, keep it refreshed while held,
			// and render the release even if no widget tag was acquired.
			requestRender = requestRender || liveTouchActive || liveTouchActive != s_LiveTouchActive;
			s_LiveTouchActive = liveTouchActive;
		}
#endif
#if ESD_TOUCHTAG_DEBUG
		logMs = EVE_millis();
		// Log changes immediately, plus one heartbeat per second while idle.
		if (!logInitialized || liveTouchXY != lastLiveTouchXY || regTouchXY != lastTagXY
		    || hardwareTag != lastHardwareTag || prevGpuRegTouchTag != s_GpuRegTouchTag
		    || prevTagDown != s_TagDown || prevTagUp != s_TagUp
		    || requestRender != lastRequestRender || (uint32_t)(logMs - lastLogMs) >= 1000)
		{
			printf("[TouchTag] update=%lu frame=%lu screenXY=0x%08lX live=%u tagXY=0x%08lX tag32=0x%08lX used=%u down=%u up=%u request=%u dirty=%u\n\n",
			    (unsigned long)Esd_CurrentContext->UpdateCount, (unsigned long)Esd_CurrentContext->Frame,
			    (unsigned long)liveTouchXY, (unsigned int)!(liveTouchXY & 0x80008000),
			    (unsigned long)regTouchXY, (unsigned long)hardwareTag,
			    (unsigned int)s_GpuRegTouchTag, (unsigned int)s_TagDown, (unsigned int)s_TagUp,
			    (unsigned int)requestRender, (unsigned int)Esd_CurrentContext->RenderRequested);
			logInitialized = true;
			lastLogMs = logMs;
			lastLiveTouchXY = liveTouchXY;
			lastTagXY = regTouchXY;
			lastHardwareTag = hardwareTag;
			lastRequestRender = requestRender;
		}
#endif
		if (requestRender)
		{
			Esd_RequestRender();
		}
	}

	if (!context)
		return;

	if (s_TagHandlers[context->Tag] != context)
	{
		// Tag was forced taken over by another widget (CMD_KEYS for example), need to get a new tag...
		context->Tag = 0;
		Esd_TouchTag_Start(context);
	}

	if (!context->Tag)
		return;


	// Tag is set
	if (context->Set)
	{
		// Tag unset
		if (s_TagDown != context->Tag)
		{
			context->Set = false;
#if ESD_TOUCHTAG_DEBUG
			printf("[TouchTag] Up tag=%u\n", (unsigned int)context->Tag);
#endif
			context->Up(context->Owner);
			if (s_TagUp == context->Tag)
			{
				// Down and up were the same, tap (TODO: Allow to supress tap when user was swiping)
#if ESD_TOUCHTAG_DEBUG
				printf("[TouchTag] Tap tag=%u\n", (unsigned int)context->Tag);
#endif
				context->Tap(context->Owner);
			}
		}
	}
	else
	{
		// Tag set
		if (s_TagDown == context->Tag)
		{
			context->Set = true;
#if ESD_TOUCHTAG_DEBUG
			printf("[TouchTag] Down tag=%u\n", (unsigned int)context->Tag);
#endif
			context->Down(context->Owner);
		}
	}
}

ESD_CORE_EXPORT void Esd_TouchTag_End(Esd_TouchTag *context)
{
	if (context->Set)
	{
		context->Set = false;
		// NOTE: Not necessarily a safe thing to call Up from End, but necessary when tags change
		context->Up(context->Owner);
	}
	if (context->Tag)
	{
		// Free tag
		if (s_TagHandlers[context->Tag] == context)
		{
			s_TagHandlers[context->Tag] = 0;
		}
		context->Tag = 0;
	}
}

ESD_CORE_EXPORT bool Esd_TouchTag_Touching(Esd_TouchTag *context)
{
	return context->Tag && (s_TagDown == context->Tag);
}

ESD_CORE_EXPORT bool Esd_TouchTag_Inside(Esd_TouchTag *context)
{
	return context->Tag && (s_TagDown == context->Tag) && (s_GpuRegTouchTag == context->Tag);
}

ESD_CORE_EXPORT bool Esd_TouchTag_Hover(Esd_TouchTag *context)
{
	return context->Tag && (s_GpuRegTouchTag == context->Tag);
}

ESD_CORE_EXPORT uint8_t Esd_TouchTag_Tag(Esd_TouchTag *context)
{
	if (context->Tag)
		return context->Tag;
	else
		return EVE_TAG_NONE; // Always return non-tag value if no tag
}

ESD_CORE_EXPORT uint8_t Esd_TouchTag_CurrentTag(Esd_TouchTag *context)
{
	return s_GpuRegTouchTag;
}

ESD_CORE_EXPORT int16_t Esd_TouchTag_TouchX(Esd_TouchTag *context)
{
	return s_TouchPos.X;
}

ESD_CORE_EXPORT int16_t Esd_TouchTag_TouchY(Esd_TouchTag *context)
{
	return s_TouchPos.Y;
}

ESD_CORE_EXPORT int16_t Esd_TouchTag_TouchXDelta(Esd_TouchTag *context)
{
	return s_TouchPosXDelta;
}

ESD_CORE_EXPORT int16_t Esd_TouchTag_TouchYDelta(Esd_TouchTag *context)
{
	return s_TouchPosYDelta;
}

ESD_CORE_EXPORT void Esd_TouchTag_SuppressCurrentTags()
{
	s_SuppressCurrentTags = 1;
}

/* end of file */
