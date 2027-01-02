package com.cgjfmgslcjc.zombieditionlauncher

import android.Manifest
import android.content.ActivityNotFoundException
import android.content.Intent
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.os.Bundle
import android.provider.Settings
import android.view.Gravity
import android.view.ViewGroup
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import com.google.android.material.dialog.MaterialAlertDialogBuilder
import java.io.File

/** Standalone launcher. Xash3D FWGS remains a separately installed application. */
class MainActivity : AppCompatActivity() {
    private lateinit var dataPath: EditText
    private lateinit var status: TextView
    private lateinit var launchButton: Button
    private var validRoot: File? = null
    private var validMod: File? = null
    private var gameLibDir: File? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        buildUi()
        dataPath.setText(getPreferences(MODE_PRIVATE).getString(KEY_DATA_PATH, DEFAULT_DATA_PATH))
        refreshStatus()
    }

    override fun onResume() {
        super.onResume()
        if (::status.isInitialized) refreshStatus()
    }

    private fun buildUi() {
        val density = resources.displayMetrics.density
        fun dp(value: Int) = (value * density + 0.5f).toInt()
        val bg = android.graphics.Color.rgb(8, 10, 13)
        val panel = android.graphics.Color.rgb(17, 21, 27)
        val panelRaised = android.graphics.Color.rgb(24, 29, 37)
        val textMain = android.graphics.Color.rgb(239, 243, 248)
        val textMuted = android.graphics.Color.rgb(143, 154, 169)
        val accent = android.graphics.Color.rgb(142, 205, 91)
        val border = android.graphics.Color.rgb(42, 49, 59)

        window.statusBarColor = bg
        window.navigationBarColor = bg
        window.decorView.systemUiVisibility = 0
        supportActionBar?.hide()

        fun rounded(color: Int, radius: Int, stroke: Int = 0): android.graphics.drawable.GradientDrawable =
            android.graphics.drawable.GradientDrawable().apply {
                setColor(color)
                cornerRadius = dp(radius).toFloat()
                if (stroke != 0) setStroke(dp(1), stroke)
            }

        fun label(value: String, size: Float, color: Int, bold: Boolean = false): TextView =
            TextView(this).apply {
                text = value
                textSize = size
                setTextColor(color)
                if (bold) setTypeface(typeface, android.graphics.Typeface.BOLD)
            }

        fun card(parent: LinearLayout, padding: Int = 16): LinearLayout {
            val box = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(dp(padding), dp(padding), dp(padding), dp(padding))
                background = rounded(panel, 15, border)
            }
            parent.addView(box, LinearLayout.LayoutParams(-1, -2).apply {
                bottomMargin = dp(14)
            })
            return box
        }

        fun sectionTitle(parent: LinearLayout, eyebrow: String, title: String) {
            parent.addView(label(eyebrow, 10f, accent, true).apply { letterSpacing = 0.13f })
            parent.addView(label(title, 18f, textMain, true), LinearLayout.LayoutParams(-1, -2).apply {
                topMargin = dp(5)
                bottomMargin = dp(13)
            })
        }

        val scroll = ScrollView(this).apply {
            setBackgroundColor(bg)
            isFillViewport = true
            clipToPadding = false
        }
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(20), dp(24), dp(20), dp(28))
        }

        // Gunmod-inspired dark technical launcher: compact branding, outlined panels,
        // muted metadata and a high-contrast green primary action.
        val brand = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(0, dp(4), 0, dp(22))
        }
        val mark = TextView(this).apply {
            text = "Z"
            textSize = 27f
            setTypeface(typeface, android.graphics.Typeface.BOLD)
            setTextColor(bg)
            gravity = Gravity.CENTER
            background = rounded(accent, 12)
        }
        brand.addView(mark, LinearLayout.LayoutParams(dp(48), dp(48)))
        val brandText = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(12), 0, 0, 0)
        }
        brandText.addView(label("ZOMBIE EDITION", 20f, textMain, true))
        brandText.addView(label("ANDROID GAME LAUNCHER  /  ARM64", 9f, textMuted, true).apply {
            letterSpacing = 0.09f
        }, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(4) })
        brand.addView(brandText, LinearLayout.LayoutParams(0, -2, 1f))
        brand.addView(label("v1.01", 11f, textMuted, true))
        content.addView(brand)

        val hero = card(content, 18)
        hero.addView(label("HALF-LIFE  ·  XASH3D FWGS", 10f, accent, true).apply {
            letterSpacing = 0.12f
        })
        hero.addView(label("重返感染区。", 25f, textMain, true), LinearLayout.LayoutParams(-1, -2).apply {
            topMargin = dp(9)
        })
        hero.addView(label("独立启动器 / 引擎与游戏逻辑分离运行", 12f, textMuted), LinearLayout.LayoutParams(-1, -2).apply {
            topMargin = dp(6)
        })

        val dataCard = card(content)
        sectionTitle(dataCard, "01  /  GAME DATA", "游戏文件")
        dataCard.addView(label("Xash3D 游戏数据根目录", 12f, textMuted, true))
        dataPath = EditText(this).apply {
            setSingleLine(true)
            textSize = 13f
            setTextColor(textMain)
            setHintTextColor(textMuted)
            hint = DEFAULT_DATA_PATH
            setSelectAllOnFocus(true)
            background = rounded(panelRaised, 10, border)
            setPadding(dp(13), 0, dp(13), 0)
            minHeight = dp(50)
        }
        dataCard.addView(dataPath, LinearLayout.LayoutParams(-1, dp(50)).apply {
            topMargin = dp(8)
            bottomMargin = dp(10)
        })
        val checkButton = Button(this).apply {
            text = "检查游戏数据"
            textSize = 13f
            isAllCaps = false
            setTextColor(textMain)
            backgroundTintList = android.content.res.ColorStateList.valueOf(panelRaised)
            setOnClickListener {
                saveDataPath()
                refreshStatus()
            }
        }
        dataCard.addView(checkButton, LinearLayout.LayoutParams(-1, dp(48)))

        val statusCard = card(content)
        sectionTitle(statusCard, "02  /  SYSTEM CHECK", "运行环境")
        status = label("正在检查游戏文件与运行环境…", 12f, textMuted)
        status.setLineSpacing(dp(5).toFloat(), 1f)
        status.setPadding(dp(12), dp(12), dp(12), dp(12))
        status.background = rounded(panelRaised, 10)
        statusCard.addView(status, LinearLayout.LayoutParams(-1, -2))
        status.setOnClickListener { if (!hasStoragePermission()) requestStoragePermission() }

        val engineCard = card(content)
        sectionTitle(engineCard, "03  /  ENGINE", "Xash3D FWGS")
        engineCard.addView(label(
            "引擎作为独立应用安装。启动器负责定位游戏资源，并将 ARM64 游戏逻辑库交给引擎加载。",
            12f, textMuted
        ).apply { setLineSpacing(dp(4).toFloat(), 1f) })
        val engineButton = Button(this).apply {
            text = "安装 / 打开 Xash3D FWGS"
            textSize = 13f
            isAllCaps = false
            setTextColor(textMain)
            backgroundTintList = android.content.res.ColorStateList.valueOf(panelRaised)
            setOnClickListener { openEnginePageOrLaunch() }
        }
        engineCard.addView(engineButton, LinearLayout.LayoutParams(-1, dp(48)).apply {
            topMargin = dp(13)
        })

        launchButton = Button(this).apply {
            text = "▶    启动 ZOMBIE EDITION"
            textSize = 15f
            isAllCaps = false
            setTypeface(typeface, android.graphics.Typeface.BOLD)
            setTextColor(bg)
            backgroundTintList = android.content.res.ColorStateList.valueOf(accent)
            isEnabled = false
            minHeight = dp(58)
            setOnClickListener { launchGame() }
        }
        content.addView(launchButton, LinearLayout.LayoutParams(-1, dp(58)).apply {
            topMargin = dp(2)
            bottomMargin = dp(14)
        })

        val footer = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(0, dp(8), 0, dp(4))
        }
        footer.addView(label("ZOMBIE EDITION  /  COMMUNITY PORT", 9f, textMuted, true).apply {
            letterSpacing = 0.1f
            gravity = Gravity.CENTER
        })
        footer.addView(label("Powered by Xash3D FWGS", 10f, textMuted).apply {
            gravity = Gravity.CENTER
        }, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(5) })
        content.addView(footer)

        scroll.addView(content, ViewGroup.LayoutParams(-1, -2))
        setContentView(scroll)
        title = "Zombie Edition Launcher"
    }

    private fun saveDataPath() {
        getPreferences(MODE_PRIVATE).edit()
            .putString(KEY_DATA_PATH, dataPath.text.toString().trim())
            .apply()
    }

    private fun refreshStatus() {
        if (!::status.isInitialized) return
        if (!hasStoragePermission()) {
            validRoot = null
            validMod = null
            launchButton.isEnabled = false
            status.text = "需要存储权限才能读取游戏目录。点击此处授权。"
            status.setOnClickListener { requestStoragePermission() }
            return
        }

        val root = runCatching { File(dataPath.text.toString().trim()).canonicalFile }.getOrNull()
        if (root == null || !root.isDirectory) {
            showInvalidData("游戏数据目录不存在或不可访问。")
            return
        }
        val valve = File(root, "valve")
        val baseValid = valve.isDirectory &&
            (File(valve, "pak0.pak").isFile || File(valve, "pak1.pak").isFile)
        val mod = File(root, "zombie")
        val modValid = mod.isDirectory &&
            File(mod, "liblist.gam").isFile &&
            File(mod, "dlls/hl.dll").isFile &&
            File(mod, "cl_dlls/client.dll").isFile

        validRoot = if (baseValid && modValid) root else null
        validMod = if (baseValid && modValid) mod else null
        val lines = mutableListOf<String>()
        lines += if (baseValid) "✓ Half-Life 基础资源已找到" else "✗ 缺少 valve/pak0.pak（或 pak1.pak）"
        lines += if (modValid) "✓ Zombie Edition 1.01 数据已找到" else "✗ Zombie Edition 数据不完整"
        lines += "目录：${root.absolutePath}"
        val dllStatus = if (modValid) "已找到（不可直接加载）" else "未找到"
        lines += "原版 Windows x86 DLL：$dllStatus"
        gameLibDir = findGameCodeLibraryDir()
        val libsReady = gameLibDir != null
        lines += if (libsReady) "✓ Android ARM64 游戏逻辑库已安装" else "✗ Android ARM64 游戏逻辑库尚未安装"
        lines += if (isEngineInstalled()) "✓ Xash3D FWGS 引擎已安装" else "✗ 尚未安装 Xash3D FWGS 引擎"
        status.text = lines.joinToString("\n")
        status.setOnClickListener(null)
        launchButton.isEnabled = baseValid && modValid && isEngineInstalled() && libsReady
    }

    private fun showInvalidData(message: String) {
        validRoot = null
        validMod = null
        launchButton.isEnabled = false
        status.text = message
    }

    /**
     * Prefer the regular Xash3D package, but accept the separately installed
     * .test build as well. Package visibility is declared in AndroidManifest.
     */
    private fun installedEnginePackage(): String? {
        val candidates = listOf(TEST_ENGINE_PACKAGE, ENGINE_PACKAGE)
        return candidates.firstOrNull { packageName ->
            try {
                packageManager.getPackageInfo(packageName, 0)
                true
            } catch (_: PackageManager.NameNotFoundException) {
                false
            } catch (_: Exception) {
                false
            }
        }
    }

    private fun isEngineInstalled(): Boolean = installedEnginePackage() != null

    private fun findGameCodeLibraryDir(): File? {
        // Game-code .so files are packaged in this launcher APK. Xash3D
        // remains a separate app and loads them through XASH3D_GAMELIBDIR.
        val dir = File(applicationInfo.nativeLibraryDir)
        return if (File(dir, "libhl_android_arm64.so").isFile && File(dir, "libclient_android_arm64.so").isFile) dir else null
    }

    private fun openEnginePageOrLaunch() {
        if (isEngineInstalled()) {
            launchEngineOnly()
            return
        }
        MaterialAlertDialogBuilder(this)
            .setTitle("需要安装 Xash3D FWGS")
            .setMessage("Zombie Edition Launcher 不包含引擎。请先安装独立的 Xash3D FWGS Android APK。")
            .setPositiveButton("打开官方项目") { _, _ ->
                startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(ENGINE_URL)))
            }
            .setNegativeButton(android.R.string.cancel, null)
            .show()
    }

    private fun launchEngineOnly() {
        val enginePackage = installedEnginePackage() ?: run {
            showEngineMissing()
            return
        }
        try {
            startActivity(Intent().setClassName(enginePackage, ENGINE_ACTIVITY).apply {
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                putExtra("gamedir", "valve")
                putExtra("basedir", validRoot?.absolutePath ?: DEFAULT_DATA_PATH)
                putExtra("argv", "-console -log")
            })
        } catch (_: ActivityNotFoundException) {
            showEngineMissing()
        }
    }

    private fun launchGame() {
        val root = validRoot ?: return
        val mod = validMod ?: return
        val libs = gameLibDir ?: findGameCodeLibraryDir()
        if (!isEngineInstalled()) {
            showEngineMissing()
            return
        }
        if (libs == null) {
            MaterialAlertDialogBuilder(this)
                .setTitle("缺少 Android ARM64 游戏逻辑库")
                .setMessage("当前启动器 APK 中应包含 libhl_android_arm64.so 和 libclient_android_arm64.so；请重新安装完整版本。")
                .setPositiveButton(android.R.string.ok, null)
                .show()
            return
        }
        // Xash3D's exported XashActivity accepts these extras. The engine app
        // and this launcher remain separate installed packages.
        val enginePackage = installedEnginePackage() ?: run {
            showEngineMissing()
            return
        }
        try {
            // Match the proven Gunmod launcher contract:
            // XashActivity maps the "gamedir" extra directly to XASH3D_GAME.
            // This must be the actual mod directory, not the base Half-Life
            // directory. Zombie's gameinfo.txt/liblist.gam declares its
            // shared base assets (valve) to the engine.
            // Keep argv free of "-game": it would override the selected game.
            // The Android loader resolves our ARM64 game-code libraries via
            // XASH3D_GAMELIBDIR (gamelibdir), as in the Gunmod launcher.
            val args = listOf("-console", "-log").joinToString(" ")
            startActivity(Intent().setClassName(enginePackage, ENGINE_ACTIVITY).apply {
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                putExtra("gamedir", mod.name)
                putExtra("basedir", root.absolutePath)
                putExtra("argv", args)
                putExtra("gamelibdir", libs.absolutePath)
                putExtra("package", packageName)
            })
        } catch (_: ActivityNotFoundException) {
            showEngineMissing()
        }
    }

    private fun showEngineMissing() {
        MaterialAlertDialogBuilder(this)
            .setTitle("无法启动引擎")
            .setMessage("未找到可启动的 Xash3D FWGS。请确认官方引擎 APK 已安装。")
            .setPositiveButton(android.R.string.ok, null)
            .show()
    }

    private fun hasStoragePermission(): Boolean {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            return Environment.isExternalStorageManager()
        }
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.M) return true
        return ContextCompat.checkSelfPermission(
            this, Manifest.permission.READ_EXTERNAL_STORAGE
        ) == PackageManager.PERMISSION_GRANTED
    }

    private fun requestStoragePermission() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try {
                startActivity(
                    Intent(
                        Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                        Uri.parse("package:" + packageName)
                    )
                )
            } catch (_: Exception) {
                startActivity(Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION))
            }
        } else if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            requestPermissions(
                arrayOf(
                    Manifest.permission.READ_EXTERNAL_STORAGE,
                    Manifest.permission.WRITE_EXTERNAL_STORAGE
                ),
                REQUEST_STORAGE
            )
        }
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == REQUEST_STORAGE) refreshStatus()
    }

    companion object {
        private const val KEY_DATA_PATH = "game_data_path"
        private const val DEFAULT_DATA_PATH = "/storage/emulated/0/xash"
        private const val REQUEST_STORAGE = 4102
        private const val ENGINE_PACKAGE = "su.xash.engine"
        private const val TEST_ENGINE_PACKAGE = "su.xash.engine.test"
        private const val ENGINE_ACTIVITY = "su.xash.engine.XashActivity"
        private const val ENGINE_URL = "https://github.com/FWGS/xash3d-fwgs/releases"
    }
}
