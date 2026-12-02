# Export architecture

Start with [AGENTS.md](../AGENTS.md). This directory is a Pico CMake export of
the ESD application `SmartHomeControlHub`. It contains an application snapshot, ESD
runtime, widgets, HAL, storage support, and exported asset data. The editable
ESD design project and Pico SDK are not included.

## Directory map

| Path | Responsibility | Ownership |
| --- | --- | --- |
| `SmartHomeControlHub/` | Application, page/widget declarations, custom behavior, theme, asset descriptors | Mixed; inspect the banner of each file |
| `CMakeLists.txt`, `pico_sdk_import.cmake` | Pico source manifest, target definitions, SDK integration | Export/build configuration |
| `pico_build.cmd`, `pico_flash.cmd`, `uf2conv*.py` | Windows build and deployment helpers | Review paths and side effects before use |
| `Data/` | Exported resource images, maps, and related data | Generated artifacts |
| Chip-named firmware directories | Generation-specific EVE flash firmware | Inspect the supplied assets; select for chip `FT800` |
| `Esd_Core/` | Runtime context, frame rendering, resource loading, allocation | Shared runtime |
| `FT_Esd_Framework/` | Widget lifecycle, layout, touch, themes | Shared framework, with generated portions |
| `FT_Esd_Widgets/` | Reusable widget implementations | Shared library, with generated portions |
| `FT_Eve_Hal/` | EVE commands, chip configuration, transport and board support | HAL/vendor layer |
| `EVE_Extras/` | LittleFS, GPU allocation, resource probing/querying | Shared support library |
| `ThirdPartyLib/` | FAT filesystem, SD driver and support code | Third-party/platform code |

## Startup and frame loop

The existing entry point is [App__Generated.c](../SmartHomeControlHub/App__Generated.c):

1. `main()` calls `Esd_Initialize()` and `Esd_Defaults(&ep)`.
2. `ep.UserContext` points to the static `App`; Start, Update, Render, Idle,
   and End callbacks are registered in `Esd_Parameters`.
3. `Esd_Open()` opens the configured EVE runtime. Failure returns `EXIT_FAILURE`.
4. `Esd_Loop()` starts the runtime and application. `App__Start()` initializes
   the application, then calls `App_Start()` and starts its screen.
5. The runtime repeats `Esd_Update()`, `Esd_Render()`, and `Esd_WaitSwap()`;
   it manages idle callbacks, touch processing, deferred frees and frame state.
6. On loop exit, runtime/application stop callbacks run; `main()` calls
   `Esd_Close()` and `Esd_Release()`.

Read [Esd_Context.c](../Esd_Core/Esd_Context.c) for the actual scheduling.
The `dataPath` local in generated `main()` does not change the working
directory. Desktop flash-file branches are conditional; they do not establish
a Pico filesystem or upload assets. See [assets.md](assets.md).

## Application structure

- `App` embeds `AppScreen` and selects `DefaultTheme` at Start and Render.
- `AppScreen` embeds a switch layout and `Usr_SmartHomeControlHub`. It allocates
  `Usr_AssetPreview` on demand when the browser emits `PreviewPushed`.
- `Usr_SmartHomeControlHub.c` lists storage and creates `Usr_AssetRow` objects in the
  asset table. A resource and its `.esdm` metadata are paired into one row.
- A selected filename is copied into browser-owned memory. The preview reads
  filename and storage through generated property callbacks to `AppScreen`.
- `Usr_AssetPreview.c` uses `Esd_ResourceVariant_SetFile()` to read metadata;
  bitmap resources activate the image viewer. Closing the preview detaches,
  ends, and defers freeing the allocated widget.
- Refresh and load requests use a two-update sequence: show a spinner, then
  perform the storage work. This does not make the storage calls asynchronous.

The browser supports LittleFS in EVE flash (`ESD_RESOURCE_FLASH`), host files
(`ESD_RESOURCE_FILE`), and a guarded BT820 EVE SD path (`ESD_RESOURCE_SD`).
On Pico, host files use the configured host SD/FAT support. The guarded EVE SD
path is available only when chip `FT800` supports its commands.

## Target and export boundaries

`CMakeLists.txt` selects RP2040, IDM2040, WVGA, focal touch, LittleFS flash,
adaptive framerate, and quad SPI. The specialized HAL headers also determine
effective support; see [target-configuration.md](target-configuration.md).
There are known source-manifest and specialized-header issues in this snapshot;
see [build-and-run.md](build-and-run.md) before claiming it builds.

Use [generated-code.md](generated-code.md) to distinguish the generated UI and
headers from custom C. Application changes belong in the application layer;
transport changes belong in the HAL. Prefer the existing framework interfaces
described in [coding-practices.md](coding-practices.md). A design change is
durable only when maintained in the authoritative ESD source and re-exported;
follow [change-workflows.md](change-workflows.md).
