# Change workflows

Start with [AGENTS.md](../AGENTS.md), then classify ownership using
[generated-code.md](generated-code.md). A review or diagnosis should produce
evidence and proposed fixes; implement when the task includes a change.
Complete independent work even when a design source or hardware is unavailable.

## Custom application behavior

Examples: browser filtering, filename handling, metadata pairing, refresh
logic, and resource-preview behavior in the existing custom `Usr_*.c` files.

1. Trace the generated caller, generated structure, and custom implementation.
   Establish callback owner types and the lifetime of the data being changed.
2. Reuse current APIs for resources, storage, allocation and widget lifecycle;
   read [coding-practices.md](coding-practices.md) before adding a substitute.
3. Keep application behavior under `SmartHomeControlHub/`. Preserve existing
   `ESD_METHOD`/`ESD_FUNCTION` declarations and signatures.
4. If a new module is needed, use a project-prefixed name and narrow interface;
   add its source to `CMakeLists.txt` as part of build integration.
5. Confirm how the custom file is maintained in the original ESD project. If
   unavailable, record that the local export change still needs synchronization.
6. Build and exercise the relevant workflow: refresh, select storage, preview,
   close, and repeat. Include missing metadata and allocation/error paths when
   the change affects them. See [validation.md](validation.md).

## UI layout, declarations, bindings or page lifecycle

Examples: adding a button, changing a generated label property, adding a
structure member, or changing preview creation/close wiring.

1. Inspect generated C to map the behavior to the ESD page/widget/logic.
2. Obtain the original ESD design source for a durable change.
3. Edit the design in the matching ESD version and export to a separate folder.
4. Review generated C/headers, custom C, assets, target configuration and build
   manifest together. Preserve this guidance directory during integration.
5. Build the Pico target and validate layout, touch and widget lifetime.

When the design source is absent, report the proposed ESD change and continue
available work. Follow the export-only procedure in
[generated-code.md](generated-code.md) if that is the requested deliverable.

## Reusable widget

Use the installed ESD version's supported custom-widget template and metadata
format. Maintain the widget design and custom C together; verify that ESD can
load, instantiate and regenerate it. Reuse existing widgets/layouts when they
already provide the behavior. Exported generated C alone does not establish a
reusable design-time component.

## Build or target correction

1. Read [build-and-run.md](build-and-run.md) and verify the current source
   manifest, actual entry point, SDK/toolchain and output paths.
2. Keep configuration changes scoped to the diagnosed build issue. Do not
   create empty missing-source placeholders to force configuration to succeed.
3. Verify the full board/graphics/display/touch/platform/SPI combination using
   [target-configuration.md](target-configuration.md), including specialized
   HAL headers and the RP2040 implementation.
4. Configure and build in an isolated directory after any required manifest
   repair. Distinguish configure, compile, link and UF2 packaging results.
5. Review the final diff and record the upstream exporter/template correction
   needed to make a build fix survive regeneration.

A Pico SDK board selection and an EVE graphics-module selection are separate
settings. For a different chip/platform, prefer a matching complete ESD export;
do not assume the other transport filenames contain usable implementations.

## Shared runtime or HAL correction

1. Reproduce the defect outside application-specific generated wiring.
2. Find its owning layer in [architecture.md](architecture.md).
3. Search current helpers and generation/platform conditions before editing.
4. Check memory, command, format and storage support for chip `FT800`.
   Keep platform transport changes within the HAL.
5. Validate the Pico target and other affected configurations when their
   complete sources/toolchains are available; clearly report those not tested.
6. Record the upstream library/ESD change that must accompany the export fix.

## Assets and troubleshooting

For resource changes, follow [assets.md](assets.md): filenames, metadata,
descriptors and flash contents must agree. Building application firmware and
writing the EVE asset flash are separate operations; inspect the deployment
helper before running it.

For defects, classify the symptom as configure/build, boot/transport, storage,
rendering, touch, application logic or cleanup. Record target macros and
hardware availability, trace outward from the application, and distinguish
confirmed findings from hypotheses. Consult
[troubleshooting.md](troubleshooting.md) before modifying shared code.
