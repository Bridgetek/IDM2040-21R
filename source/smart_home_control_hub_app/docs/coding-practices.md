# C and ESD coding practices

## Choose the development workflow

Select one workflow for each maintained project and record it in its README
before implementation. Record the application folder, ESD/export version,
target, build configurations, code owners, and the baseline export. `AppName/`
below means the actual application folder substituted by the exporter.

| Workflow | Source of truth | How updates are made |
| --- | --- | --- |
| 1. ESD-only | Original ESD project, custom sources and assets maintained there | Change the ESD source, then re-export; never edit exported project code |
| 2. ESD UI + application logic | Frozen exported UI plus maintained application C modules | Export once; develop, build and debug application logic directly in the export |
| 3. Hybrid | ESD design for generated UI; maintained export for custom logic and recorded integration patches | Export to staging, compare against the previous clean export, merge, then validate |

Use Workflow 1 when all product changes can be maintained in ESD. Use Workflow 2
when the UI is stable and further development belongs to the exported
application. Use Workflow 3 when UI design and manual application development
must continue together. Do not silently change workflows.

The workflow definitions here distinguish generated origin from current code
ownership. The blanket no-manual-edit advice in other guides describes the
default generated-code workflow (Workflow 1). Workflows 2 and 3 permit the
explicitly identified application changes below; they do not make framework
code editable. Read [generated-code.md](generated-code.md) to recognize generated
files and [architecture.md](architecture.md) to locate the actual layers.

## Code ownership boundaries

| Area | Workflow 1 | Workflows 2 and 3 |
| --- | --- | --- |
| Original ESD pages, widgets, bindings, custom-source inputs and source assets | Maintain here, then export | UI baseline is frozen in Workflow 2; maintain UI in ESD in Workflow 3 |
| Handwritten `AppName/*.c` and `*.h`, including newly created application modules | Edit the original ESD-side source only, then export | Primary safe customization area; preserve interfaces used by generated callers |
| Generated `AppName/*__Generated.c`, application/page headers and binding glue | Never hand-edit | Keep unchanged by default; necessary manual application integration must be explicitly listed and maintained as a patch |
| Converted assets, descriptors, `Data/*.bin`, flash images/maps and generated embedded data | Regenerate through the ESD source/export process | Regenerate through the appropriate asset tools; keep bytes, descriptors and maps consistent |
| Shared EVE/ESD code and vendor libraries | Preserve exported copies | Preserve exported copies; never use them as application customization areas |
| Build manifests, source lists, board/startup and linker configuration | Configure through the supported ESD export settings; do not patch exported code/configuration | Change only for required application/build integration; track separately and validate every affected configuration |

Shared code includes `eve_hal/`, `esd_core/`, `Libraries/`, and equivalent
exported names such as `FT_Eve_Hal/`, `Esd_Core/`, `FT_Esd_Framework/`,
`FT_Esd_Widgets/`, `EVE_Extras/`, `ThirdPartyLib/`, SDK drivers and vendor
packages. An unmarked file in these folders is still shared infrastructure.
A framework defect or porting requirement is separate work for the layer owner;
do not hide application behavior in a library patch.

A file's folder or plain `.c`/`.h` suffix does not establish ownership.
Inspect its banner, generated callers, and build inclusion before changing it.
A handwritten file copied by the exporter can still be overwritten on export.
Do not remove generated banners to make a file appear handwritten.

## 1. ESD-only development: re-export required for updates

**Recommended practices and ownership**

- Use ESD to design the UI and maintain all behavior, custom-source inputs,
  resources and export settings in the original ESD project.
- Treat the complete exported project as generated delivery output. Developers
  and receiving teams may inspect it, build it, run it and debug it independently.
- Keep the authoritative ESD project and original assets under version control,
  with the ESD version, target and export settings needed to reproduce delivery.

**Prohibited actions**

- Do not manually modify exported application code, generated headers, framework
  code, assets or build configuration to implement or fix product behavior.
- Do not make an export-only fix and leave the source ESD project unchanged.
- Do not require a recipient to open ESD to generate missing code or data.

**Update procedure**

1. Reproduce or diagnose the issue in the export; record the required correction.
2. Update the original ESD project, its maintained custom sources/assets or
   supported export settings. If these inputs are unavailable, obtain them
   before changing the product.
3. Export into a fresh directory and compare it with the previous delivery.
4. Verify the standalone delivery requirements below; build, run and debug the
   new export with the target tools and test the affected behavior.
5. Deliver the validated export and retain its matching ESD source revision.
   Replace a delivery only after validation, retaining the prior version.

## 2. ESD UI design + application logic: export once

**Recommended practices and ownership**

- Design and export the UI in ESD once, with the application callbacks and
  extension points needed by the product. Preserve a clean copy of that export.
- Maintain subsequent application logic directly in the exported project.
  Keep it within `AppName/` whenever possible, for example
  `AppName/User_Logic.c` and `AppName/User_Logic.h`.
- Use existing handwritten callback bodies as thin adapters to application
  modules. Preserve callback names, signatures, context types, lifecycle and
  ESD annotations. Register new sources with the actual target build system.
- Mark new handwritten files as application-owned. Maintain an ownership list
  identifying editable files, read-only generated files, and integration patches.
- If an existing extension point is insufficient, a manual change to generated
  application glue/header code is an explicit ownership exception: list the
  file, reason and exact patch, review its structure/caller dependencies, and
  accept responsibility for maintaining it. Prefer a separate adapter over
  such a patch. This exception never extends to shared framework/library code.

**Prohibited actions**

- Do not modify EVE HAL, ESD core, framework widgets, `Libraries/`, or other
  shared infrastructure to implement application behavior.
- Do not assume every file in `AppName/` is safe to edit, redefine generated
  lifecycle functions, or add an incompatible callback/structure layout.
- Do not export over this maintained project. No re-export is part of routine
  application updates, and ESD does not ingest these manual changes automatically.

**Update procedure**

1. Identify the application-owned module or existing callback for the change.
2. Implement the logic and any necessary source-list integration in the export.
3. Review generated callers and interfaces without altering unrelated UI code.
4. Build the affected configurations and test behavior, error paths, lifecycle,
   resources and target interaction. Preserve the tested project revision.
5. If future UI updates require ESD, switch deliberately to Workflow 3 before
   exporting; retain the clean baseline and all application changes for merging.

## 3. Hybrid development: manual changes plus re-exporting

**Recommended practices and ownership**

- Keep custom logic in handwritten `AppName/` modules and keep UI design in
  ESD. Use the same application/shared-code boundaries as Workflow 2.
- Retain three separate inputs: **base**, the previous clean ESD export;
  **local**, the maintained project including manual changes; and **incoming**,
  the new clean ESD export. A modified local project is not a clean base.
- Track application-glue patches, source-list changes, board integration and
  target settings in a maintained change log with file, reason, owner and
  validation. Keep such patches small so they can be reviewed and reapplied.

**Prohibited actions**

- Never export directly over the maintained project or copy a whole new export
  over it blindly. Never assume ESD preserves handwritten files.
- Do not resolve conflicts by accepting an entire local or incoming folder.
  Do not retain stale generated headers alongside new generated implementations.
- Do not combine mismatched framework versions, target settings, resource
  descriptors and binary assets merely because individual files compile.
- Do not hand-edit binary assets or merge generated makefiles/build outputs.

**Safe compare, merge and update procedure**

1. Commit or back up the complete local project and its custom files; retain a
   reproducible working revision. Record the current base and tool versions.
2. Update the UI in ESD and export **incoming** to a separate empty directory
   using the intended target and compatible tools.
3. Compare **base to incoming** to identify ESD changes, and **base to local**
   to identify manual changes. Include added, deleted and renamed files,
   generated headers/glue, assets, library versions and build settings.
4. Merge in a separate branch or working copy using a three-way merge tool
   where practical. Bring in the new UI and preserve application modules and
   their build integration. Treat deleted/renamed callbacks as explicit
   integration work: adapt their callers, signatures and state ownership.
5. Resolve each overlapping change by intent. Reapply only still-needed manual
   patches against the incoming interfaces. If the ESD version changed shared
   libraries, adopt a compatible exported set and review API changes; do not
   replace individual vendor files opportunistically.
6. Reconcile asset files, descriptors, offsets/maps, target configuration,
   include paths, source lists, startup/linker settings and deployment steps.
   Inspect the final diff; remove conflict markers, duplicate symbols and
   stale references. Do not hand-merge binary resource payloads.
7. Perform a clean build of the required configurations. Validate startup,
   navigation, touch, page lifecycle, resources, custom logic and changed
   hardware behavior. Check failure paths and regressions in retained features.
   An ESD preview alone does not validate the merged exported application.
8. Adopt the merged revision only after validation; otherwise retain/restore
   the previous working delivery. Save the unmodified **incoming** export as
   the next **base**, separately from the merged project, and update the
   patch/ownership log with results and remaining limitations.

If the previous clean base is missing, reconstruct it from the matching ESD
source/version when possible. Otherwise review changes manually against a
preserved local copy and state the uncertainty; never claim a clean automatic
merge or overwrite local work to manufacture a baseline.

## Standalone delivery and validation: all workflows

The exported project must be self-contained with respect to ESD: a recipient
without ESD must be able to build, run and debug it using the documented target
toolchain, SDK, runtime prerequisites and hardware. Self-contained does not mean
that an MCU toolchain or legally required third-party SDK is unnecessary.

- Include the application sources, compatible exported headers/libraries,
  build files, required assets/metadata, and build/run/debug/deployment
  instructions. Supply debug configurations/symbols or instructions to produce
  them. Document external SDK/tool versions, setup and redistribution limits.
- Use export-relative paths or documented SDK variables. Do not depend on the
  originating developer's ESD installation, hidden workspace files, absolute
  user paths, or a build-time ESD generation step.
- Check resource working directories and deployment explicitly: a PC-side
  `Data/` folder is not automatically installed on the target storage.
- Validate a copied delivery from a clean location without ESD-specific paths.
  Build the configurations being delivered, run the application on its intended
  target, and verify the documented debugger procedure before customer/team
  handoff. Record exact commands, versions, results and untested prerequisites;
  compilation or emulator success alone does not prove hardware validation.

Follow [validation.md](validation.md) for target-specific checks. Report the
selected workflow, changed files, ownership exceptions, checks/results, and
whether the next export requires a merge. The remaining sections retain
platform-specific coding rules for the implementation work allowed above.

## Interfaces, reuse and style

- Match adjacent C style, include conventions, fixed-width types and naming.
  The Pico CMake project selects C11 and C++17; its application sources are C.
  Do not introduce C++, heap-heavy dependencies or language upgrades casually.
- Search declarations, implementations and callers before adding an API. The
  export contains legacy `Ft_Esd_*` and newer `Esd_*` names; use the actual
  included declarations instead of assuming similarly named APIs are aliases.
- Keep helpers local with `static` where possible and new public names
  project-specific. Register new sources explicitly in `CMakeLists.txt`.
- Preserve `ESD_METHOD`, `ESD_FUNCTION`, and associated parameter metadata in
  custom code. Do not duplicate generated lifecycle wrappers or initializers.

Useful existing interfaces, verified in this export:

| Need | Interface / reference |
| --- | --- |
| Current host context | `Esd_GetHost()` in `Esd_Core/Esd_Context.h` |
| Host directory listing | `EVE_Util_readDir()` declared in `FT_Eve_Hal/EVE_LoadFile.h` |
| LittleFS mount | `Esd_LittleFS_Mount()` in `Esd_Core/Esd_LittleFS.h` |
| Resource metadata/type detection | `Esd_ResourceVariant_SetFile()` in `Esd_Core/Esd_ResourceVariant.h` |
| Dynamic widget container/attachment | `Ft_Esd_Widget_GetContainer()`, `Ft_Esd_Widget_InsertBottom()` |
| Widget activation/layout | `Ft_Esd_Widget_SetActive()`, `Ft_Esd_Widget_SetRect()` |
| Safe widget retirement | `Ft_Esd_Widget_Detach()`, End slot, `Ft_Esd_Widget_Free()` |
| GPU temporary storage | `Esd_GpuAlloc_Alloc()`, `Esd_GpuAlloc_Get()`, `Esd_GpuAlloc_Free()` |

For the last four rows, inspect [Ft_Esd_Widget.h](../FT_Esd_Framework/Ft_Esd_Widget.h)
and [Esd_GpuAlloc.h](../Esd_Core/Esd_GpuAlloc.h). Check error return conventions
in the implementation before using any helper.

## Property callbacks and context

Read the field type before assigning it. `Usr_AssetPreview.FileName` is
`const char *(*)(void *)`, and `StorageType` is `int (*)(void *)`; call them
with `context->Owner`. They are not stored filename/integer values.
`Ft_Esd_Label.Text` is also a callback. See
[Usr_AssetPreview.h](../SmartHomeControlHub/Usr_AssetPreview.h) and generated
[AppScreen bindings](../SmartHomeControlHub/AppScreen__Generated.c) as examples.

Match the signature and the receiving owner type. Casting an incompatible
function pointer does not repair it. Signal callbacks commonly receive an
owner, not the emitting child; the browser's row-preview handler explicitly
accounts for that. Never return a stack buffer from a property callback or
retain a page pointer after its End/Free sequence.

## Allocation, lifecycle and cleanup

The eight widget slots are Initialize, Start, Enable, Update, Render, Idle,
Disable and End. Trace generated wrapper calls and base traversal before
extending a slot; preserve each required operation exactly once.

Use `esd_malloc`/`esd_free` consistently: [Esd_Base.h](../Esd_Core/Esd_Base.h)
may route them through an ESD memory pool. Handle allocation failure before
dereferencing or activating a new widget. Do not free embedded children as
separate allocations, mix allocator families, or free borrowed/static text.
The browser/rows track owned strings using `ValidPreviewFileName`,
`FreeFileName` and `FreeFileSize`; preserve these ownership conventions.

Before `Ft_Esd_Widget_Free()`, deactivate, detach, and end a dynamic widget as
appropriate. The function rejects widgets with a parent and defers release
through `Esd_DeferredFree()` to avoid freeing during slot traversal. Save the
next sibling before unlinking a list item. Do not copy a raw `esd_free()`
shortcut from a pre-render initialization path into event/render traversal.

## Frame loop, rendering and resources

- Keep Update/Render bounded. The browser/preview spinner pattern yields a
  frame before storage work; it does not make a directory scan nonblocking.
- Let the framework own frame submission, clipping, touch-tag allocation and
  display-list state. Reuse existing rendering helpers and clean up tags using
  the established lifecycle. Avoid hard-coded shared tag or RAM_G addresses.
- Distinguish local layout coordinates from global screen coordinates. Use
  `Ft_Esd_Widget_SetRect()` or the documented invalidation mechanism for live
  changes; direct initialization assignments are not a general update pattern.
- Reuse `Esd_ResourceVariant_SetFile()` for `.esdm` metadata and inspect
  `Variant.Signature` before reading its union. A bitmap cell's Info pointer
  must remain valid throughout use. Do not parse metadata ad hoc.
- Use resource constants and chip guards from included headers. EVE SD is
  different from Pico host SD; use BT820 commands only when chip `FT800`
  supports them.
- Bound path/string operations and directory traversal by available buffer
  lengths. Check allocation, GPU-address, storage and command failures.

Review repeated refresh/open/close, callback lifetime, error cleanup and
target assumptions. Add focused tests for changed algorithms when useful;
hardware rendering and touch need their own checks. Follow
[validation.md](validation.md) and report exactly what was exercised.
