/*
ESD Framework
Copyright (C) 2018  Bridgetek Pte Lte
Author: Jan Boon <jan.boon@kaetemi.be>
*/

/*
Resource info structure
*/

#ifndef ESD_COMPATIBILITY_RESOURCEINFO_H
#define ESD_COMPATIBILITY_RESOURCEINFO_H

#include "Esd_Core.h"
#include "Ft_Esd.h"
#include "Ft_Esd_GpuAlloc.h"

/// Number of available bitmap handles
#define FT_ESD_BITMAPHANDLE_NB ESD_BITMAPHANDLE_NB
#define FT_ESD_BITMAPHANDLE_CAP ESD_BITMAPHANDLE_CAP
#define FT_ESD_BITMAPHANDLE_INVALID ESD_BITMAPHANDLE_INVALID
#define FT_ESD_BITMAPHANDLE_VALID ESD_BITMAPHANDLE_VALID

/* Legacy spelling of the relocatable asset compression type (ESD 5.x interim
 * naming, emitted by older Font/Animation converter output). Same value;
 * assets load through CMD_LOADASSET either way. */
#define ESD_RESOURCE_RELOC ESD_RESOURCE_ASSET

/* Legacy spelling of the EVE-connected SD card resource check */
#define ESD_RESOURCE_IS_EVE_SDCARD(resourceType) ESD_RESOURCE_IS_SD(resourceType)

#endif /* #ifndef ESD_FONTINFO_H */

/* end of file */
