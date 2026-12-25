package su.xash.engine

import android.Manifest
import android.app.Activity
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

/**
 * Small dedicated launcher for Zombie Edition.
 *
 * The actual renderer and game runtime remain in the upstream XashActivity;
 * this activity only validates the user's data directory and starts the game.
 */
class ZombieLauncherActivity : AppCompatActivity() {
    private lateinit var dataPath: EditText
    private lateinit var status: TextView
    private lateinit var launchButton: Button

    private var detectedMod: File? = null
    private var detectedGameInfo: File? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        buildUi()
        dataPath.setText(
            getPreferences(MODE_PRIVATE).getString(KEY_DATA_PATH, DEFAULT_DATA_PATH)
        )
        refreshStatus()
    }

    override fun onResume() {
        super.onResume()
        refreshStatus()
    }

    private fun buildUi() {
        val density = resources.displayMetrics.density
        fun dp(value: Int) = (value * density).toInt()

        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(24), dp(28), dp(24), dp(24))
            layoutParams = ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT
            )
        }

        val title = TextView(this).apply {
            text = "ZOMBIE EDITION"
            textSize = 28f
            setTypeface(typeface, android.graphics.Typeface.BOLD)
            gravity = Gravity.CENTER
        }
        content.addView(title, LinearLayout.LayoutParams(-1, -2))

        val subtitle = TextView(this).apply {
            text = "HALF-LIFE · XASH3D FWGS"
            textSize = 13f
            gravity = Gravity.CENTER
            alpha = 0.72f
            setPadding(0, dp(8), 0, dp(28))
        }
        content.addView(subtitle)

        content.addView(TextView(this).apply {
            text = "游戏数据目录"
            textSize = 16f
        })

        dataPath = EditText(this).apply {
            singleLine = true
            textSize = 14f
            hint = "/storage/emulated/0/xash"
            setSelectAllOnFocus(true)
        }
        content.addView(dataPath, LinearLayout.LayoutParams(-1, dp(52)))

        val checkButton = Button(this).apply {
            text = "检查游戏数据"
            setOnClickListener {
                saveDataPath()
                refreshStatus()
            }
        }
        content.addView(checkButton, LinearLayout.LayoutParams(-1, dp(52)))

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
            text = "需要合法取得的 Half-Life 基础资源及 Zombie Edition 原始数据。启动器不包含游戏资源。"
            textSize = 12f
            alpha = 0.65f
            setPadding(0, dp(24), 0, 0)
        })

        val scroll = ScrollView(this).apply {
            addView(content)
        }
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

        if (!hasStorageAccess()) {
            detectedMod = null
            detectedGameInfo = null
            launchButton.isEnabled = false
            status.text = "需要存储访问权限，才能读取 Xash3D 游戏目录。"
            status.setOnClickListener { requestStorageAccess() }
            return
        }

        val root = File(dataPath.text.toString().trim()).canonicalFile
        val valve = File(root, "valve")
        val baseValid = valve.isDirectory &&
            (File(valve, "pak0.pak").isFile || File(valve, "pak1.pak").isFile)

        val mod = findZombieMod(root)
        detectedMod = mod?.first
        detectedGameInfo = mod?.second

        val lines = mutableListOf<String>()
        lines += if (baseValid) "✓ Half-Life 基础资源：已找到" else "✗ Half-Life 基础资源：未找到"
        lines += if (mod != null) {
            "✓ Zombie Edition：${mod.first.name}"
        } else {
            "✗ Zombie Edition：未找到包含 liblist.gam 的僵尸模组目录"
        }

        status.text = lines.joinToString("\n")
        status.setOnClickListener(null)
        launchButton.isEnabled = baseValid && mod != null
    }

    private fun findZombieMod(root: File): Pair<File, File>? {
        if (!root.isDirectory) return null
        val candidates = root.listFiles()?.filter { it.isDirectory } ?: return null
        val zombieDirs = candidates.filter {
            it.name.contains("zombie", ignoreCase = true)
        }
        for (dir in zombieDirs) {
            val info = Game.checkIfGamedir(dir)
            if (info != null) return dir to info
        }
        return null
    }

    private fun launchZombieEdition() {
        if (!hasStorageAccess()) {
            requestStorageAccess()
            return
        }
        saveDataPath()
        refreshStatus()

        val modDir = detectedMod ?: return
        val gameInfo = detectedGameInfo ?: return
        val root = File(dataPath.text.toString().trim()).canonicalFile

        try {
            // Reuse the upstream game's own launch path. It handles the -game
            // argument, XASH3D_BASEDIR, and game-library lookup/download.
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

    private fun hasStorageAccess(): Boolean {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            Environment.isExternalStorageManager()
        } else {
            ContextCompat.checkSelfPermission(
                this, Manifest.permission.READ_EXTERNAL_STORAGE
            ) == PackageManager.PERMISSION_GRANTED
        }
    }

    private fun requestStorageAccess() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try {
                startActivity(
                    Intent(
                        Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                        Uri.parse("package:$packageName")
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
