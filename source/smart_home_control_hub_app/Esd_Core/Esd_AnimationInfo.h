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

/*
ESD Framework
Copyright (C) 2022  Bridgetek Pte Lte
Author: Jan Boon <jan.boon@kaetemi.be>
*/

/*
Animation info structure
*/

#ifndef ESD_ANIMATIONINFO__H
#define ESD_ANIMATIONINFO__H

#include "Esd_Base.h"
#include "Esd_ResourceInfo.h"
#include "Esd_Math.h"

#ifdef __cplusplus
extern "C" {
#endif

ESD_TYPE(Esd_AnimationInfo, Native = Struct)
typedef struct Esd_AnimationInfo
{
	// Animation header object resource
	Esd_ResourceInfo Object;

	// Animation display list frames resource
	Esd_ResourceInfo Frames;

	// Animation ASTC bitmap atlas resource
	Esd_ResourceInfo Atlas;

	// (Runtime) Number of frames in the animation (from the animation header)
	int32_t NumFrames;

	// Display bounds of the animation
	Esd_Rect16 Rect;

} Esd_AnimationInfo;

ESD_TYPE(Esd_AnimationInfo *, Native = Pointer, Edit = Library)

/// Loads address of an animation object when using flash filesystem
/// Returns address in the format as specified by the BITMAP_SOURCE command (see ESD_DL_FLASH_ADDRESS and ESD_DL_RAM_G_ADDRESS macros)
/// Use `EVE_CoCmd_animStart` with ESD_DL_GET_FLASH_ADDRESS or `EVE_CoCmd_animStartRam` depending on ESD_DL_IS_FLASH_ADDRESS
/// Returns GA_INVALID if the animation cannot be loaded
ESD_CORE_EXPORT uint32_t Esd_LoadAnimation(Esd_AnimationInfo *animationInfo);

/// Internal: like Esd_LoadAnimation but reuses a caller-provided metadata buffer.
/// `metadata[0]` must be '\0' on entry (see Esd_LoadResourceEx); allows the dynamic
/// resource loader to pass already-read metadata instead of re-reading the sidecar.
ESD_CORE_EXPORT uint32_t Esd_LoadAnimationEx(Esd_AnimationInfo *animationInfo, uint8_t *metadata);

/// Remove any allocated RAM_G used by an animation
/// Reset cached addresses of an animation when using flash filesystem
ESD_CORE_EXPORT void Esd_FreeAnimation(Esd_AnimationInfo *animationInfo);

/// A function to get the number of frames in an animation. Returns 0 if the animation passed is NULL
ESD_FUNCTION(Esd_AnimationInfo_NumFrames, Type = int32_t, DisplayName = "ESD AnimationInfo GetNumFrames", Category = EsdUtilities, Inline)
ESD_PARAMETER(animationInfo, Type = Esd_AnimationInfo *)
static inline int32_t Esd_AnimationInfo_NumFrames(Esd_AnimationInfo *animationInfo)
{
	if (!animationInfo)
		return 0;
	return animationInfo->NumFrames;
}

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ESD_FONTINFO__H */

/* end of file */
