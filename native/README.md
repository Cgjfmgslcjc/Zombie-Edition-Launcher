# Android ARM64 game-code port

This directory builds the two GoldSrc game-code shared libraries and packages
them inside the standalone launcher APK. It is not Xash3D and does not contain
or link the engine itself.

## Build foundation

CMake fetches the upstream `FWGS/hlsdk-portable` `mobile_hacks` branch at
configure time and builds its server and client targets for Android
`arm64-v8a`.

The resulting launcher APK contains:

- `libhl_android_arm64.so` — server game DLL
- `libclient_android_arm64.so` — client game DLL

The original Zombie Edition `hl.dll` and `client.dll` remain behavioral
references only. They are 32-bit Windows PE files and are never copied,
renamed, or loaded on Android.

## Recovered server behavior: human-to-zombie conversion

`server/zombie_conversion.h` provides a shared template implementing the
spawn-time conversion callbacks. The registered custom classnames are:

- `monster_zombie_barney`: custom `CBaseMonster` entity using
  `models/barney.mdl`, 5-second first stage, source skin 1, resulting body 1.
- `monster_zombie_grunt1`: custom `CBaseMonster` entity using
  `models/hgrunt.mdl`, 1-second first stage, source skin 2, resulting body 2.
- `monster_zombie_grunt2`: custom `CBaseMonster` entity using
  `models/hgrunt.mdl`, 1-second first stage, source skin 2, initial 36-unit
  hull, resulting body 3.
- `monster_zombie_scientist`: custom `CBaseMonster` entity using
  `models/scientist.mdl`, 3-second first stage, source skin 2/body 4,
  resulting body 0.

These entities begin conversion during Spawn; they do not use Killed hooks. Their recovered Classify results are also preserved: Barney and both grunt variants return `CLASS_HUMAN_PASSIVE`, while Scientist returns `CLASS_NONE`.
Spawn applies the model, source hull, `SOLID_SLIDEBOX`, red blood color, 8 health points, and recovered
skin/body values. Mutate applies the observed 32×32×36 bounds, continuation
sentence, dead state, and immobility, then waits 30 seconds. Create uses the
portable `CBaseEntity::Create` helper, applies the recovered zombie body,
sequence 19, and Scientist-specific effects/framerate values after spawn,
then removes the source NPC. Barney precaches `models/barney_helmet.mdl` and sets both recovered bodygroups. Grunt1 and Scientist reset the three monster-state fields, initialize bone controllers, and clear `m_hEnemy`; Grunt2 does not run those helpers.

The original `Classify` virtual is implemented per variant (`CLASS_HUMAN_PASSIVE` for Barney/Grunts, `CLASS_NONE` for Scientist). The original activity writes are mapped to `m_Activity`: Spawn uses
`ACT_RESET` and Mutate uses `ACT_LEAP`. Grunt1 and Scientist Spawn reset
`m_LastHitGroup`, `m_MonsterState`, and `m_IdealMonsterState`, call
`InitBoneControllers()`, and clear `m_hEnemy`. Grunt2 does not run these
helpers. The original write at `newEntity + 0x18` maps to the `CBaseEntity::m_pfnUse`
member-function pointer field; the meaning of its raw encoded value `6` still
needs to be resolved before reproducing it. The blood-color write
uses `BLOOD_COLOR_RED` and is implemented through `m_bloodColor`.

The original fast-zombie implementation has been disassembled and documented in
`../reverse-engineering/FAST_ZOMBIE.md`, including its custom leap checks,
schedules, and hard-difficulty transparency behavior. It is not registered in
the Android server yet because those behaviors still need to be implemented.

This human-conversion subsystem is wired to the custom NPC classnames, but still needs
in-engine regression testing. A successful compile alone does not verify
runtime behavior.

## Current client status

The client target currently builds the portable HLSDK client baseline. The
Zombie Edition-specific HUD, custom messages, hallucination overlays, weapon
prediction, viewmodels, and effects still need to be reconstructed. A
successful link of `libclient_android_arm64.so` does not mean those custom features are
implemented.

## Components

- `../app/`: standalone launcher APK, including the ARM64 game-code libraries.
- Xash3D FWGS: separately installed engine APK.
- `zombie/`: user-provided original game data.

The launcher follows Gunmod's XashActivity contract while selecting the actual
Zombie Edition game directory: `gamedir=zombie` and `basedir` points to the
parent directory containing both `valve/` and `zombie/`. The mod's
`gameinfo.txt` or `liblist.gam` declares its shared base assets (for example,
`basedir valve` or the corresponding fallback setting). `gamelibdir` points
to the launcher's `nativeLibraryDir`; the Android loader uses
`XASH3D_GAMELIBDIR` to locate the ARM64 game-code libraries. Do not add
`-game`, `-dll` or `-clientlib` command-line overrides.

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
