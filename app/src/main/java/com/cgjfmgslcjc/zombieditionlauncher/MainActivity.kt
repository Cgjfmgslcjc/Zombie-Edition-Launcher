package com.cgjfmgslcjc.zombieditionlauncher

import android.content.ActivityNotFoundException
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.net.Uri
import android.os.Bundle
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import com.google.android.material.dialog.MaterialAlertDialogBuilder
import java.io.File

/**
 * Minimal game-first launcher.
 *
 * The launcher does not inspect pak files or original Windows DLLs. It passes
 * the selected data root and the ARM64 libraries packaged in this APK to the
 * separately installed Xash3D activity.
 */
class MainActivity : AppCompatActivity() {
    private lateinit var dataPath: EditText

    private val preferences by lazy { getSharedPreferences(PREFERENCES, MODE_PRIVATE) }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.statusBarColor = BACKGROUND
        window.navigationBarColor = BACKGROUND
        window.decorView.systemUiVisibility = 0
        supportActionBar?.hide()

        dataPath = EditText(this)
        setContentView(createContent())
        dataPath.setText(preferences.getString(KEY_DATA_PATH, DEFAULT_DATA_PATH))
    }

    private fun dp(value: Int): Int = (value * resources.displayMetrics.density + 0.5f).toInt()

    private fun shape(
        color: Int,
        radius: Int,
        strokeColor: Int? = null
    ) = GradientDrawable().apply {
        setColor(color)
        cornerRadius = dp(radius).toFloat()
        strokeColor?.let { setStroke(dp(1), it) }
    }

    private fun text(
        value: String,
        size: Float,
        color: Int,
        bold: Boolean = false
    ) = TextView(this).apply {
        text = value
        textSize = size
        setTextColor(color)
        if (bold) setTypeface(typeface, Typeface.BOLD)
    }

    private fun createContent(): View {
        val scroll = ScrollView(this).apply {
            setBackgroundColor(BACKGROUND)
            isFillViewport = true
            clipToPadding = false
        }
        val page = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(22), dp(26), dp(22), dp(24))
        }

        // Brand header
        val header = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        val emblem = TextView(this).apply {
            text = "Z"
            textSize = 29f
            typeface = Typeface.DEFAULT_BOLD
            gravity = Gravity.CENTER
            setTextColor(BACKGROUND)
            background = shape(ACCENT, 13)
        }
        header.addView(emblem, LinearLayout.LayoutParams(dp(52), dp(52)))
        val brand = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(13), 0, 0, 0)
        }
        brand.addView(text("ZOMBIE EDITION", 19f, TEXT, true))
        brand.addView(text("ANDROID EDITION  ·  1.01", 10f, MUTED, true), LinearLayout.LayoutParams(-2, -2).apply {
            topMargin = dp(4)
        })
        header.addView(brand, LinearLayout.LayoutParams(0, -2, 1f))
        header.addView(text("ARM64", 10f, ACCENT, true))
        page.addView(header)

        // Main feature panel
        val hero = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(dp(22), dp(34), dp(22), dp(30))
            background = GradientDrawable(
                GradientDrawable.Orientation.TL_BR,
                intArrayOf(Color.rgb(34, 43, 37), Color.rgb(17, 23, 22), PANEL)
            ).apply { cornerRadius = dp(18).toFloat() }
        }
        hero.addView(text("SURVIVE THE OUTBREAK", 10f, ACCENT, true).apply {
            letterSpacing = 0.18f
            gravity = Gravity.CENTER
        })
        hero.addView(text("感染已经开始。", 27f, TEXT, true).apply {
            gravity = Gravity.CENTER
        }, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(13) })
        hero.addView(text("HALF-LIFE  /  ZOMBIE EDITION", 11f, MUTED, true).apply {
            gravity = Gravity.CENTER
        }, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(9) })
        page.addView(hero, LinearLayout.LayoutParams(-1, -2).apply {
            topMargin = dp(30)
        })

        // One primary action. It is never disabled by asset-file checks.
        val launch = Button(this).apply {
            text = "开始游戏"
            textSize = 17f
            isAllCaps = false
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(BACKGROUND)
            background = shape(ACCENT, 14)
            minHeight = dp(60)
            setOnClickListener { launchGame() }
        }
        page.addView(launch, LinearLayout.LayoutParams(-1, dp(60)).apply {
            topMargin = dp(20)
        })

        // Data directory settings; no pak0.pak / DLL existence validation.
        val directoryPanel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(16), dp(16), dp(16), dp(16))
            background = shape(PANEL, 14, OUTLINE)
        }
        directoryPanel.addView(text("游戏数据目录", 15f, TEXT, true))
        directoryPanel.addView(text(
            "填写包含 valve 和 zombie 文件夹的 Xash3D 数据根目录。",
            11f, MUTED
        ), LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(6) })

        dataPath.apply {
            setSingleLine(true)
            textSize = 13f
            setTextColor(TEXT)
            setHintTextColor(MUTED)
            hint = DEFAULT_DATA_PATH
            setSelectAllOnFocus(true)
            background = shape(PANEL_INPUT, 10, OUTLINE)
            setPadding(dp(12), 0, dp(12), 0)
            minHeight = dp(48)
        }
        directoryPanel.addView(dataPath, LinearLayout.LayoutParams(-1, dp(48)).apply {
            topMargin = dp(13)
        })

        val save = Button(this).apply {
            text = "保存目录"
            textSize = 13f
            isAllCaps = false
            setTextColor(TEXT)
            background = shape(BUTTON, 10)
            minHeight = dp(46)
            setOnClickListener {
                saveDataPath()
                MaterialAlertDialogBuilder(this@MainActivity)
                    .setMessage("游戏数据目录已保存。")
                    .setPositiveButton("确定", null)
                    .show()
            }
        }
        directoryPanel.addView(save, LinearLayout.LayoutParams(-1, dp(46)).apply {
            topMargin = dp(9)
        })
        page.addView(directoryPanel, LinearLayout.LayoutParams(-1, -2).apply {
            topMargin = dp(22)
        })

        page.addView(text("Xash3D FWGS 引擎需单独安装。", 11f, MUTED).apply {
            gravity = Gravity.CENTER
        }, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(22) })
        page.addView(text("ZOMBIE EDITION  /  COMMUNITY PORT", 9f, DIM, true).apply {
            gravity = Gravity.CENTER
            letterSpacing = 0.1f
        }, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(9) })

        scroll.addView(page, ViewGroup.LayoutParams(-1, -2))
        return scroll
    }

    private fun saveDataPath() {
        preferences.edit()
            .putString(KEY_DATA_PATH, dataPath.text.toString().trim().ifEmpty { DEFAULT_DATA_PATH })
            .apply()
    }

    private fun installedEnginePackage(): String? {
        for (candidate in ENGINE_PACKAGES) {
            try {
                packageManager.getPackageInfo(candidate, 0)
                return candidate
            } catch (_: PackageManager.NameNotFoundException) {
                // Try the next supported Xash3D package name.
            } catch (_: Exception) {
                // Package visibility or package manager errors are handled as unavailable.
            }
        }
        return null
    }

    private fun launchGame() {
        saveDataPath()
        val enginePackage = installedEnginePackage()
        if (enginePackage == null) {
            showLaunchError("没有找到已安装的 Xash3D FWGS。请先安装引擎 APK。")
            return
        }

        val rootPath = dataPath.text.toString().trim().ifEmpty { DEFAULT_DATA_PATH }
        val libraryDirectory = File(applicationInfo.nativeLibraryDir).absolutePath

        try {
            startActivity(Intent().setClassName(enginePackage, ENGINE_ACTIVITY).apply {
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                putExtra("gamedir", MOD_DIRECTORY)
                putExtra("basedir", rootPath)
                putExtra("argv", "-console -log")
                putExtra("gamelibdir", libraryDirectory)
                putExtra("package", packageName)
            })
        } catch (_: ActivityNotFoundException) {
            showLaunchError("Xash3D FWGS 已安装，但没有找到可启动的 XashActivity。")
        } catch (error: Exception) {
            showLaunchError("启动失败：${error.localizedMessage ?: error.javaClass.simpleName}")
        }
    }

    private fun showLaunchError(message: String) {
        MaterialAlertDialogBuilder(this)
            .setTitle("无法启动游戏")
            .setMessage(message)
            .setPositiveButton("确定", null)
            .show()
    }

    companion object {
        private const val PREFERENCES = "zombie_launcher"
        private const val KEY_DATA_PATH = "game_data_path"
        private const val DEFAULT_DATA_PATH = "/storage/emulated/0/xash"
        private const val MOD_DIRECTORY = "zombie"
        private const val ENGINE_ACTIVITY = "su.xash.engine.XashActivity"
        private val ENGINE_PACKAGES = listOf("su.xash.engine", "su.xash.engine.test")

        private const val BACKGROUND = Color.rgb(8, 11, 12)
        private const val PANEL = Color.rgb(18, 24, 23)
        private const val PANEL_INPUT = Color.rgb(25, 32, 31)
        private const val BUTTON = Color.rgb(34, 43, 40)
        private const val OUTLINE = Color.rgb(48, 59, 54)
        private const val ACCENT = Color.rgb(157, 211, 105)
        private const val TEXT = Color.rgb(239, 243, 237)
        private const val MUTED = Color.rgb(157, 169, 159)
        private const val DIM = Color.rgb(105, 119, 109)
    }
}
