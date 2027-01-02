# Android ARM64 game-code port

This directory builds the server and client GoldSrc game-code shared libraries
inside the standalone launcher APK. It is not Xash3D and does not contain or
link the engine itself.

## Build foundation and current scope

CMake fetches the upstream `FWGS/hlsdk-portable` `mobile_hacks` branch and
builds its server and client targets for Android `arm64-v8a`. The fetched SDK
is the ABI and engine-interface foundation; it is not itself the complete
Zombie Edition implementation.

The build applies a guarded source patch to the SDK's two default game-name
fallbacks so Xash3D identifies the loaded game code as
`Half-Life: Zombie Edition`. CMake stops if the expected upstream source
text changes, rather than silently producing a wrongly labelled build.

The resulting launcher APK contains:

- `libhl_android_arm64.so` — ARM64 server game DLL, including the currently
  ported Zombie Edition NPC implementations listed below.
- `libclient_android_arm64.so` — ARM64 client DLL. At present this remains
  the portable HLSDK client baseline; Zombie Edition-specific client features
  have not yet been ported.

The original Zombie Edition `hl.dll` and `client.dll` are 32-bit Windows PE
files. They remain reverse-engineering references and are never copied,
renamed, or loaded on Android.

## Recovered server entities compiled into the library

`server/zombie_human_npcs.cpp` registers these custom classnames:

- `monster_zombie_barney`
- `monster_zombie_grunt1`
- `monster_zombie_grunt2`
- `monster_zombie_scientist`

Their current conversion implementation is in `server/zombie_conversion.h`.
It reproduces the recovered spawn-time conversion stages, source models,
hulls, health, skin/body values, classifies, and selected monster-state
initialization. Some low-level behavior remains unresolved and the subsystem
still requires in-engine regression testing.

`server/fast_zombie.cpp` is also included in the server target and registers
`monster_fast_zombie` through `LINK_ENTITY_TO_CLASS`. Its current port
contains the recovered spawn/precache behavior, schedules, custom task-ID
mapping, leap checks and launch event, melee animation events, and hard-skill
render fade. This code has passed a native Android compile check in a previous
revision, but it has not yet been confirmed in an actual Xash3D gameplay run.

## Current client status

The client target currently builds the portable HLSDK client baseline. The
Zombie Edition-specific HUD, custom messages, hallucination overlays, weapon
prediction, viewmodels, VGUI-dependent screens, and effects still need to be
reconstructed. A successful link of `libclient_android_arm64.so` does not mean
those custom client features are implemented.

## Components and launch contract

- `../app/`: standalone launcher APK, including the ARM64 game-code libraries.
- Xash3D FWGS: separately installed engine APK.
- `zombie/`: user-provided original game data.

The launcher selects `gamedir=zombie`, passes the parent directory containing
both `valve/` and `zombie/` as `basedir`, and passes its `nativeLibraryDir`
as `gamelibdir`. Xash3D uses `XASH3D_GAMELIBDIR` to locate the ARM64 game
libraries. Do not add `-game`, `-dll`, or `-clientlib` command-line
overrides.

## Build

```sh
gradle :app:assembleRelease
```

The native build downloads the upstream portable HLSDK during CMake
configuration, so the build environment needs network access to GitHub.

## Licensing note

The portable HLSDK contains code under multiple upstream license terms,
including Valve SDK source restrictions. Review the upstream repository and
relevant source-file notices before redistributing binaries or using the
result commercially. This repository does not relicense upstream code.
