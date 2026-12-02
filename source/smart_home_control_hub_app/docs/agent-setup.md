# Agent setup and instruction maintenance

[AGENTS.md](../AGENTS.md) owns shared rules and routes tasks to focused guides.
Tool entry files connect to it. Ordinary Markdown links do not automatically
import all linked content; read the relevant guide explicitly.

## Open the export root

Open the folder containing `CMakeLists.txt` and `AGENTS.md` in the IDE, then
start the agent there. This export was supplied without a Git root. Do not use
an installed extension's folder or the `SmartHomeControlHub/` subfolder as the project
root merely because a file there is open in the editor.

| Tool | Entry supplied here | Purpose |
| --- | --- | --- |
| Codex | [AGENTS.md](../AGENTS.md) | Project instructions |
| Claude Code | [CLAUDE.md](../CLAUDE.md) | Explicit `@AGENTS.md` import |
| GitHub Copilot | [.github/copilot-instructions.md](../.github/copilot-instructions.md) | Short essential rules and shared-guide link |

Codex discovers instructions from the project root through its working
directory. Without a detected project root, it checks the current directory.
An `AGENTS.override.md` can take precedence; restart the session after changing
instructions and verify which files loaded. See the
[official OpenAI discovery guide](https://learn.chatgpt.com/docs/agent-configuration/agents-md).

Claude Code documents native `AGENTS.md` support whose behavior depends on
version, settings, and existing Claude instruction files. The explicit import
here keeps a shared policy usable across those setups. Keep `@AGENTS.md` outside
a code block. Check `/context` or `/memory` in a fresh session. See the
[Claude Code memory guide](https://code.claude.com/docs/en/memory).

Copilot supports `.github/copilot-instructions.md`, while support for agent and
path-specific files differs by IDE and feature. Ensure repository instructions
are enabled and inspect the instruction references available in the chosen
interface. See [GitHub's repository instruction guide](https://docs.github.com/en/copilot/how-tos/configure-custom-instructions-in-your-ide/add-repository-instructions-in-your-ide)
and [support matrix](https://docs.github.com/en/copilot/reference/custom-instructions-support).

These references were checked on 2026-09-24. Actual loading in each installed
agent must still be verified; these files do not configure accounts or tools.

## Fresh-session check

Ask the agent:

> Read AGENTS.md without editing files. Identify the app, Pico build target,
> effective SPI mode, known build blockers, generated-file policy, and guides
> for a display change and missing assets. Cite the local files you read.

Check for `SmartHomeControlHub`, RP2040 and chip `FT800`, single-channel HAL
behavior, the documented CMake/LittleFS problems, and the correct scenario
guides. If guidance is missing, check the working directory, settings,
overrides, and loaded-file references. Explicitly ask the agent to read the
root guide when automatic discovery is unavailable. A correct summary is a
loading check, not a guarantee
of every subsequent action.

## Keep policy maintainable

- Keep repository-wide rules and scenario routing in `AGENTS.md`; put detailed
  procedures in `docs/`.
- Keep Copilot's essential-rule summary synchronized. Claude imports the root
  policy, so there is no second full copy to maintain.
- Add nested `AGENTS.md` only when a subtree needs distinct rules; link it from
  the root guide. The current shared-library rules do not need separate copies.
- Add `.github/instructions/*.instructions.md` only when a supported Copilot
  surface needs narrower path rules. 
- Preserve the guide set outside the export folder so re-export cannot lose it.

## Reuse in another Pico export

Inspect the new export before copying project facts:

1. Identify application name, actual `main()`, custom C, generated banners, and
   availability of the original ESD design/version.
2. Check all CMake-listed sources, include paths, dependencies, SDK compatibility,
   target name, and UF2 output/copy paths. Do not infer a working build from a
   helper script's presence.
3. Trace requested EVE/device/display/touch/platform flags into the specialized
   HAL and effective SPI/pins. Keep `PICO_BOARD` and EVE module choice separate.
4. Identify resource metadata, matching payloads/maps, asset flash name, storage
   backends, and programmer compatibility.
5. Update the target summary, build instructions, ownership examples, known
   failures, and validation expectations. Remove resolved baseline findings.
6. Check links and repeat the fresh-session check for the agents the team uses.

For an MSVC export, replace the Pico build/deployment sections with verified
MSVC instructions; do not carry Pico commands over merely by renaming the app.
