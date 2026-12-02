# Assets, storage, and flash

Start with [AGENTS.md](../AGENTS.md). Read this guide for image/font changes,
resource browsing, SD access, or flash provisioning. Keep converted data,
metadata, and the flash image from the same export together.

## Current exported resources

No EVE flash image was found in this export's `Data/` directory.
No flash map was found. Check the actual export before assigning flash offsets.

Preserve flash firmware, filesystem structures, and asset placement produced by ESD. The map alone does not identify a resource's runtime storage type.

Other files in `Data/`:

| File | Byte length |
| --- | ---: |
| `CeilingLigehtCase2.bin` | 1838 |
| `CeilingLightWire1.bin` | 83 |
| `CelingLight1.bin` | 872 |
| `Curtain_adjust.bin` | 1149 |
| `Curtain_hand_pull.bin` | 716 |
| `FloorHeatOff.bin` | 808 |
| `FloorHeatOn.bin` | 893 |
| `Lamp.bin` | 8864 |
| `LampBase.bin` | 744 |
| `LampChasis1.bin` | 213 |
| `LampChasis2.bin` | 205 |
| `LampNeck.bin` | 289 |
| `LampTop.bin` | 77 |
| `LightCase.bin` | 356 |
| `LightOn.bin` | 382 |
| `alarm_clock4.bin` | 3616 |
| `back_white_icon.bin` | 151 |
| `close_curtain.bin` | 404 |
| `curtain3.bin` | 3490 |
| `curtain_close1.bin` | 1680 |
| `curtain_open1.bin` | 1888 |
| `curtain_open_home5.bin` | 454 |
| `fan4.bin` | 1031 |
| `fan_icon.bin` | 374 |
| `fan_white_icon.bin` | 115 |
| `floor_heating2.bin` | 582 |
| `floor_heating3.bin` | 681 |
| `funtion_icon.bin` | 642 |
| `heat_icon.bin` | 266 |
| `heat_white_icon.bin` | 86 |
| `humid_icon.bin` | 268 |
| `left_curtain.bin` | 931 |
| `light_case_40.bin` | 152 |
| `light_case_level1.bin` | 364 |
| `light_on_38.bin` | 181 |
| `light_page_on.bin` | 309 |
| `linkable.bin` | 424 |
| `livingroom_light_case.bin` | 722 |
| `open_curtain.bin` | 379 |
| `power.bin` | 415 |
| `power_circle_64.bin` | 721 |
| `power_white_icon.bin` | 426 |
| `return_circle_64.bin` | 641 |
| `right_curtain.bin` | 977 |
| `setting.bin` | 832 |
| `snow_icon.bin` | 393 |
| `snow_white_icon.bin` | 110 |
| `window4.bin` | 406 |

Check generated resource descriptors for `ESD_RESOURCE_DIRECTFLASH`, `ESD_RESOURCE_FLASH`, `ESD_RESOURCE_FILE`, or `ESD_RESOURCE_PROGMEM`, plus each `.File` path, format, dimensions, and size. A file in `Data/` is not necessarily the runtime source for a `PROGMEM` resource.

## Runtime storage paths

[Esd_ResourceInfo.c](../Esd_Core/Esd_ResourceInfo.c) and
[EVE_LittleFS.c](../EVE_Extras/EVE_LittleFS.c) handle resource lookup and attached
EVE flash. The adapter mounts LittleFS and queries filenames/metadata; preserve
generated filenames as well as binary placement. Its required LittleFS variant
is absent from this snapshot; see [build-and-run.md](build-and-run.md).

[Usr_SmartHomeControlHub.c](../SmartHomeControlHub/Usr_SmartHomeControlHub.c) lists LittleFS, host
files, and supported EVE SD resources. It associates `.esdm` metadata sidecars
with files for browsing/preview. Check chip `FT800`'s native SD support;
UI/backend code alone does not establish that the feature is available.

The RP2040 host filesystem uses [EVE_LoadFile_FATFS.c](../FT_Eve_Hal/EVE_LoadFile_FATFS.c)
and the SPI SD driver. Provision file-backed resources at the paths named by
their generated `.File` descriptors. An unprefixed name normally resolves at the
card root. Keeping a file in the Windows `Data/` folder does not make it
available to the running MCU. See [target-configuration.md](target-configuration.md)
for host SD wiring.

Startup calls `Esd_Calibrate()`. The frame/update paths call
`Esd_AttachFlashFast()` to attach flash and enter full-speed mode; that operation
does not upload the PC's image. The `ESD_FLASH_FILES` desktop upload path is not
enabled by this CMake configuration. Do not enable it to substitute for proper
Pico provisioning.

## Offline asset UF2 conversion

When the resource inventory lists an EVE flash image, this converts it
without flashing hardware. Run from the export root with Python 3 available;
`Bin/` is created only as a local output directory:

```powershell
New-Item -ItemType Directory -Path .\Bin -Force | Out-Null
$eveChip = 'FT800' # Confirm this chip is supported by the converter
$firmwareBlob = Join-Path $eveChip 'unified.blob'
python .\uf2conv4eve.py --convert `
  --input .\Data\SmartHomeControlHub__Flash.bin `
  --firmware $eveChip $firmwareBlob `
  --output .\Bin\SmartHomeControlHub__Flash.uf2
if ($LASTEXITCODE -ne 0) { throw 'Asset UF2 conversion failed' }
```

The `--convert` option is essential for offline use; `--output` alone does not
disable device deployment. This command is source-checked guidance, not a claim
that conversion or deployment was performed during documentation preparation.

## Provisioning during a deployment task

RP2040 application firmware and EVE external-flash assets are separate images.
Identify both plus the intended board before programming. The bundled
[uf2conv4eve.py](../uf2conv4eve.py) can first install an EVE flash-programmer UF2
on an `RPI-RP2` BOOTSEL volume, then transfer assets through its EVE volume;
application firmware must subsequently be restored/deployed to the RP2040.

The current helper scripts need repair before being treated as automation:

- The `.cmd` files use `Data/__Flash.bin`, not the actual exported filename.
- `uf2conv4eve.py` requires an explicit `--pico` helper path when starting from
  BOOTSEL; it has no default. Both `eve_flash_pico.uf2` and
  `eve_flash_pico_pd100.uf2` exist, but their board compatibility must be verified.
- Its firmware parser supports EVE3/EVE4 chip IDs; verify the selected chip in
  the parser before conversion. It does not support BT820.
- `--device` is parsed but not applied, and the script loops over detected
  devices. Its repeated `rpi_drives` condition also makes an already-EVE-only
  connection an unreliable starting state. Do not assume device isolation.

`--keep` preserves existing EVE flash firmware only when flash reports `FULL`
and the input is a binary; it does not preserve existing application asset data.
Keep a recoverable copy of the intended images and verify the programmed result
on the target. No device write is implied by a normal build or documentation task.

## Adding or replacing resources

1. Locate the original image/font/animation and ESD resource entry.
2. Record chip, format, dimensions, storage backend, and conversion settings.
3. Regenerate matching metadata, binary data, map, and filesystem content with
   the matching ESD/resource tools. Do not hand-edit generated `.bin`/`.map` data.
4. Review sizes and placement using this runtime's `Esd_BitmapInfo`,
   `Esd_FontInfo`, and `Esd_ResourceInfo` APIs; preserve allocator ownership.
5. Build and validate loading, browsing, preview, and rendering on the target.

If originals or conversion settings are missing, record the gap instead of
claiming reproducibility. Use [troubleshooting.md](troubleshooting.md) for failures
and [validation.md](validation.md) for the handoff.
