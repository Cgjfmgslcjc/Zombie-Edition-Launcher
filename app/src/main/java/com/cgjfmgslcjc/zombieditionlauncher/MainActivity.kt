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
        fun dp(value: Int) = (value * density).toInt()
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(24), dp(28), dp(24), dp(24))
            layoutParams = ViewGroup.LayoutParams(-1, -2)
        }
        content.addView(TextView(this).apply {
            text = "ZOMBIE EDITION"
            textSize = 29f
            setTypeface(typeface, android.graphics.Typeface.BOLD)
            gravity = Gravity.CENTER
        }, LinearLayout.LayoutParams(-1, -2))
        content.addView(TextView(this).apply {
            text = "STANDALONE GAME LAUNCHER"
            textSize = 12f
            gravity = Gravity.CENTER
            alpha = 0.7f
            setPadding(0, dp(8), 0, dp(28))
        })
        content.addView(TextView(this).apply {
            text = "Xash3D 游戏数据根目录"
            textSize = 16f
        })
        dataPath = EditText(this).apply {
            setSingleLine(true)
            textSize = 14f
            hint = DEFAULT_DATA_PATH
            setSelectAllOnFocus(true)
        }
        content.addView(dataPath, LinearLayout.LayoutParams(-1, dp(52)))
        content.addView(Button(this).apply {
            text = "检查游戏数据"
            setOnClickListener {
                saveDataPath()
                refreshStatus()
            }
        }, LinearLayout.LayoutParams(-1, dp(50)))
        status = TextView(this).apply {
            textSize = 14f
            setPadding(0, dp(18), 0, dp(18))
        }
        content.addView(status)
        content.addView(Button(this).apply {
            text = "安装 / 打开 Xash3D FWGS"
            setOnClickListener { openEnginePageOrLaunch() }
        }, LinearLayout.LayoutParams(-1, dp(50)))
        launchButton = Button(this).apply {
            text = "启动 Zombie Edition"
            textSize = 17f
            isEnabled = false
            setOnClickListener { launchGame() }
        }
        content.addView(launchButton, LinearLayout.LayoutParams(-1, dp(58)))
        content.addView(TextView(this).apply {
            text = "启动器与 Xash3D 引擎是独立应用。原版 Windows DLL 不能直接在 Android 上加载，必须安装适配 Android ARM64 的游戏逻辑库。"
            textSize = 12f
            alpha = 0.7f
            setPadding(0, dp(24), 0, 0)
        })
        setContentView(ScrollView(this).apply { addView(content) })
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

    private fun isEngineInstalled(): Boolean = try {
        packageManager.getPackageInfo(ENGINE_PACKAGE, 0)
        true
    } catch (_: PackageManager.NameNotFoundException) {
        false
    }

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
        try {
            startActivity(Intent().setClassName(ENGINE_PACKAGE, ENGINE_ACTIVITY).apply {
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
        try {
            val serverLibrary = File(libs, "libhl_android_arm64.so")
            val clientLibrary = File(libs, "libclient_android_arm64.so")
            val args = listOf(
                "-game", mod.name,
                "-dll", serverLibrary.absolutePath,
                "-clientlib", clientLibrary.absolutePath,
                "-console", "-log"
            ).joinToString(" ")
            startActivity(Intent().setClassName(ENGINE_PACKAGE, ENGINE_ACTIVITY).apply {
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                putExtra("gamedir", mod.name)
                putExtra("basedir", root.absolutePath)
                putExtra("argv", args)
                putExtra("gamelibdir", libs.absolutePath)
                putExtra("package", packageName)
                putExtra("usevolume", false)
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
        private const val ENGINE_ACTIVITY = "su.xash.engine.XashActivity"
        private const val ENGINE_URL = "https://github.com/FWGS/xash3d-fwgs/releases"
    }
}
