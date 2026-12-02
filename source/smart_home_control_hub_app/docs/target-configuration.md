# Device, display, and platform configuration

Start with [AGENTS.md](../AGENTS.md). Use this guide for target changes, pin
assignments, display/touch diagnosis, or new EVE features. Preserve the current
target unless the task calls for changing it.

## Establish the effective target

Read [CMakeLists.txt](../CMakeLists.txt),
[EVE_Config.h](../FT_Eve_Hal/EVE_Config.h), and the implementation together:

| Concern | CMake selection | Exported implementation evidence |
| --- | --- | --- |
| Module | `EVE_GRAPHICS_IDM2040_21R` | `FT800_ENABLE`, `EVE_SUPPORT_CHIPID EVE_FT800`, `EVE_SUPPORT_GEN EVE1` |
| Display | `EVE_DISPLAY_WQVGA_SQ` | `DISPLAY_RESOLUTION_WQVGA_SQ`, 480x480 |
| Touch | `EVE_TOUCH_FOCAL` | Startup calls `Esd_Calibrate()`; inspect the exported touch configuration |
| Host | `EVE_PLATFORM_RP2040` | `RP2040_PLATFORM`, `EMBEDDED_PLATFORM`, `EVE_HOST EVE_HOST_EMBEDDED` |
| SPI | `EVE_SPICHANNEL_QUAD` | `ENABLE_SPI_SINGLE`, RP2040 `setSPI()` uses `EVE_SPI_SINGLE_CHANNEL` |
| EVE flash | No explicit flash selection | None found in exported `EVE_Config.h` |
| Storage | No explicit project selection | Inspect exported LittleFS and SD/FatFs sources |
| Frame rate | No explicit project selection | Check feature handling before altering display timing |

This is a specialized export. Fixed definitions and removed branches mean that
changing a CMake macro cannot restore general multi-platform support. Other HAL
filenames and BT815/BT820 blob directories do not prove those targets are usable.

## SPI mismatch and pins

[EVE_HalImpl_RP2040.c](../FT_Eve_Hal/EVE_HalImpl_RP2040.c) initializes hardware
SPI at 25 MHz in `setSPI()` and forces `EVE_SPI_SINGLE_CHANNEL` with one dummy
byte. [EVE_Util.c](../FT_Eve_Hal/EVE_Util.c) also defaults bootup to single-channel.
Compare the exported CMake `EVE_SPICHANNEL_*` selection with the specialized
`EVE_Config.h` and the RP2040 HAL. A selected quad label alone does not prove
quad transport. Do not add `ENABLE_SPI_QUAD` by guesswork:
`EVE_Hal_setSPI()` can change EVE's bus width while the host remains single-channel.

Defaults are in [EVE_Platform_RP2040.h](../FT_Eve_Hal/EVE_Platform_RP2040.h);
HAL initialization parameters can override them. These are GPIO numbers, not
physical header-pin positions:

| Signal | Default EVE connection (SPI0) | Host SD connection (SPI1) |
| --- | --- | --- |
| MISO | GP4 | GP12 |
| MOSI | GP3 | GP11 |
| SCK | GP2 | GP10 |
| CS | GP5, active low | GP13 |
| Power-down | GP7 | N/A |
| Card detect | N/A | GP28, active low |

`EVE_DEFAULT_SPI0_ONLY` is enabled. GP6 is an interrupt default, but this RP2040
HAL observes EVE status by register polling; the constant does not establish an
implemented interrupt handler. GP14/GP15 IO2/IO3 definitions do not implement quad
SPI. [hw_config.c](../ThirdPartyLib/sd_driver/hw_config.c) configures the SD bus at
5 MHz and volume `0:`. Its optional second card is guarded by `N_SD_CARDS > 1`;
the exported CMake does not enable that option.

Confirm board wiring before changing any pin. Check shared peripheral ownership,
card-detect polarity, power-down sequencing, USB usage, and the board's supported
flash layout. `PICO_BOARD` is separate from ESD graphics/display selection and is
not pinned by this export.

## Display, touch, and layout

Inspect [EVE_Util.h](../FT_Eve_Hal/EVE_Util.h) and its implementation for the
selected display configuration. Equal pixel dimensions do not establish equal
timing or electrical requirements. Obtain the exact module/panel specification
before changing timings or the touch-controller selection.

[App__Generated.c](../SmartHomeControlHub/App__Generated.c) assigns root global size
from `Esd_GetHost()->Width` and `Height`, while keeping 400 x 300 design-local
defaults. Trace the layout/runtime rectangle before changing geometry; replacing
every local size with 480x480 would alter layout behavior.

[Esd_Context.c](../Esd_Core/Esd_Context.c) calls `Esd_Calibrate()` at startup and
has a TODO for persistent calibration storage. Verify edges, clipping, touch
alignment, and startup calibration on the chosen physical display.

## Feature and retargeting procedure

1. Record module/chip, panel, touch controller, RP2040 board, wiring, SPI mode,
   EVE flash part, storage backends, SDK, and compiler.
2. Check feature guards and APIs in [EVE_GpuDefs.h](../FT_Eve_Hal/EVE_GpuDefs.h),
   [EVE_CoCmd.h](../FT_Eve_Hal/EVE_CoCmd.h), and their implementations. Pico
   host SD is distinct from EVE chips' native SD features.
3. Prefer a fresh export of the supported combination from the matching ESD
   project/version. Compare application, runtime, HAL, dependencies, assets, and
   build configuration as one set.
4. For a requested manual port, first identify missing implementations and
   dependencies. Keep transport/pin work in the HAL; preserve application APIs.
5. Consult the matching Bridgetek programming guide when source evidence is
   insufficient; record the revision and section. Do not invent command values.
6. Build, then validate display, touch, SD access, flash resources, and startup on
   that hardware. Label compile-only or emulator evidence accurately.

Use [build-and-run.md](build-and-run.md), [assets.md](assets.md), and
[validation.md](validation.md) for dependencies, deployment, and handoff.
