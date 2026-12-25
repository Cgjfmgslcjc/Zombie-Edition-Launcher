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

`server/zombie_conversion.h` provides a shared template implementing the
spawn-time conversion callbacks. The registered custom classnames are:

- `monster_zombie_barney`: portable Barney base, 5-second first stage,
  source skin 1, resulting zombie body 1.
- `monster_zombie_grunt1`: portable human-grunt base, 1-second first stage,
  source skin 2, resulting zombie body 2.
- `monster_zombie_grunt2`: portable human-grunt base, 1-second first stage,
  source skin 2, resulting zombie body 3.
- `monster_zombie_scientist`: portable Scientist base, 3-second first stage,
  source skin 2/body 4, resulting zombie body 0.

These entities begin conversion during Spawn; they do not use Killed hooks.
Their Mutate callback applies the observed 32×32×36 bounds, continuation
sentence, dead state, and immobility, then waits 30 seconds. Create uses the
portable `CBaseEntity::Create` helper and applies the recovered zombie body,
sequence 19, and Scientist-specific effects/framerate values after spawn.

Two original object-member writes remain unresolved and are intentionally not
guessed: `this + 0x18c = 8` in Mutate, and `newEntity + 0x18 = 6` in the
Barney/Scientist Create branches.

This subsystem is wired to the custom NPC classnames, but still needs
in-engine regression testing. A successful compile alone does not verify
runtime behavior.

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
