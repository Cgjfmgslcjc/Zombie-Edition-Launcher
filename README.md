# Zombie Edition Launcher

Android launcher for Half-Life: Zombie Edition, powered by the official Xash3D FWGS Android engine.

## Project scope

This repository contains the launcher overlay and reproducible build workflow. It does **not** contain the original Zombie Edition game data or Half-Life retail assets. Users must obtain those files from legitimate sources.

- Native Android launcher (Kotlin)
- Uses the official Xash3D FWGS Android project and native engine
- Checks the Half-Life base data and Zombie Edition game directory
- Starts the mod directly with the correct `-game` argument
- ARM64-first build target

## Game data layout

Place the data under the Xash3D data directory, normally:

```
/storage/emulated/0/xash/
├── valve/
│   ├── pak0.pak
│   └── ...
└── zombie/
    ├── liblist.gam
    └── ...
```

The mod directory is detected by its `liblist.gam` and a directory name containing `zombie`. The launcher allows the data root to be changed in its settings field.

## Build

The GitHub Actions workflow checks out the pinned upstream Xash3D FWGS source, applies this repository's Android launcher overlay, and builds the APK with the upstream Android Gradle project.

Upstream engine: https://github.com/FWGS/xash3d-fwgs  
Pinned upstream revision: `519608b769a895f5aa1a635c5a74ffda0761af2a`

## Licensing

Xash3D FWGS and its third-party dependencies retain their own licenses. Zombie Edition assets and game data are not included. The original mod's license and permissions must be respected; this launcher does not grant permission to redistribute the mod or modified copies.
