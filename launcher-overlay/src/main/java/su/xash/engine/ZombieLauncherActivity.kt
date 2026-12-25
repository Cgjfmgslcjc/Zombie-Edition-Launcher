package su.xash.engine

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Environment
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
import su.xash.engine.model.Game
import java.io.File

/** Dedicated launcher. The actual runtime remains the upstream XashActivity. */
class ZombieLauncherActivity : AppCompatActivity() {
    private lateinit var dataPath: EditText
    private lateinit var status: TextView
    private lateinit var launchButton: Button
    private var detectedMod: File? = null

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
            textSize = 28f
            setTypeface(typeface, android.graphics.Typeface.BOLD)
            gravity = Gravity.CENTER
        }, LinearLayout.LayoutParams(-1, -2))
        content.addView(TextView(this).apply {
            text = "HALF-LIFE · XASH3D FWGS"
            textSize = 13f
            gravity = Gravity.CENTER
            alpha = 0.72f
            setPadding(0, dp(8), 0, dp(28))
        })

        content.addView(TextView(this).apply {
            text = "游戏数据目录"
            textSize = 16f
        })
        dataPath = EditText(this).apply {
            singleLine = true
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
        }, LinearLayout.LayoutParams(-1, dp(52)))

        status = TextView(this).apply {
            textSize = 14f
            setPadding(0, dp(18), 0, dp(18))
        }
        content.addView(status)

        launchButton = Button(this).apply {
            text = "启动 Zombie Edition"
            textSize = 17f
            isEnabled = false
            setOnClickListener { launchZombieEdition() }
        }
        content.addView(launchButton, LinearLayout.LayoutParams(-1, dp(58)))

        content.addView(TextView(this).apply {
            text = "启动器不包含游戏资源。请使用合法取得的 Half-Life 基础资源及 Zombie Edition 数据。"
            textSize = 12f
            alpha = 0.65f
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

        if (!hasStorageAccess()) {
            detectedMod = null
            launchButton.isEnabled = false
            status.text = "需要存储访问权限，才能读取 Xash3D 游戏目录。点击此处授权。"
            status.setOnClickListener { requestStorageAccess() }
            return
        }

        val root = File(dataPath.text.toString().trim()).canonicalFile
        val valve = File(root, "valve")
        val baseValid = valve.isDirectory &&
            (File(valve, "pak0.pak").isFile || File(valve, "pak1.pak").isFile)

        detectedMod = findZombieMod(root)
        val lines = mutableListOf<String>()
        lines += if (baseValid) "✓ Half-Life 基础资源：已找到" else "✗ Half-Life 基础资源：未找到"
        lines += if (detectedMod != null) {
            "✓ Zombie Edition 数据目录：" + detectedMod!!.name
        } else {
            "✗ Zombie Edition：未找到 zombie 目录或对应游戏文件"
        }
        lines += "目录：" + root.absolutePath

        status.text = lines.joinToString("\n")
        status.setOnClickListener(null)
        launchButton.isEnabled = baseValid && detectedMod != null
    }

    private fun findZombieMod(root: File): File? {
        if (!root.isDirectory) return null
        return root.listFiles()
            ?.filter { it.isDirectory && it.name.contains("zombie", ignoreCase = true) }
            ?.firstOrNull { dir ->
                File(dir, "dlls/hl.dll").isFile ||
                    File(dir, "cl_dlls/client.dll").isFile ||
                    File(dir, "liblist.gam").isFile
            }
    }

    private fun launchZombieEdition() {
        if (!hasStorageAccess()) {
            requestStorageAccess()
            return
        }
        saveDataPath()
        refreshStatus()

        val modDir = detectedMod ?: return
        val gameInfo = File(modDir, "liblist.gam").takeIf { it.isFile }
            ?: File(cacheDir, "zombie-edition-liblist.gam").apply {
                // Metadata stays in the app cache; the original mod directory is untouched.
                writeText("game \"Zombie Edition\"\ntitle \"Zombie Edition\"\n")
            }

        try {
            // Reuse Xash3D FWGS' own game-library lookup and launch pipeline.
            val game = Game(this, modDir, gameInfo)
            game.defaultGameDir = "valve"
            game.startEngine(this)
        } catch (error: Exception) {
            MaterialAlertDialogBuilder(this)
                .setTitle("启动失败")
                .setMessage(error.message ?: error.javaClass.simpleName)
                .setPositiveButton(android.R.string.ok, null)
                .show()
        }
    }

    private fun hasStorageAccess(): Boolean =
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            Environment.isExternalStorageManager()
        } else {
            ContextCompat.checkSelfPermission(
                this, Manifest.permission.READ_EXTERNAL_STORAGE
            ) == PackageManager.PERMISSION_GRANTED
        }

    private fun requestStorageAccess() {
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
        } else {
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
    }
}
