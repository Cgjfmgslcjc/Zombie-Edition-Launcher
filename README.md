# Zombie Edition Launcher

独立 Android 启动器，调用另行安装的 Xash3D FWGS 引擎启动 Half-Life: Zombie Edition。

## 应用结构

只有两个需要安装的 Android 应用：

- **Zombie Edition Launcher**：检测游戏数据、管理启动参数，并在自身 APK 中携带 ARM64 游戏逻辑库。
- **Xash3D FWGS**：独立安装的引擎 APK，负责 SDL、渲染、输入和 GoldSrc 运行时。

启动器不编译、不打包、不复制 Xash3D 引擎。它调用官方引擎 APK 的
`su.xash.engine.XashActivity`，遵循 Gunmod 的 XashActivity 启动约定，但按 Zombie Edition 的实际目录结构设置：
`gamedir=zombie` 直接选择要启动的模组目录；`basedir` 指向包含
`valve/` 和 `zombie/` 的用户数据根目录。Zombie 目录中的
`gameinfo.txt` 或 `liblist.gam` 负责声明基础资源目录（例如 `basedir valve`
或相应的 fallback 配置）。`gamelibdir` 指向启动器 APK 的
`nativeLibraryDir`，`package` 为启动器自身包名。Android 引擎加载器
通过 `XASH3D_GAMELIBDIR` 查找 ARM64 游戏逻辑库；不额外传入 `-game`、
`-dll` 或 `-clientlib` 参数覆盖游戏选择及库加载。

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

启动器检查基础资源及 Zombie Edition 原始文件。原始 DLL 是 Windows PE32 x86 文件，
不能在 Android ARM64 上直接加载。Android 游戏逻辑库在构建启动器时由 NDK 重新编译，
不会把原始 DLL 改名冒充为 SO。

## Build

```sh
gradle :app:assembleRelease
```

构建目标仅为 `arm64-v8a`。CMake 会在配置阶段下载 FWGS portable HLSDK
的 `mobile_hacks` 分支，因此构建环境需要访问 GitHub。

GitHub Actions 构建一个包含启动器和 ARM64 游戏逻辑库的 APK，产物名称为
`Zombie-Edition-Launcher`。Xash3D 引擎仍需单独安装。

## Reverse engineering and native port

See [initial DLL analysis](reverse-engineering/INITIAL_ANALYSIS.md),
[human-to-zombie conversion findings](reverse-engineering/ZOMBIE_CONVERSION.md),
the [fast-zombie disassembly notes](reverse-engineering/FAST_ZOMBIE.md),
and [native port status](native/README.md).

The original DLLs are behavioral references. The Android libraries are rebuilt
against portable GoldSrc interfaces; renaming the Windows DLLs is not a valid port.

## Licensing

Xash3D FWGS and the portable HLSDK retain their respective licenses. The original
mod's assets and binaries are not bundled into this repository. Users must obtain
and use the original game/mod data lawfully. Review upstream HLSDK source-file
license notices before redistribution or commercial use.
