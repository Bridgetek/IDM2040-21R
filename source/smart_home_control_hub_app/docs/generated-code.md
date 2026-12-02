# Generated-code ownership

Start with [AGENTS.md](../AGENTS.md). This policy protects the relationship
between the exported C snapshot and the ESD source that produces it. Reading,
tracing, and diagnosing generated code are normal parts of working here.

## Identify ownership before editing

Treat a file as generated when its banner says `This file is automatically
generated` or `DO NOT MODIFY BY HAND`, its name ends with `__Generated.c`, or
it is an exported resource image/map or asset conversion output. A missing
`__Generated` suffix does not establish that a file is hand-maintained.

| Examples in this export | Classification |
| --- | --- |
| `SmartHomeControlHub/App__Generated.c`, `AppScreen__Generated.c`, `Usr_*__Generated.c` | Generated entry point, hierarchy, bindings and lifecycle glue |
| `SmartHomeControlHub/App.h`, `AppScreen.h`, `Usr_SmartHomeControlHub.h`, `Usr_AssetPreview.h`, `Usr_AssetRow.h` | Generated declarations and structure layout |
| `SmartHomeControlHub/Usr_SmartHomeControlHub.c`, `Usr_AssetPreview.c`, `Usr_AssetRow.c` | Custom C implementation copied into this export |
| `SmartHomeControlHub/DefaultTheme.c`, asset `.c`/`.h`, flash headers and generated `*_progmem.h` files | Generated theme/resource descriptors and data |
| Framework/widget headers and sources | Mixed generated and library-owned files; inspect each banner |
| `CMakeLists.txt`, SDK/build/flash helpers | Exported build/deployment configuration; not application logic |

The custom C implementations use `ESD_METHOD` and `ESD_FUNCTION` metadata;
their generated headers and generated callers are separate ownership areas.
For example, editing `Usr_SmartHomeControlHub_Update_Signal()` differs from adding a
member to the generated `Usr_SmartHomeControlHub` structure. Do not add a second
definition of a generated Start, Update, End, or initializer function.

## Durable design changes

UI hierarchy, widget properties, bindings, declarations, and generated signal
wiring should be changed in the original ESD project, then exported again:

1. Identify the corresponding page/widget/logic in the matching ESD version.
2. Make the design change and export to a separate directory.
3. Compare application code, generated headers, target definitions, resources,
   shared libraries, and build manifest against the existing snapshot.
4. Carry forward intentional custom modules and build integration.
5. Build the Pico configuration and validate the affected hardware behavior.

This workspace has no editable ESD project/page/widget design files. Continue
diagnosis or independent custom-C work when possible, and state which design
source is needed for a durable generated change. Do not invent that source
or present a manually patched export as a verified re-exportable project.

## Export-only patches

Default to preserving generated files. When an export-only correction or
experiment is within the user's authorized scope, including earlier
authorization, keep it small and identify every changed generated file. Explain
that a fresh export can overwrite the patch, record the equivalent ESD-side
change or required follow-up, and validate the affected configuration. Do not
request the same permission again. Clarify design versus export-only ownership
only when that unresolved choice materially changes the requested deliverable;
continue other authorized work in parallel.

Do not remove generation banners, change generated files to conceal a build
failure, or broadly reformat generator output. Label any such correction
`export-only generated-code patch` in the handoff and preserve a reviewable diff.

## Custom application C and build integration

The existing three `Usr_*.c` files are the nearest application customization
points. Use them for relevant behavior, or add a narrow project-prefixed module
when a separate responsibility warrants it. Use a distinct hand-maintained
header for new public APIs rather than extending a generated header by hand.

`CMakeLists.txt` lists sources explicitly: adding a file to a directory does
not compile it. Integrate the intended module and verify that required existing
custom and generated companion sources are included; do not glob all C files
as a shortcut. See [build-and-run.md](build-and-run.md) for current discrepancies.

Even custom C in this directory is an exported copy. Preserve changes in the
original ESD project's custom source or a documented external module. Until
the original project is available, record the synchronization step and do not
claim the next export will retain local changes automatically.

## Shared code and regeneration

An unmarked framework/HAL file is not an application customization point.
Establish a shared-library defect, reuse a supported API first, preserve chip
and platform branches, and record the upstream ESD/library source that must
receive the fix. Export specialization may remove other platform branches;
changing target defines alone cannot restore missing code.

Follow [change-workflows.md](change-workflows.md),
[coding-practices.md](coding-practices.md), and [validation.md](validation.md).
