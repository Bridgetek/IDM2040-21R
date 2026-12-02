# Validation and evidence

Use [AGENTS.md](../AGENTS.md) and validate in proportion to the change. This
export has existing build blockers; distinguish them from regressions. The
initial documentation work establishes source facts, not firmware readiness.

## Documentation and instruction changes

- Check local Markdown links and referenced file paths. Mark absent prerequisites
  and example/output paths explicitly instead of linking to nonexistent files.
- Check names, commands, macros, generated banners, and source ownership against
  the current export. 
- Verify `CLAUDE.md` contains its active import and Copilot's summary agrees with
  the root guide. Use the [fresh-session check](agent-setup.md) when the relevant
  agent is available; static file checks do not establish actual loading.
- Review fenced commands for working directory, placeholders, output paths,
  and side effects. Do not run deployment commands to validate documentation.

No firmware compilation is needed for a documentation-only change. Report
which documentation checks ran without claiming compiler or hardware results.

## Application and custom C changes

1. Check declarations, callback signatures, generated bindings, and source-list
   inclusion, especially both `Usr_SmartHomeControlHub` C files.
2. Follow [build and run](build-and-run.md): first resolve the missing listed
   files, compatible LittleFS integration, and output-path issue within the
   authorized task. Do not create stubs to hide missing application behavior.
3. Configure and compile target `SmartHomeControlHub` with the selected Pico SDK,
   compiler, generator, and build type. Record versions and effective defines.
4. Resolve new errors/warnings and check memory/output-size diagnostics. Verify
   that any UF2 being used came from that build, not an older root/Bin artifact.
5. Exercise affected behavior on the intended device when runtime validation
   is in scope and available. Otherwise state that it was not hardware-tested.

`NDEBUG` is defined unconditionally in this export's CMake. Selecting a Debug
build alone does not prove assertions are active. When a change depends on
assertions or optimization, verify actual compile options before comparison.

## Shared libraries, target, or storage changes

| Change | Additional evidence |
| --- | --- |
| HAL, SPI, pins, reset | Trace effective macros and transport; confirm actual board wiring and startup on hardware |
| EVE generation or display | Check command/format support, timing, resolution, orientation, touch, and matching resource output |
| Lifecycle, widget, rendering | Exercise activation, update/render, repeated page/preview opening and closing, and resource cleanup |
| LittleFS, FatFs, asset metadata | Check backend support, payload/metadata pairing, mount/enumeration/load results, missing-file/error behavior |
| Flash programming | Record exact programmer, chip, image, device selection, and post-program verification |
| SDK/toolchain | Clean configure/build, linked library compatibility, artifact freshness, and boot on the intended RP2040 |

Build additional affected targets when their source/configuration is available;
do not invent a multi-platform test suite for this single exported target.
Only claim EVE flash persistence, display operation, touch, or SD behavior after
observing it on the relevant hardware.

## Regeneration check

Export to a fresh folder and compare file lists, generated code, macros, library
versions, and asset artifacts. Confirm custom C and build integration survived,
restore the guide set, then build the new snapshot. See
[CONTRIBUTING.md](../CONTRIBUTING.md). An export-only patch remains temporary
until incorporated into the authoritative design/export process.

## Completion report

State the behavior/files changed, generated or shared files affected, commands
and results, build configuration/tool versions when applicable, and hardware
used or `not run`. Include missing prerequisites, existing failures, and
re-export persistence. Use precise descriptions such as `Markdown links checked`,
`CMake configure failed on a missing source`, or `SmartHomeControlHub compiled`.
Do not invent successful commands, warning counts, or device tests.
