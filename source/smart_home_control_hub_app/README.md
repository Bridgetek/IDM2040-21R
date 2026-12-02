# Overview

**Smart home control hub app** is a C source export for **EVE Screen Designer (ESD) 5.5**, targeting the IDM2040-21R platform.

# Folder introduction

The current `smart_home_control_hub_app` export contains the following folders and files:

| Folder or file | Purpose |
| --- | --- |
| [SmartHomeControlHub/](SmartHomeControlHub/) | Application startup, screens, custom behavior, themes, generated UI code, and bitmap descriptors/payloads. |
| [Esd_Core/](Esd_Core/) | ESD runtime, update/render scheduling, resource loading, and graphics memory management. |
| [EVE_Extras/](EVE_Extras/) | GPU memory allocators, LittleFS integration, and resource probe/query helpers. |
| [FT_Esd_Framework/](FT_Esd_Framework/) | Widget lifecycle, layouts, themes, touch handling, and rendering helpers. |
| [FT_Esd_Widgets/](FT_Esd_Widgets/) | Reusable UI widget implementations and their generated code. |
| [FT_Eve_Hal/](FT_Eve_Hal/) | EVE commands and configuration, HAL backends, and RP2040 board/SPI support. |
| [ThirdPartyLib/](ThirdPartyLib/) | FatFs R0.14a, the Pico SD-over-SPI driver, filesystem support, and RTC/debug utilities. |
| [Data/](Data/) | Exported UI bitmap `.bin` payloads. |
| [sample_binary/](sample_binary/) | Reference application firmware: `SmartHomeControlHub.uf2`. |
| [docs/](docs/) | Developer guides for architecture, target configuration, assets, changes, troubleshooting, and validation. |
| [CMakeLists.txt](CMakeLists.txt) | RP2040 executable source list, target definitions, and linked Pico SDK libraries. |
| [pico_sdk_import.cmake](pico_sdk_import.cmake) | Locates and imports the Raspberry Pi Pico SDK. |
| [pico_build.cmd](pico_build.cmd) | Windows CMake/NMake build helper with optional asset conversion. |
| [README.md](README.md) | Project overview, folder map, build/programming instructions, and hardware notes. |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Development, review, and re-export procedures. |
| [AGENTS.md](AGENTS.md) | Project instructions and task-specific guidance for coding agents. |
| [CLAUDE.md](CLAUDE.md) | Claude Code entry point that imports `AGENTS.md`. |

# Usage

Use **ESD 5.5** when modifying or re-exporting the original GUI design. This folder contains the exported C sources, rather than the original ESD design project.

### Build with Visual Studio

Use **Visual Studio Community 2022** with the **Desktop development with C++** workload. Visual Studio supplies the developer command prompt and NMake; the RP2040 firmware is compiled with GNU Arm Embedded GCC.

The following versions and paths match the ESD 5.5 Pico environment shown in the configuration dialog and the installed tools:

| Tool | Version |
| --- | --- |
| Raspberry Pi Pico SDK | 2.0.0 |
| GNU Arm Embedded Toolchain | 10.3-2021.10 |
| CMake | 3.25.0 |
| Python | 3.14.8 in the current installation |
| Picotool | ESD-bundled package 2.3.0 |

Adjust the paths if your tools or source folder are installed elsewhere. The SDK folder must contain `pico_sdk_init.cmake` and its required submodules.

1. Open **Developer Command Prompt for VS 2022** from the Start menu.
2. Set the Pico SDK, Arm compiler, CMake, and Python paths:

```bat
set "PICO_SDK_PATH=C:\pico-sdk-2.0.0\pico-sdk"
set "PICO_TOOLCHAIN_PATH=C:\Program Files (x86)\GNU Arm Embedded Toolchain\10 2021.10\bin"
set "PATH=C:\Program Files\CMake\bin;%PICO_TOOLCHAIN_PATH%;%LOCALAPPDATA%\Python\bin;%PATH%"
```

3. Change to the exported source folder, configure a fresh build directory, and build target `SmartHomeControlHub`:

```bat
cd /d "%USERPROFILE%\Desktop\Source Code\SmartHome\source\smart_home_control_hub_app"

cmake -S . -B build-esd55 -G "NMake Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  "-DPython3_EXECUTABLE=%LOCALAPPDATA%\Python\bin\python.exe" ^
  "-Dpicotool_DIR=%PUBLIC%\Documents\EVE Screen Designer\Picotool"

cmake --build build-esd55 --target SmartHomeControlHub
```

The explicit Python path selects the configured interpreter. `picotool_DIR` points to the ESD-supplied CMake package used to generate the UF2. Use a new build directory when changing the SDK, compiler, or CMake generator.

The generated firmware belongs in `build-esd55\SmartHomeControlHub.uf2`.

**Export packaging note:** The current [CMakeLists.txt](CMakeLists.txt) still copies `SmartHomeControlHub.uf2` from the source folder into source-folder `Bin/`. For this build layout, that final copy can fail after compilation and UF2 generation, or copy an older source-folder UF2. Its source path and destination-directory creation need correcting before a clean build can finish. See the UF2 copy-path section in [Troubleshooting](docs/troubleshooting.md).

### Program board
1. While holding the **BOOTSEL** button(SW1), connect the board to computer via the USB cable, or alternatively, press the **RESET** button(SW2) while holding the **BOOTSEL** button(SW1), then release the **RESET** button(SW2).
2. Release the **BOOTSEL** button(SW1). the board will enter bootloader modeand appear as a removable storage device (RPI-RP2) on computer.
3. Simply drag and drop the generated .uf2 firmware file onto the RPI-RP2 storage device.

# Hardware specific support

This product includes specialized hardware, such as an rotary encoder and button. The support for these product-specific hardware components can be found in the file *FT_Eve_Hal/EVE_IDM2040_21R_RP2040.c*.

### Button
The hardware features a button, offering an alternative method to exit the current page instead of using the touchscreen.

The button is connected as a GPIO in the hardware design, with a rising edge detected as a release and a falling edge as a press. In this project, only the release event is used as input by ESD, so the 'button' parameter is updated only when a release occurs. During the ESD loop, the button status is checked by comparing the current 'button' value with the previous loop cycle’s value to determine if a release happened between the two cycles.

### Rotary encoder
The hardware includes a rotary encoder, which provides an alternative method for turning pages or adjusting settings like light brightness and air conditioning temperature, instead of using the touchscreen.

The encoder operates with two GPIOs, allowing us to determine the direction of rotation based on the signal pattern. When the encoder turns right, GPIO_A goes low before GPIO_B, and the status (B's level << 1 | A's level) follows the sequence 3 → 2 → 0. A turn is detected when both GPIOs go low. Conversely, when the encoder turns left, GPIO_B goes low before GPIO_A, and the status follows the sequence 3 → 1 → 0.
```
A___        _______       
    |______|       |______ 
B_______         ______   
        |_______|      |__
  3   2  [0]  1  3   2  [0]  (B<<1|A)
[0] is the positions where rotary switch detects
==> right, count up
<== left, count down
```

A counter parameter, 'encoder', is introduced similarly to the 'button'. In the ESD loop, the encoder status is read by comparing the current 'encoder' value with the previous cycle’s value to determine if a turn has occurred.

# Rendering in ESD 5.5

This export enables event-driven rendering with the following definitions in [CMakeLists.txt](CMakeLists.txt):

```c
ESD_EVENT_DRIVEN_RENDERING
ESD_RENDER_INTERVAL_MS=0
```

The generated [application startup](SmartHomeControlHub/App__Generated.c) enables this mode. The update loop continues to process inputs, while render requests cause the framework to generate a new display list. Touch activity, page/widget changes, and timer callbacks request redraws. Logo and spinner states can also require rendering.

`ESD_RENDER_INTERVAL_MS=0` disables periodic fallback redraws. Custom code that changes visible state can call `Esd_RequestRender()` to request a frame. The request API is defined in [Esd_Context.h](Esd_Core/Esd_Context.h), and the update/render loop is implemented in [Esd_Context.c](Esd_Core/Esd_Context.c).
