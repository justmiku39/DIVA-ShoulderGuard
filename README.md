# DIVA ShoulderGuard

[简体中文](README.zh-CN.md) · [Download v0.3.1 for Windows x64](https://github.com/justmiku39/DIVA-ShoulderGuard/releases/tag/v0.3.1) · [Feature settings](ShoulderGuard.example.ini) · [Example layout](config.example.toml)

**Independent shoulder HOLD and faster L2/R2 re-presses** for Hatsune Miku: Project DIVA Mega Mix+ on Steam. This add-on requires MOAR MACROS. Once each shoulder has its own note, open **DIVA-Feel.exe** to tune both features without changing your layout.

- **Independent HOLD** (practice option, off by default). If R1 maps to ○, keep the face ○ down on a HOLD and tap R1 for the next ○. The original HOLD can continue while the new tap reaches the game. This works in either direction with face buttons or the D-pad. Face ↔ D-pad stays stock. Keep the original input down. This option can affect your bonus.
- **Rapid trigger reset and HOLD protection** (on by default). A wired DualShock 4 v2 can register another squeeze after a partial release. A trigger carrying a HOLD needs a deeper release. At default settings, a squeeze from 255 down to 120 and back to 255 counts as a second tap during normal play and stays down during a trigger HOLD.

## How does it compare with MikuPadConfig?

Both projects support single-note shoulders. **Registering a new tap** and **preserving the previous HOLD** are separate decisions.

| Goal | ShoulderGuard v0.3.1 | MikuPadConfig v1.1 |
| --- | --- | --- |
| Assign individual notes | Uses MOAR MACROS with a separate layout editor and a native quad filter | Restores the Switch-style controller screen for per-button assignments in the game |
| Tap the same note while holding it | Sends the new tap to the game. Independent HOLD can also preserve the active note across shoulder ↔ face or D-pad taps | Recognizes another physical button as a new tap. Equivalent HOLD preservation is unverified |
| Tune L2/R2 | Adjustable first press, re-press and rebound for wired DS4 v2, plus a HOLD guard and trigger tester | Comparable analog trigger settings are not documented in the reviewed version |

See MikuPadConfig's [guide](https://github.com/alexankitty/MikuPadConfig/blob/139cfe285e5f3c2fdc51a8f3e7bc71549e93af2e/mod/README.md#how-it-works), [bindings](https://github.com/alexankitty/MikuPadConfig/blob/139cfe285e5f3c2fdc51a8f3e7bc71549e93af2e/mod/config.toml) and [tap handling](https://github.com/alexankitty/MikuPadConfig/blob/139cfe285e5f3c2fdc51a8f3e7bc71549e93af2e/src/play.cpp#L75-L90). Both approaches affect controller input during play. Use them separately until compatibility has been tested.

**Already using ShoulderGuard?** Exit the game and extract the Windows ZIP beside `macros.dll`. Keep your `config.toml` and `ShoulderGuard.ini`. The archive contains examples only. Open **DIVA-Feel.exe** to change features without remapping your buttons. Restart the game after saving.

## What's new since v0.1.0

The original chord filter can now be turned off. Three more switches control trigger response and HOLD behavior. The new settings window uses Chinese or English according to your Windows display language. It reads the current layout and writes only `ShoulderGuard.ini`. Saving over existing settings creates a backup. Older files keep their explicit values.

| Setting | Fresh install | Effect |
| --- | --- | --- |
| `QuadFilter` | On | Ignore a native four-note binding assigned exclusively to a mapped shoulder. Shared keyboard/controller bindings remain. |
| `Rapid` | On | On a supported wired DS4, allow L2/R2 to register a second squeeze after partial release. Turn off for native trigger input. |
| `HoldGuard` | On | Require a deeper release while a trigger carries an active HOLD. Only applies with Rapid on. |
| `Transfer` | **Off** | Experimental practice option. Keep an existing HOLD when the same note is tapped on the opposite group, shoulder ↔ face or D-pad. |

Ambiguous presses or a released note in a shared HOLD can still end it. Leave Transfer off when comparing scores with stock play. Exact Switch behavior is unverified. The DIVA-Feel counter shows prevented resets for this session. It does not measure note accuracy.

## Installation

Requires Windows x64, Steam app 1761390 **build 11004484**, [DIVA Mod Loader v0.0.16](https://github.com/blueskythlikesclouds/DivaModLoader/releases/tag/v0.0.16) and an existing **MOAR MACROS** installation. The December 2023 `macros.dll` used for development has SHA-256 `CBE3C84B59C3A56F621E57AB10642BE4E587B6EC14A39EF9C09EA85CCB1AA881`. This identifies the dependency. Other builds are unsupported. The original [MOAR MACROS link](https://github.com/vixen256/macros) returned 404 when checked. Its DLL is not bundled.

1. Exit the game and back up the mod folder outside `mods`. Extract the Windows ZIP from Releases into the folder with `macros.dll`.
2. For a new layout use [config.example.toml](config.example.toml) as the mod's `config.toml`. Its example is L1 ×, L2 □, R1 ○, R2 △. To keep a custom layout, merge `dll = ["macros.dll", "ShoulderGuard.dll"]` and put four single-note overrides first. Use each shoulder and each note once. Leave the loader's root config alone.
3. Keep the original face and D-pad bindings. Clear conflicting slide, double or triple bindings and keep shoulder inputs distinct in Steam Input. If QuadFilter is off, clear native four-note bindings too.
4. Use **DIVA-Feel.exe** or copy [ShoulderGuard.example.ini](ShoulderGuard.example.ini) to `ShoulderGuard.ini` if it does not exist. Use 1 for on and 0 for off. Start the game through Steam.

To remove the add-on, exit the game, remove only `ShoulderGuard.dll` from the mod's DLL list and move that DLL outside the mod folder. Restore the backup if you also want the previous layout.

## Trigger tuning and optional tools

Rapid requires exactly one USB DualShock 4 v2 (`054C:09CC`). Connect before launch and release both triggers fully to initialize. If unavailable the plugin uses the game's own trigger input. Restart after reconnecting. Bluetooth, other DS4 revisions and Xbox analog reports are unsupported.

| 0–255 units | Default | Range | Lower values |
| --- | ---: | ---: | --- |
| Press | 32 | 16–96 | Lighter first squeeze |
| Rise | 36 | 20–70 | Less movement to press again |
| Travel | 72 | 48–115 | Smaller maximum rebound needed for normal repeated taps |

The actual release also depends on the previous peak and the HOLD guard. A short observed release and press can span two game polls. Very fast movement can still be missed.

- **DIVA-PadTest.exe** (Chinese) compares native and adjusted trigger edges at about 60 Hz outside the game. Space resets counters and reloads settings. It cannot judge chart timing or in-game HOLDs.
- **DIVA-Shoulders.exe** (Chinese) is the separate mapping editor for the example TOML format. Selecting an occupied symbol swaps assignments. Its master checkbox controls **both DLLs**. Use DIVA-Feel for individual features.

## Compatibility and testing

MOAR MACROS supplies the extra note slots. ShoulderGuard filters slots 36–37 only after identifying four distinct shoulders in slots 60–63. The menu may still display old bindings. Transfer uses a version-checked runtime hook on the same-note reset path. It leaves timing, unrelated updates and normal releases to the game. No game executable or save file is patched on disk.

Run `./build.ps1` on Windows x64 with Zig 0.13.0 and the .NET Framework 4.x compiler. The script verifies a pinned [MinHook](https://github.com/TsudaKageyu/minhook/tree/c3fcafdc10146beb5919319d0683e44e3c30d537) ZIP and builds under `build/`. For offline builds, place the matching archive at `build/minhook.zip`. See [third-party notices](MinHook-LICENSE.txt).

Tests cover 24 layouts × 4,096 input states, 576 directed re-press cases, mixed holds, 400 trigger rebound cases, 16 switch combinations, editor saves and an isolated hook fixture. These tests do not establish live scoring or physical controller timing for v0.3.1.

Thanks to the authors of DIVA Mod Loader and MOAR MACROS. [Community discussion of extra bindings](https://www.reddit.com/r/ProjectDiva/comments/1nue787/). Unofficial community project, unaffiliated with SEGA or Crypton Future Media.
