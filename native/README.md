# Android ARM64 game-code port

This directory is reserved for the Zombie Edition game-code port. It is deliberately separate from:

- `app/`: standalone launcher APK
- Xash3D FWGS: separately installed engine APK
- `zombie/`: user-provided game data

## Planned outputs

- Server game library: Android `arm64-v8a` shared object implementing the GoldSrc server DLL interface.
- Client game library: Android `arm64-v8a` shared object implementing the GoldSrc client DLL interface.

The original `hl.dll` and `client.dll` are 32-bit Windows PE binaries. They are reverse-engineering references only; they are not copied, renamed, or loaded on Android.

## SDK foundation

Use the FWGS portable HLSDK `mobile_hacks` branch as the initial portable interface/build foundation. Its server and client build definitions already target shared libraries and contain Android/non-Windows compiler handling. Zombie Edition-specific behavior must be reconstructed from the supplied binaries and data, then implemented in this project.

Do not confuse the similarly named `zombie-x` SDK branch with the supplied Fornever Team Zombie Edition mod.

## Work order

1. Server API and class/entity map.
2. Custom zombie NPCs, mutations, spit, and claws.
3. Weapons, items, game rules, triggers, and single-player progression.
4. Client API, HUD, messages, effects, and viewmodels.
5. ARM64 plugin packaging and launch integration.

See [initial reverse-engineering findings](../reverse-engineering/INITIAL_ANALYSIS.md).

## Plugin package contract

The launcher expects the separately installable game-code package:

- Android package ID: `com.cgjfmgslcjc.zombiedition.gamecode`
- ARM64 server library: `libhl.so`
- ARM64 client library: `libclient.so`

It obtains the plugin's `ApplicationInfo.nativeLibraryDir` and launches the installed Xash3D activity with the official external-game extras `gamelibdir` and `package`. This keeps the launcher, engine, and game code in three separate installable components. The launcher does not enable the Zombie Edition launch action until both native libraries and the engine package are present.
