/**
 * @file EVE_Config.h
 * @brief This file processes the input definitions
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

#ifndef EVE_CONFIG__H
#define EVE_CONFIG__H

#include "EVE_IntTypes.h"

/*

This file processes the input definitions,
the available list of which is specified further below for ESD using these macros.
- ESD_TARGET_GRAPHICS(definition, ...)
- ESD_TARGET_DISPLAY(definition, ...)
- ESD_TARGET_PLATFORM(definition, ...)
- ESD_TARGET_FLASH(definition, ...)

*/

#define ESD_TARGET_GRAPHICS(name, ...)
#define ESD_TARGET_DISPLAY(name, ...)
#define ESD_TARGET_PLATFORM(name, ...)
#define ESD_TARGET_FLASH(name, ...)
#define ESD_TARGET_RAM(name, ...)
#define ESD_TARGET_TOUCH(name, ...)
#define ESD_TARGET_SPICHANNEL(name, ...)

/* Chip IDs with EVE generation */
#define EVE_FT800 0x10800
#define EVE_FT801 0x10801
#define EVE_FT810 0x20810
#define EVE_FT811 0x20811
#define EVE_FT812 0x20812
#define EVE_FT813 0x20813
#define EVE_BT880 0x20880
#define EVE_BT881 0x20881
#define EVE_BT882 0x20882
#define EVE_BT883 0x20883
#define EVE_BT815 0x30815
#define EVE_BT816 0x30816
#define EVE_BT817 0x40817
#define EVE_BT818 0x40818
#define EVE_BT820 0x50820

/* EVE generations */
#define EVE1 1 /* FT800 and FT801 */
#define EVE2 2 /* FT810 to FT813, and BT880 to BT883 */
#define EVE3 3 /* BT815 and BT816 */
#define EVE4 4 /* BT817 and BT818 */
#define EVE5 5 /* BT820 */

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/*

Uses regex matching for supported targets.
See https://regexr.com/ for help on regex.

To match only PANL70:
\bPANL70\b
To match platforms starting with MM9
\bMM9
\bMM9\w*\b
Match anything (default):
\b\w+\b
Match nothing:
(?=a)b

IntegratedPlatform specifies that the platform chip is part of the target, the specified string is a display name
IntegratedFlash specifies that the flash chip is part of the target, the specified string is a display name
OverrideSupport specifies that the supported flash of the target overrides the Supported option
of any other target, overriding the Integrated options as well

Example:
SupportedPlatforms = "8XXEMU|\bMM9|FT4222|MPSSE"
SupportedFlash = "\bW25Q\w*\b|\bMX25L\w*\b

*/
ESD_TARGET_GRAPHICS(ME810A_HV35R, DisplayName = "ME810A-HV35R", SupportedDisplays = "\b(EVE_DISPLAY_ILI9488_HVGA_PORTRAIT)\b",SupportedPlatforms = "\b(EVE_PLATFORM_MM2040EV|EVE_PLATFORM_MM900EVXX)\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE)\b", LibraryTargets = "\b(FT81X|FT810)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_VM810C, DisplayName = "VM810C", SupportedDisplays = "\b(EVE_DISPLAY_WVGA|EVE_DISPLAY_WQVGA)\b",SupportedPlatforms = "\b(EVE_PLATFORM_MPSSE|EVE_PLATFORM_FT4222)\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE)\b", LibraryTargets = "\b(FT81X|FT810)\b")
ESD_TARGET_GRAPHICS(ME812A_WH50R, DisplayName = "ME812A-WH50R", SupportedDisplays = "\b(EVE_DISPLAY_WVGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_MM900EVXX|EVE_PLATFORM_MM2040EV)\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE)\b", LibraryTargets = "\b(FT81X|FT812)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(ME812AU_WH50R, DisplayName = "ME812AU-WH50R", SupportedDisplays = "\b(EVE_DISPLAY_WVGA)\b",SupportedPlatforms = "\b(EVE_PLATFORM_FT4222)\b", SupportedArchitectures = "\bFT4222\b", SupportedFlash = "(?=a)b",SupportedTouch = "\b(EVE_TOUCH_RESISTIVE)\b", LibraryTargets = "\b(FT81X|FT812)\b")
ESD_TARGET_GRAPHICS(ME813A_WH50C, DisplayName = "ME813A-WH50C", SupportedDisplays = "\b(EVE_DISPLAY_WVGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_MM900EVXX|EVE_PLATFORM_MM2040EV)\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL)\b", LibraryTargets = "\b(FT81X|FT813)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(ME813AU_WH50C, DisplayName = "ME813AU-WH50C", SupportedDisplays = "\b(EVE_DISPLAY_WVGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_FT4222)\b", SupportedArchitectures = "\bFT4222\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL)\b", LibraryTargets = "\b(FT81X|FT813)\b")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_VM816C, DisplayName = "VM816C", SupportedDisplays = "\b(EVE_DISPLAY_WVGA|EVE_DISPLAY_WQVGA)\b",SupportedPlatforms = "\b(EVE_PLATFORM_MPSSE|EVE_PLATFORM_FT4222)\b",IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE)\b", LibraryTargets = "\b(BT81X|BT816)\b", FirmwareFolder = "BT815")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_VM816C50A, DisplayName = "VM816C50A", SupportedDisplays = "\b(EVE_DISPLAY_WVGA)\b",SupportedPlatforms = "\b(EVE_PLATFORM_MPSSE)\b",IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE)\b", LibraryTargets = "\b(BT81X|BT816)\b", FirmwareFolder = "BT815")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_VM816CU50A, DisplayName = "VM816CU50A", SupportedDisplays = "\b(EVE_DISPLAY_WVGA)\b",SupportedPlatforms = "\b(EVE_PLATFORM_FT4222)\b",IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE)\b", LibraryTargets = "\b(BT81X|BT816)\b", FirmwareFolder = "BT815")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_VM820C, DisplayName = "VM820C", SupportedDisplays = "\b(EVE_DISPLAY_WUXGA)\b",SupportedPlatforms = "\b(EVE_PLATFORM_FT4222|EVE_PLATFORM_STM32_NUCLEO|EVE_PLATFORM_MM2040EV)\b", IntegratedFlash = "W25N01GV", SupportedTouch = "\b(EVE_TOUCH_GOODIX)\b", LibraryTargets = "\b(BT82X|BT820)\b", FirmwareFolder = "BT820")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_VM820B, DisplayName = "VM820B", SupportedDisplays = "\b(EVE_DISPLAY_FHD|EVE_DISPLAY_WXGA)\b",SupportedPlatforms = "\b(EVE_PLATFORM_FT4222)\b", IntegratedFlash = "W25N01GV", SupportedTouch = "\b(EVE_TOUCH_ILITEK)\b", LibraryTargets = "\b(BT82X|BT820)\b", FirmwareFolder = "BT820")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_VM820B15A, DisplayName = "VM820B15A", SupportedDisplays = "\b(EVE_DISPLAY_FHD)\b",SupportedPlatforms = "\b(EVE_PLATFORM_FT4222)\b", IntegratedFlash = "W25N01GV", SupportedTouch = "\b(EVE_TOUCH_ILITEK)\b", LibraryTargets = "\b(BT82X|BT820)\b", FirmwareFolder = "BT820")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_VM820B10A, DisplayName = "VM820B10A", SupportedDisplays = "\b(EVE_DISPLAY_WXGA)\b",SupportedPlatforms = "\b(EVE_PLATFORM_FT4222)\b", IntegratedFlash = "W25N01GV", SupportedTouch = "\b(EVE_TOUCH_ILITEK)\b", LibraryTargets = "\b(BT82X|BT820)\b", FirmwareFolder = "BT820")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_ME817EV, DisplayName = "ME817EV", SupportedDisplays = "\b(EVE_DISPLAY_WXGA|EVE_DISPLAY_WVGA|EVE_DISPLAY_WSVGA|EVE_DISPLAY_WXGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_STM32_NUCLEO|EVE_PLATFORM_MM900EVXX|EVE_PLATFORM_MM2040EV|EVE_PLATFORM_FT4222)\b", IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK)\b", LibraryTargets = "\b(BT81X|BT818)\b", FirmwareFolder = "BT817")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_ME817EV_STM32, DisplayName = "ME817EV", SupportedDisplays = "\b(EVE_DISPLAY_WSVGA|EVE_DISPLAY_WXGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_STM32_NUCLEO)\b", IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK)\b", LibraryTargets = "\b(BT81X|BT818)\b", FirmwareFolder = "BT817")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_ME817EV_WH10C, DisplayName = "ME817EV", SupportedDisplays = "\b(EVE_DISPLAY_WXGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_FT4222)\b", IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX)\b", LibraryTargets = "\b(BT81X|BT818)\b", FirmwareFolder = "BT817")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_ME817EV_WH70C, DisplayName = "ME817EV", SupportedDisplays = "\b(EVE_DISPLAY_WSVGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_MM900EVXX|EVE_PLATFORM_MM2040EV|EVE_PLATFORM_FT4222)\b", IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX)\b", LibraryTargets = "\b(BT81X|BT818)\b", FirmwareFolder = "BT817")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_GD3X_DAZZLER, DisplayName = "GD3X Dazzler", IntegratedDisplay = "HDMI 720p (1280x720)", SupportedPlatforms = "\b(EVE_PLATFORM_RP2040)\b", IntegratedFlash = "W25Q64", SupportedTouch = "\b(EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT81X|BT815)\b", FirmwareFolder = "BT815")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_IDM2040, DisplayName = "IDM2040-7A (BT817)",SupportedDisplays = "\b(EVE_DISPLAY_WVGA_NS|EVE_DISPLAY_WVGA)\b", IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX)\b", IntegratedPlatform = "RP2040", LibraryTargets = "\b(BT81X|BT818)\b", FirmwareFolder = "BT817")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_IDP_1000_04A, DisplayName = "IDP-1000-04A (BT817)", SupportedDisplays = "\b(EVE_DISPLAY_WXGA)\b",IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX)\b", IntegratedPlatform = "RP2040", LibraryTargets = "\b(BT81X|BT818)\b", FirmwareFolder = "BT817")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_IDP_5000_04A, DisplayName = "IDP-5000-04A (FT903)", SupportedDisplays = "\b(EVE_DISPLAY_WVGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_MM900EVXX)\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL)\b", LibraryTargets = "\b(FT81X|FT813)\b")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_IDP_4000_04A, DisplayName = "IDP-4000-04A (BT815)", SupportedDisplays = "\b(EVE_DISPLAY_WQVGA_SQ)\b",IntegratedFlash = "W25Q128", SupportedTouch = "\b(EVE_TOUCH_GOODIX)\b", IntegratedPlatform = "RP2040", LibraryTargets = "\b(BT81X|BT815)\b", FirmwareFolder = "BT815")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_IDP_3500_04A, DisplayName = "IDP-3500-04A (FT903)", SupportedDisplays = "\b(EVE_DISPLAY_HVGA)\b", SupportedPlatforms = "\b(EVE_PLATFORM_MM900EVXX)\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL)\b", LibraryTargets = "\b(FT81X|FT811)\b")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_IDM2040_43A, DisplayName = "IDM2040-43A (BT883)", SupportedDisplays = "\b(EVE_DISPLAY_WQVGA)\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX)\b", IntegratedPlatform = "RP2040", LibraryTargets = "\b(FT81X|FT813)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_IDM2040_21R, DisplayName = "IDM2040-21R (FT800)", SupportedDisplays = "\b(EVE_DISPLAY_WQVGA_SQ)\b", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX)\b", IntegratedPlatform = "RP2040", LibraryTargets = "\b(FT80X|FT800)\b", FirmwareFolder = "-")

ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT820, DisplayName = "BT820", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT82X|BT820)\b", FirmwareFolder = "BT820")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT818, DisplayName = "BT818", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT81X|BT818)\b", FirmwareFolder = "BT817")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT817, DisplayName = "BT817", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT81X|BT817)\b", FirmwareFolder = "BT817")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT816, DisplayName = "BT816", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT81X|BT816)\b", FirmwareFolder = "BT815")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT815, DisplayName = "BT815", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT81X|BT815)\b", FirmwareFolder = "BT815")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT880, DisplayName = "BT880", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT88X|BT880)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT882, DisplayName = "BT882", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT88X|BT882)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT881, DisplayName = "BT881", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT88X|BT881)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_BT883, DisplayName = "BT883", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(BT88X|BT883)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_FT800, DisplayName = "FT800", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(FT80X|FT800)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_FT801, DisplayName = "FT801", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(FT80X|FT801)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_FT810, DisplayName = "FT810", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(FT81X|FT810)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_FT812, DisplayName = "FT812", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_RESISTIVE|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(FT81X|FT812)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_FT811, DisplayName = "FT811", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(FT81X|FT811)\b", FirmwareFolder = "-")
ESD_TARGET_GRAPHICS(EVE_GRAPHICS_FT813, DisplayName = "FT813", SupportedFlash = "(?=a)b", SupportedTouch = "\b(EVE_TOUCH_FOCAL|EVE_TOUCH_GOODIX|EVE_TOUCH_ILITEK|EVE_TOUCH_DISABLED)\b", LibraryTargets = "\b(FT81X|FT813)\b", FirmwareFolder = "-")

/* Landscape */
ESD_TARGET_DISPLAY(EVE_DISPLAY_QVGA, DisplayName = "QVGA (320x240)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_WQVGA, DisplayName = "WQVGA (480x272)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_WQVGA_SQ, DisplayName = "WQVGA (480x480)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_WVGA, DisplayName = "WVGA (800x480)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_WVGA_NS, DisplayName = "WVGA (800x480) 1.792:1") /* pixel aspect ratio 1.792:1 non square */
ESD_TARGET_DISPLAY(EVE_DISPLAY_WSVGA, DisplayName = "WSVGA (1024x600)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_WXGA, DisplayName = "WXGA (1280x800)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_HDTV, DisplayName = "HDTV (1280x720)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_FHD, DisplayName = "FHD (1920x1080)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_WUXGA, DisplayName = "WUXGA (1920x1200)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_HVGA, DisplayName = "HVGA (320x480)")

/* Portrait */
ESD_TARGET_DISPLAY(EVE_DISPLAY_ILI9488_HVGA_PORTRAIT, DisplayName = "ILI9488 (320x480)")
ESD_TARGET_DISPLAY(EVE_DISPLAY_KD2401_HVGA_PORTRAIT, DisplayName = "KD2401 (320x480)")

ESD_TARGET_PLATFORM(EVE_PLATFORM_BT8XXEMU, DisplayName = "BT8XXEMU (PC)", Icon = ":/icons/game-monitor.png", OverrideSupport, SupportedFlash = "\b\w*_W25Q\w*\b|\b\w*_MX25L\w*\b", SupportedArchitectures = "\bBT8XXEMU\b")
ESD_TARGET_PLATFORM(EVE_PLATFORM_MM900EVXX, DisplayName = "MM900EVXX (FT900)", SupportedArchitectures = "\bFT32\b")
#if 0
/* ESD_TARGET_PLATFORM(MM930MINI, DisplayName = "MM930Mini", SupportedArchitectures = "\bFT32\b") */
/* ESD_TARGET_PLATFORM(MM930LITE, DisplayName = "MM930Lite", SupportedArchitectures = "\bFT32\b") */
/* ESD_TARGET_PLATFORM(MM932LC, DisplayName = "MM932LC", SupportedArchitectures = "\bFT32\b") */
#endif
ESD_TARGET_PLATFORM(EVE_PLATFORM_FT4222, DisplayName = "FT4222 (PC)", Icon = ":/icons/terminal.png", SupportedArchitectures = "\bFT4222\b")
ESD_TARGET_PLATFORM(EVE_PLATFORM_MPSSE, DisplayName = "MPSSE (PC)", Icon = ":/icons/terminal.png", SupportedArchitectures = "\bMPSSE\b")
ESD_TARGET_PLATFORM(EVE_PLATFORM_RP2040, DisplayName = "Raspberry Pi Pico", SupportedArchitectures = "\bPICO\b")
ESD_TARGET_PLATFORM(EVE_PLATFORM_MM2040EV, DisplayName = "MM2040EV (RP2040)", SupportedArchitectures = "\bPICO\b")
//ESD_TARGET_PLATFORM(EVE_PLATFORM_STM32, DisplayName = "STM32F401CCU", SupportedArchitectures = "\bSTM32\b")
ESD_TARGET_PLATFORM(EVE_PLATFORM_STM32_NUCLEO, DisplayName = "NUCLEO-F401RE", SupportedArchitectures = "\bSTM32\b")

ESD_TARGET_FLASH(EVE_FLASH_2MB, DisplayName = "16 Mbit (2 MB)")
ESD_TARGET_FLASH(EVE_FLASH_4MB, DisplayName = "32 Mbit (4 MB)")
ESD_TARGET_FLASH(EVE_FLASH_8MB, DisplayName = "64 Mbit (8 MB)")
ESD_TARGET_FLASH(EVE_FLASH_16MB, DisplayName = "128 Mbit (16 MB)")
ESD_TARGET_FLASH(EVE_FLASH_32MB, DisplayName = "256 Mbit (32 MB)")
ESD_TARGET_FLASH(EVE_FLASH_64MB, DisplayName = "512 Mbit (64 MB)")
ESD_TARGET_FLASH(EVE_FLASH_128MB, DisplayName = "1024 Mbit (128 MB)")
ESD_TARGET_FLASH(EVE_FLASH_256MB, DisplayName = "2048 Mbit (256 MB)")
ESD_TARGET_FLASH(EVE_FLASH_DISABLED, DisplayName = "Disabled")

ESD_TARGET_TOUCH(EVE_TOUCH_FOCAL, DisplayName = "FocalTech")
ESD_TARGET_TOUCH(EVE_TOUCH_GOODIX, DisplayName = "Goodix")
ESD_TARGET_TOUCH(EVE_TOUCH_RESISTIVE, DisplayName = "Resistive")
ESD_TARGET_TOUCH(EVE_TOUCH_ILITEK, DisplayName = "Ilitek")
ESD_TARGET_TOUCH(EVE_TOUCH_DISABLED, DisplayName = "Disabled")

ESD_TARGET_SPICHANNEL(EVE_SPICHANNEL_SINGLE, DisplayName = "SPI Single Channel")
ESD_TARGET_SPICHANNEL(EVE_SPICHANNEL_QUAD, DisplayName = "SPI Quad Channels")

/* Specified RAM size is only applicable to emulator (or ESD simulation). On hardware, the DDR type is stored in OTP */
ESD_TARGET_RAM(EVE_EMULATOR_RAM_1GB, DisplayName = "1GB") /* 1073741824 bytes */
ESD_TARGET_RAM(EVE_EMULATOR_RAM_512MB, DisplayName = "512MB") /* 536870912 bytes */
ESD_TARGET_RAM(EVE_EMULATOR_RAM_256MB, DisplayName = "256MB") /* 268435456 bytes */
ESD_TARGET_RAM(EVE_EMULATOR_RAM_128MB, DisplayName = "128MB") /* 134217728 bytes */
ESD_TARGET_RAM(EVE_EMULATOR_RAM_64MB, DisplayName = "64MB") /* 67108864 bytes */
ESD_TARGET_RAM(EVE_EMULATOR_RAM_32MB, DisplayName = "32MB") /* 33554432 bytes */

/*

The following values are set based on the input definitions.
Do not set these values manually; instead, use the specific user definitions.

Graphics target:
- EVE_SUPPORT_CHIPID=EVE_FT800
- EVE_SUPPORT_CHIPID=EVE_FT801
- EVE_SUPPORT_CHIPID=EVE_FT810
- EVE_SUPPORT_CHIPID=EVE_FT811
- EVE_SUPPORT_CHIPID=EVE_FT812
- EVE_SUPPORT_CHIPID=EVE_FT813
- EVE_SUPPORT_CHIPID=EVE_BT880
- EVE_SUPPORT_CHIPID=EVE_BT881
- EVE_SUPPORT_CHIPID=EVE_BT882
- EVE_SUPPORT_CHIPID=EVE_BT883
- EVE_SUPPORT_CHIPID=EVE_BT815
- EVE_SUPPORT_CHIPID=EVE_BT816
- EVE_SUPPORT_CHIPID=EVE_BT817
- EVE_SUPPORT_CHIPID=EVE_BT818
- EVE_SUPPORT_CHIPID=EVE_BT820

Platform target:
- BT8XXEMU_PLATFORM (set EVE_PLATFORM_BT8XXEMU)
- FT9XX_PLATFORM (set EVE_PLATFORM_MM900EVXX)
- FT4222_PLATFORM (set EVE_PLATFORM_FT4222)
- MPSSE_PLATFORM (set EVE_PLATFORM_MPSSE)
- RP2040_PLATFORM (set EVE_PLATFORM_RP2040)
- STM32_PLATFORM (set EVE_PLATFORM_STM32)										 

Display resolution:
- DISPLAY_RESOLUTION_QVGA
- DISPLAY_RESOLUTION_WQVGA
- DISPLAY_RESOLUTION_WVGA
- DISPLAY_RESOLUTION_WSVGA
- DISPLAY_RESOLUTION_WXGA
- DISPLAY_RESOLUTION_HVGA_PORTRAIT

Flash, with size in megabytes:
- EVE_FLASH_AVAILABLE
- EVE_FLASH_SIZE=16

Additionally, the following support flags are set:
- EVE_SUPPORT_FLASH (Set even if EVE_FLASH_AVAILABLE is not set)
- EVE_SUPPORT_UNICODE
- EVE_SUPPORT_ASTC
- EVE_SUPPORT_PNG
- EVE_SUPPORT_VIDEO
- EVE_SUPPORT_CMDB
- EVE_SUPPORT_MEDIAFIFO
- EVE_SUPPORT_DDR
- EVE_SUPPORT_CAPACITIVE
- EVE_SUPPORT_RESISTIVE

*/

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/*

Remap options.

*/


/*

Remap manual use of internal macros, internal macros are mapped at the end of this file (due to ESD_SIMULATION overrides)
(Conditional code should check the internal macros MPSSE_PLATFORM, etc. and not the user-specified macros.)

*/

/*

Map legacy FT900 board definitions to the current generic host platform.

*/

/*

Validate the configured options.

*/
#define EVE_GRAPHICS_AVAILABLE

#include "EVE_Display.h"
#define EVE_DISPLAY_AVAILABLE

#define EVE_PLATFORM_AVAILABLE


#define EVE_TOUCH_AVAILABLE


/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/*

The selected graphics module below must set one of the following options.
(Users must select the graphics module definition, *not* one of these enable options.)
- FT800_ENABLE
- FT801_ENABLE
- FT810_ENABLE
- FT811_ENABLE
- FT812_ENABLE
- FT813_ENABLE
- BT880_ENABLE
- BT881_ENABLE
- BT882_ENABLE
- BT883_ENABLE
- BT815_ENABLE
- BT816_ENABLE
- BT817_ENABLE
- BT818_ENABLE
- BT820_ENABLE

It may also set platform, display, and flash values if none are configured.

*/

#define FT800_ENABLE
#define ENABLE_SPI_SINGLE



#define ENABLE_IDM2040_21R_RP2040



/** Re-Mapping FT800 Series to FT80X */
#define FT80X_ENABLE

/** Re-Mapping FT810 Series to FT81X */

/** Re-Mapping BT880 Series to BT88X */

/** Re-Mapping BT815 Series to BT81X */

/** Re-Mapping BT817 Series to BT81XA */

/** Re-Mapping BT820 Series to BT82X */

/** Model numbered macro for versioning convenience. */
#define EVE_SUPPORT_CHIPID EVE_FT800
#define EVE_SUPPORT_GEN EVE1
#define FT_800_ENABLE

#define FT_80X_ENABLE

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

#define DISPLAY_RESOLUTION_WQVGA_SQ

#ifndef EVE_DISPLAY_REFRESH
#define EVE_DISPLAY_REFRESH 0
#endif

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/* The following are only used in ESD to configure the most appropriate flash emulation */

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/*

Ultimately, the platform selection must set one of the following internal platform flags.
- BT8XXEMU_PLATFORM
- FT9XX_PLATFORM
- FT4222_PLATFORM
- MPSSE_PLATFORM
- RP2040_PLATFORM
- STM32_PLATFORM
These may only be set by one of the platform target definitions, and should not be set manually by the user.

*/

#if defined(__FT900__)
// error : inserted by coan: "#define FT900_PLATFORM" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1753)

#elif defined(__FT930__)
// error : inserted by coan: "#define FT93X_PLATFORM" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1758)

/* FIXME: Also detect platform for STM32 from precompiler values */

#else
#define RP2040_PLATFORM

#endif





#define EMBEDDED_PLATFORM
#define EVE_HOST EVE_HOST_EMBEDDED

#define EVE_CONFIG__STR(x) #x
#define EVE_CONFIG_STR(x) EVE_CONFIG__STR(x)

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

#define EVE_PLATFORM_AVAILABLE




/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/* Under multi target, the build should create a dynamic library
 * Multi target is used by EVE Screen Editor for uploading to a device
 */
#ifndef EVE_HAL_EXPORT
#define EVE_HAL_EXPORT
#endif


/* Under multi target, enable all desktop functionality.
 * None should have been defined previously.
 */
#define EVE_CHIPID EVE_SUPPORT_CHIPID
#define EVE_GEN EVE_SUPPORT_GEN

#if (EVE_SUPPORT_CHIPID >= EVE_BT820)
// error : inserted by coan: "#define EVE_OSC_FREQ (38400000UL)" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1905)
#endif

/* Macros to simplify support ranges
 * If we are building in multi-graphics, EVE_SUPPORT_CHIPID will always be the highest gen support that's been enabled
 * If we are building in single graphics target, EVE_SUPPORT_CHIPID will be the exact gen that we are running on
 */
#define EVE_SUPPORT_CHIPID_FROM(chipId) (EVE_SUPPORT_CHIPID >= chipId) /**< Feature is supported as of the given chip id */
#define EVE_SUPPORT_CHIPID_TO(chipId) (EVE_SUPPORT_CHIPID < chipId) /**< To, exclusive */
#define EVE_SUPPORT_CHIPID_RANGE(chipIdFrom, chipIdTo) ((EVE_SUPPORT_CHIPID >= chipIdFrom) && (EVE_SUPPORT_CHIPID < chipIdTo)) /** Range, from inclusive, to exclusive */
#define EVE_SUPPORT_CHIPID_SPECIFIC(chipId) (EVE_SUPPORT_CHIPID == chipId) /**< Feature is supported only on the given chip id */

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/** Feature support.
 * Avoid hardcoding specific EVE models throughout the libraries.
 * Allows disabling specific features for debugging purposes.
 */
#if (EVE_SUPPORT_CHIPID >= EVE_BT820)
// error : inserted by coan: "#define EVE_SUPPORT_DDR" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1934)
// error : inserted by coan: "#define EVE_SUPPORT_LVDS" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1935)
// error : inserted by coan: "#define EVE_SUPPORT_RENDERTARGET" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1936)
// error : inserted by coan: "#define EVE_SUPPORT_SDCARD" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1937)
// error : inserted by coan: "#define EVE_SUPPORT_FONTSEXT2" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1938)
#endif
#if ((EVE_SUPPORT_CHIPID >= EVE_BT817) && (EVE_SUPPORT_CHIPID < EVE_BT820))
// error : inserted by coan: "#define EVE_SUPPORT_HSF" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1941)
#endif
#if (EVE_SUPPORT_CHIPID >= EVE_BT815)
// error : inserted by coan: "#define EVE_SUPPORT_FLASH" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1944)
// error : inserted by coan: "#define EVE_SUPPORT_UNICODE" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1945)
// error : inserted by coan: "#define EVE_SUPPORT_ASTC" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1946)
#endif
#if (EVE_SUPPORT_CHIPID >= EVE_FT810)
// error : inserted by coan: "#define EVE_SUPPORT_PNG" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1949)
// error : inserted by coan: "#define EVE_SUPPORT_VIDEO" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1950)
// error : inserted by coan: "#define EVE_SUPPORT_CMDB" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1951)
// error : inserted by coan: "#define EVE_SUPPORT_MEDIAFIFO" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1952)
#if !((EVE_SUPPORT_CHIPID >= EVE_BT880) && (EVE_SUPPORT_CHIPID <= EVE_BT883))
// error : inserted by coan: "#define EVE_SUPPORT_LARGEFONT" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1954)
#endif
#endif
#if (EVE_SUPPORT_CHIPID >= EVE_BT820)
// error : inserted by coan: "#define EVE_SUPPORT_CAPACITIVE" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1959)
#define EVE_SUPPORT_RESISTIVE
#elif ((EVE_SUPPORT_CHIPID & 0x01) == 0x01)
// error : inserted by coan: "#define EVE_SUPPORT_CAPACITIVE" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1962)
#else
#define EVE_SUPPORT_RESISTIVE
#endif

/** Default extensions for default patch loaded by EVE_Util */
#if (EVE_SUPPORT_CHIPID >= EVE_BT820)
// error : inserted by coan: "#define EVE_COCMD_PATCH_BASE 1" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1971)
// error : inserted by coan: "#define EVE_COCMD_PATCH_PLOTGRAPH 1" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1974)
// error : inserted by coan: "#define EVE_COCMD_PATCH_QUERY 0" contradicts -U or --implicit at C:\Users\hongkae.looi\Desktop\Test1\FT_Eve_Hal\EVE_Config.h(1977)
#endif

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/** Other options */

#define EVE_DL_OPTIMIZE 1 /* Keep cache of displaylist values that don't often change but are generally set by every widget to reduce display list size */
#define EVE_DL_CACHE_SCISSOR 1 /* Keep cache of current scissor */
#define EVE_DL_END_PRIMITIVE 0 /* Whether the END command is sent */
#if (EVE_SUPPORT_CHIPID >= EVE_BT820)
/* Extended state stack to account for recursive render target switching convenience tricks */
#define EVE_DL_STATE_STACK_SIZE 16
#define EVE_DL_STATE_STACK_MASK 15
#else
#define EVE_DL_STATE_STACK_SIZE 4
#define EVE_DL_STATE_STACK_MASK 3
#endif

#define EVE_CMD_CACHE_RENDER_TARGET 1 /* Keep cache of current rendertarget */
#define EVE_CMD_HOOKS 0 /* Allow adding a callback hook into EVE_CoCmd calls using CoCmdHook in EVE_HalContext */
#define EVE_CMD_TRAP_FAULT 0 /* Explicit wait after every coprocessor commend and debug break on error */


/***********************************************************************
 ***********************************************************************
 **********************************************************************/


#define eve_progmem
#define eve_progmem_const const

typedef eve_progmem int8_t eve_prog_int8_t;
typedef eve_progmem uint8_t eve_prog_uint8_t;
typedef eve_progmem uint16_t eve_prog_uint16_t;

#ifndef EVE_TCHAR_DEFINED
#define EVE_TCHAR_DEFINED
#ifdef _WIN32
typedef wchar_t eve_tchar_t;
#else
typedef char eve_tchar_t;
#endif
#endif

#ifndef _MSC_VER
/* strcpy_s is not available in GCC */
#define strcpy_s(dst, sz, src) strcpy(dst, src)
#endif

#ifdef _MSC_VER
#define inline __inline
#endif

#if !defined(NDEBUG) && !defined(_DEBUG)
#define _DEBUG 1
#endif

#if defined(__GNUC__)
#define DO_PRAGMA_(x) _Pragma(#x)
#define eve_pragma_warning(msg) DO_PRAGMA_("GCC warning \"" msg "\"")
#elif defined(_MSC_VER)
#define eve_pragma_warning(msg) __pragma(message(__FILE__ "(" EVE_CONFIG_STR(__LINE__) "): warning EVE_Hal: " msg))
#else
#define eve_pragma_warning(msg)
#endif

#if defined(__GNUC__)
#define eve_pragma_error(msg) _Pragma("GCC error \"" msg "\"")
#elif defined(_MSC_VER)
#define eve_pragma_error(msg) __pragma(message(__FILE__ "(" EVE_CONFIG_STR(__LINE__) "): error EVE_Hal: " msg))
#else
#define eve_pragma_error(msg)
#endif



/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/* Set implementation options */

/* Disable unsupported options */

/* Enable FatFS by default on supported platforms when CMake hasn't set it */


#ifndef EVE_ENABLE_FATFS
#define EVE_ENABLE_FATFS 0
#endif

/* Enable host filesystem (LoadFile) support by default. Independent of FATFS:
   FATFS may be linked in for LVGL while LoadFile is off. */
#ifndef EVE_ENABLE_HOSTFS
#define EVE_ENABLE_HOSTFS 1
#endif

/* Remove unsupported options */

/***********************************************************************
 ***********************************************************************
 **********************************************************************/

/** Configuration sanity checks */

#endif /* EVE_CONFIG__H */

/* end of file */
