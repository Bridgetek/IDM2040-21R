# Troubleshooting the Pico export

Start with [AGENTS.md](../AGENTS.md). Capture the exact error, command, tool
versions, target configuration, and relevant output before changing code.
Separate export/dependency failures from application behavior.

## CMake cannot find the SDK or compiler

[pico_sdk_import.cmake](../pico_sdk_import.cmake) requires `PICO_SDK_PATH` to
resolve to a directory containing `pico_sdk_init.cmake`. Use the intended local
SDK checkout and its required submodules. Confirm the Arm toolchain and selected
generator are available in the same shell; see [build-and-run.md](build-and-run.md).

The export does not pin SDK/compiler versions. Record compatibility findings
instead of fetching an arbitrary latest version or changing platforms by trial.
Use a fresh build directory when changing SDK, compiler, or generator.

## CMake reports missing sources or linking misses browser functions

CMake lists nonexistent root `SmartHomeControlHub.c` and `SmartHomeControlHub__Generated.c`,
and omits existing `SmartHomeControlHub/Usr_SmartHomeControlHub.c` and
`SmartHomeControlHub/Usr_SmartHomeControlHub__Generated.c`. The actual `main` already exists
in `SmartHomeControlHub/App__Generated.c`. Reconcile the complete source list during
a build-repair task; do not create placeholder entry points.

## `lfs.h` missing, unresolved `lfs_*`, or incompatible LittleFS members

[EVE_LittleFS.h](../EVE_Extras/EVE_LittleFS.h) actively includes `lfs.h`, but this
snapshot supplies no LittleFS headers/sources or CMake dependency. The adapter
uses extensions including `lfs_file_reserved` and `LFS_M_GROW`. Obtain the matching
ESD dependency and wire its include/source/library requirements into the build.
An unrelated stock LittleFS release is not an established replacement.

## Build succeeds until copying `SmartHomeControlHub.uf2`

The post-build command reads from `CMAKE_SOURCE_DIR`, which does not match the
normal UF2 location for an out-of-source build; its `Bin/` destination is also
absent initially. Verify that compilation/linking succeeded, then correct the
packaging path and directory creation as a build change. Check freshness of the
packaged UF2 so an old source-root file is not mistaken for the new firmware.

## `pico_build.cmd` cannot find NMake or configures the wrong folder

The helper expects `vswhere` and a Visual Studio developer environment for
NMake, and invokes CMake in the current working directory. Run at the export
root or use explicit `cmake -S ... -B ...` commands after the documented build
gaps are resolved. Visual Studio's MSVC desktop toolchain is not the RP2040
firmware compiler.

## Asset conversion or automatic flashing fails

Check whether this export has `Data/SmartHomeControlHub__Flash.bin`; the `.cmd`
scripts use `Data/__Flash.bin`. Use the resource inventory and offline
conversion in [assets.md](assets.md) to diagnose packaging without
programming a device.

The bundled converter requires an explicit `--pico` path for initial BOOTSEL
programmer installation and rejects BT820 firmware selections. `pico_flash.cmd`
uses `wmic` and scans `Bin/` for an application; neither an installed `wmic` nor
correct image selection is established here. The Python converter's `--device`
option is not honored. Review the complete flow before a requested deployment.

## Blank display or EVE boot/open failure

Confirm EVE chip `FT800` and its module, power, reset, EVE SPI0 wiring, and
selected display/touch configuration. Default EVE GPIOs are MISO4, MOSI3, SCK2,
CS5, and power-down7. Check the exact error and
[target-configuration.md](target-configuration.md) before changing UI logic.

CMake selects `EVE_SPICHANNEL_QUAD`, but this specialized RP2040 HAL uses
single-channel SPI. Enabling a quad macro alone can make the EVE and host bus
width disagree. A different graphics chip requires a complete supported export
or a deliberate port, not a one-macro fix.

## No USB log output or no assertions in a Debug build

CMake enables USB stdio and disables UART stdio. Check USB enumeration and the
selected serial device. `NDEBUG` is unconditionally defined, suppressing debug
messages and assertions even when a Debug CMake build type is selected. Record
any deliberate diagnostic-build changes and restore the intended configuration.

## Calibration screen, shifted touch, or wrong geometry

`Esd_Open()` calls `Esd_Calibrate()` on startup; persistent calibration storage
is a TODO. Complete calibration before assessing normal UI interaction. Trace
runtime root size and layout before modifying generated 400 x 300 design-local
defaults. Verify panel timings, touch controller, and display edges on hardware.

## Missing flash images or `Failed to mount LittleFS`

Check that the matching EVE flash image was actually provisioned; programming
`SmartHomeControlHub.uf2` alone does not install it. Verify EVE flash status, firmware,
map/data consistency, and the LittleFS dependency. `Esd_AttachFlashFast()` backs
off failed attempts; missing-header, CRC, firmware-mismatch, and full-speed-test
errors have distinct causes in [Esd_Utility.c](../Esd_Core/Esd_Utility.c).
These diagnostics may be suppressed by `NDEBUG`.

Do not format flash or overwrite filesystem structures merely to suppress a
mount failure. Read [assets.md](assets.md) before changing storage contents.

## A file-backed resource is missing or host SD mount fails

The MCU uses FatFs/host SD; the Windows `Data/` folder is not its filesystem.
Verify the requested filename on the card, supported filesystem, card power,
SPI1 pins (MISO12, MOSI11, SCK10, CS13), and active-low card detect on GP28.
Capture the FatFs error; do not confuse host SD with BT820-native EVE SD support.

## UI change disappears after re-export

Trace ownership with [generated-code.md](generated-code.md). Apply the durable
change in the original ESD design/library, export into a separate directory,
and review the diff. Preserve any intentional export-only patch and its reason
until an upstream change replaces it.

Report confirmed causes, changes, checks, and remaining gaps using
[validation.md](validation.md); a successful compile does not prove target
display, touch, or storage behavior.
