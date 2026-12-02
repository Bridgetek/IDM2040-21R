# Contributing to the Pico export

Read [AGENTS.md](AGENTS.md) and the relevant scenario guide. These procedures
apply to both developers and AI assistants.

## Development procedure

1. Identify the requested behavior and its owner: design, custom C, shared
   runtime/HAL, build configuration, resource pipeline, or documentation.
2. Preserve a baseline and unrelated changes. Use Git status/diff when a Git
   repository exists; otherwise use a snapshot or file comparison. This folder
   was supplied without Git metadata.
3. Inspect banners and follow [generated code](docs/generated-code.md).
   `Usr_SmartHomeControlHub.c`, `Usr_AssetRow.c`, and `Usr_AssetPreview.c` in
   `SmartHomeControlHub/` contain hand-written behavior; their headers are generated.
4. Implement the complete requested change using nearby patterns and existing
   APIs. Follow [change workflows](docs/change-workflows.md) and
   [coding practices](docs/coding-practices.md).
5. Check build inclusion and target assumptions. Build tasks must first account
   for the existing blockers in [build and run](docs/build-and-run.md). Do not
   fabricate missing startup files or substitute an arbitrary LittleFS version.
6. Complete relevant [validation](docs/validation.md). Separate pre-existing
   export defects from regressions introduced by the change.
7. Report the result, checks, missing prerequisites, and persistence across
   re-export. Documentation-only work does not require flashing a board.

## Re-export procedure

Maintain the authoritative ESD project, custom C, original asset inputs, ESD
version, export settings, and these instructions in the team's source location.
The source design location and producing ESD version are currently unknown.

1. Export the updated ESD project to a fresh staging folder.
2. Compare generated files, resource artifacts, library versions, CMake source
   lists, target definitions, and helper scripts against the prior baseline.
3. Confirm that every intended custom C module is included and generated
   callback declarations/bindings agree with its implementation.
4. Resolve intentional export-only patches in the design/export process or
   carry them forward explicitly with their reason and validation evidence.
5. Restore `AGENTS.md`, `README.md`, `CONTRIBUTING.md`, `CLAUDE.md`,
   `.github/copilot-instructions.md`, and `docs/`. Recheck paths and facts using
   [agent setup](docs/agent-setup.md).
6. Configure and compile from a fresh build directory after confirming build
   integration is complete. Verify the produced UF2 belongs to that build.
7. When deployment is in scope, verify the actual board and display, program
   the correct artifacts, and exercise affected behavior. Adopt the staged
   export only with recorded results and remaining limitations.

Preserve binary payloads, resource metadata, and flash maps as matching output
sets. A Pico application UF2 and an EVE asset-flash UF2 serve different purposes;
follow [assets](docs/assets.md).

## Reviews

For a review-only task, inspect and report actionable findings with file
locations, conditions, and impact. Do not turn the request into source changes,
commits, publishing, or device programming. For an implementation task, continue
within the user's authorized scope without requesting the same permission again.
