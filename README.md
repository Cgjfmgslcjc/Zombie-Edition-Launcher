# Zombie Edition Launcher

独立 Android 启动器，调用另行安装的 Xash3D FWGS 引擎启动 Half-Life: Zombie Edition。

## 应用结构

- **Zombie Edition Launcher**：负责检测游戏数据、管理启动参数，并通过 Android Intent 启动引擎。
- **Xash3D FWGS**：独立安装的引擎 APK，负责 SDL、渲染、输入和 GoldSrc 运行时。
- **Zombie Edition Game Code**：独立 Android APK，提供 ARM64 的 `libhl.so` 和 `libclient.so`。
- **游戏数据**：用户自行准备的 Half-Life 基础资源和 Zombie Edition 原始资源。

启动器不编译、不打包、不复制 Xash3D 引擎。它调用官方引擎 APK 的 `su.xash.engine.XashActivity`，传入 `basedir`、`gamedir`、`argv` 和外部游戏逻辑库目录。

## 游戏数据目录

默认根目录：`/storage/emulated/0/xash`

```text
xash/
├── valve/
│   ├── pak0.pak
│   └── ...
└── zombie/
    ├── liblist.gam
    ├── dlls/hl.dll
    ├── cl_dlls/client.dll
    ├── maps/
    ├── models/
    ├── sprites/
    └── sound/
```

启动器检查基础资源及 Zombie Edition 原始文件。原始 DLL 是 Windows PE32 x86 文件，不能在 Android ARM64 上直接加载。Android 游戏逻辑由独立 Game Code APK 提供。

## Build

- Launcher APK：`gradle :app:assembleRelease`
- Game Code APK（ARM64）：`gradle :gamecode:assembleRelease`
- Both: `gradle :app:assembleRelease :gamecode:assembleRelease`

GitHub Actions builds both packages and publishes them as the `Zombie-Edition-Android` artifact.

## Reverse engineering and native port

See [initial DLL analysis](reverse-engineering/INITIAL_ANALYSIS.md), [human-to-zombie conversion findings](reverse-engineering/ZOMBIE_CONVERSION.md), and [native port status](native/README.md).

The original DLLs are behavioral references. The Android libraries are rebuilt against the portable GoldSrc interfaces; renaming the Windows DLLs is not a valid port.

## Licensing

Xash3D FWGS and the portable HLSDK retain their respective licenses. The original mod's assets and binaries are not bundled into this repository. Users must obtain and use the original game/mod data lawfully. Review upstream HLSDK source-file license notices before redistribution or commercial use.
