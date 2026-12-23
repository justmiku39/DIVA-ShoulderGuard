# DIVA ShoulderGuard

[简体中文](README.zh-CN.md) · [Download v0.1.0](https://github.com/justmiku39/DIVA-ShoulderGuard/releases/tag/v0.1.0) · [Example layout](config.example.toml)

A small **MOAR MACROS add-on** for Hatsune Miku: Project DIVA Mega Mix+ on Windows. Use it if a shoulder button assigned to a single note also triggers the game's four-note chord. For example, you can keep R1 on Circle for HOLD transitions without losing the regular Circle button or D-pad Right.

**Requires an existing copy of MOAR MACROS.** Its [original repository](https://github.com/vixen256/macros) returned 404 when this version was published. This package does not include `macros.dll`. If you already cleared both four-note shoulder assignments in the game, you probably don't need this add-on.

## Compatibility

| Component | Tested version |
| --- | --- |
| Windows x64, Steam app 1761390 | Game build 11004484 |
| [DIVA Mod Loader](https://github.com/blueskythlikesclouds/DivaModLoader/releases/tag/v0.0.16) | v0.0.16 |
| MOAR MACROS | December 2023 build, SHA-256 below |

```text
CBE3C84B59C3A56F621E57AB10642BE4E587B6EC14A39EF9C09EA85CCB1AA881
```

The hash identifies the tested dependency. It is not an upstream signature. The plugin checks version-specific module metadata and offsets. Other builds are unsupported.

## Installation

1. Exit the game. Find the mod folder containing your existing `macros.dll` and back up its `config.toml` outside the mods folder.
2. Extract the **Windows ZIP** from the release into that same folder. Leave the loader's root configuration alone.
3. For a fresh four-shoulder layout, copy `config.example.toml` over the mod's `config.toml` after backing it up. For a manual merge, use `dll = ["macros.dll", "ShoulderGuard.dll"]` and put the four single-note overrides first. Each shoulder and each note must occur once in those four overrides.
4. Keep the original face and D-pad bindings. Remove any other shoulder bindings for slides, doubles or triples. Leave the controller's shoulder inputs distinct in Steam Input. Restart through Steam.

| Example | L1 | L2 | R1 | R2 |
| --- | --- | --- | --- | --- |
| Note | × Cross | □ Square | ○ Circle | △ Triangle |

The optional Chinese-language editor `DIVA-Shoulders.exe` reads the adjacent `config.toml` in the **example format**. Selecting an occupied note swaps the two assignments. Click **保存设置** to save. It backs up changes and requires the game to be closed. The checkbox controls **both** DLLs. For custom configs with more bindings, edit by hand.

**Remove only ShoulderGuard** by closing the game, removing its DLL name from the mod's `dll` list and moving `ShoulderGuard.dll` out of the folder. Restore the backup to revert your layout too.

## Scope and testing

MOAR MACROS supplies four additional input slots. ShoulderGuard checks for four distinct shoulder bindings in slots 60–63 and filters native quad slots 36 and 37 only when a slot is bound exclusively to a shoulder. Shared keyboard/controller slots are preserved. The in-game menu can still show the old quad bindings. This filter operates on runtime note lists and does not edit saves, change HOLD scoring or generate taps.

- Verified in practice mode with the example layout. Each note retained its original face and D-pad slots plus one shoulder. Both conflicting quad slots were absent from all four note lists.
- Offline tests cover 24 layouts × 4,096 button states, overlapping holds, repeated filtering, incomplete layouts and shared bindings. The edge tests use a model. Physical controller timing and HOLD scoring have not been verified.
- To test a handoff, hold Circle on a HOLD note, press R1 before releasing Circle and check whether the counter continues. Try the reverse direction too.

## Build

On Windows x64 with Zig 0.13.0 and the .NET Framework 4.x C# compiler, run `./build.ps1` in PowerShell. The script builds and tests the filter and editor under `build/`. No game files are needed for the offline tests.

Thanks to [DIVA Mod Loader](https://github.com/blueskythlikesclouds/DivaModLoader) and the authors of MOAR MACROS. [Community discussion of single-note bindings](https://www.reddit.com/r/ProjectDiva/comments/1nue787/). Unofficial community project, unaffiliated with SEGA or Crypton Future Media.
