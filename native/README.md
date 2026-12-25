# Android ARM64 game-code port

This directory builds the two GoldSrc game-code shared libraries for the separate
Zombie Edition Game Code APK. It is not the launcher and does not contain Xash3D.

## Build foundation

CMake fetches the upstream `FWGS/hlsdk-portable` `mobile_hacks` branch at
configure time and builds its server and client targets for the Android NDK ABI
selected by the Gradle module. The game-code package currently restricts builds
to `arm64-v8a`.

The output names are normalized to the exact files checked by the launcher:

- `libhl.so` — server game DLL
- `libclient.so` — client game DLL

The original Zombie Edition `hl.dll` and `client.dll` remain behavioral
references only. They are 32-bit Windows PE files and are never copied,
renamed, or loaded on Android.

## Recovered server behavior: human-to-zombie conversion

`server/zombie_conversion.cpp` implements the observed two-stage conversion
controller. The matching NPC wrappers are registered under the recovered
Zombie Edition classnames:

- `monster_zombie_barney` derives from the portable Barney NPC.
- `monster_zombie_grunt1` and `monster_zombie_grunt2` derive from the
  portable human-grunt NPC. Their wrappers are injected after the upstream
  `CHGrunt` declaration because that class is private to `hgrunt.cpp`.
- `monster_zombie_scientist` derives from the portable Scientist NPC.

Their Killed hooks start the controller instead of allowing the stock NPC
implementation to remove the source entity immediately.

| Source | Initial delay | Skin marker | Zombie body |
|---|---:|---:|---:|
| Barney | 15 s | 1 | 1 |
| Grunt 1 | 1 s | 2 | 2 |
| Grunt 2 | 1 s | 2 | 3 |
| Scientist | 3 s | 4 | 0 |

The controller applies the observed initial dead-state marker and sentence,
waits the class-specific delay, applies the intermediate bounds/dead/movetype
state and continuation sentence, waits 30 seconds, then creates
`monster_zombie` with the recovered body and sequence values. The Scientist
branch also applies the observed effects bit and zero framerate.

This is the first end-to-end server behavior wired to the recovered custom NPC
classnames. It still needs an in-engine regression pass against all four
source variants; a successful compile alone does not verify runtime behavior.

## Current client status

The client target currently builds the portable HLSDK client baseline. The
Zombie Edition-specific HUD, custom messages, hallucination overlays, weapon
prediction, viewmodels, and effects still need to be reconstructed. A
successful link of `libclient.so` does not mean those custom features are
implemented.

## Components

- `../app/`: standalone launcher APK.
- `../gamecode/`: separate ARM64 game-code APK containing the shared objects.
- Xash3D FWGS: separately installed engine APK.
- `zombie/`: user-provided original game data.

The launcher obtains the game-code APK's `nativeLibraryDir` and passes it to
Xash3D using the external game-library launch extras.

## Build

Build both APKs from the repository root:

```sh
gradle :app:assembleRelease :gamecode:assembleRelease
```

The native build downloads the upstream portable HLSDK during CMake
configuration, so the build environment needs network access to GitHub.

## Licensing note

The portable HLSDK contains code under multiple upstream license terms,
including Valve SDK source restrictions. Review the upstream repository and
relevant source-file notices before redistributing binaries or using the
result commercially. This repository does not relicense upstream code.
