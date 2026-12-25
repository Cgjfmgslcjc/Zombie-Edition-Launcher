#!/usr/bin/env python3
"""Apply the Zombie Edition launcher overlay to a clean Xash3D FWGS checkout."""
from pathlib import Path
import re
import shutil
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: apply_overlay.py <xash3d-fwgs-checkout>")

repo = Path(__file__).resolve().parents[1]
engine = Path(sys.argv[1]).resolve()
app = engine / "android" / "app"
if not (app / "src/main/AndroidManifest.xml").is_file():
    raise SystemExit(f"Not an Xash3D FWGS Android checkout: {engine}")

source = repo / "launcher-overlay/src/main/java/su/xash/engine/ZombieLauncherActivity.kt"
destination = app / "src/main/java/su/xash/engine/ZombieLauncherActivity.kt"
destination.parent.mkdir(parents=True, exist_ok=True)
shutil.copy2(source, destination)

manifest_path = app / "src/main/AndroidManifest.xml"
manifest = manifest_path.read_text(encoding="utf-8")
main_activity = re.compile(
    r'\s*<activity\s+android:name="\.MainActivity".*?</activity>',
    re.DOTALL,
)
replacement = '''
        <activity
            android:name=".MainActivity"
            android:exported="false" />
        <activity
            android:name=".ZombieLauncherActivity"
            android:exported="true">
            <intent-filter>
                <action android:name="android.intent.action.MAIN" />
                <category android:name="android.intent.category.LAUNCHER" />
            </intent-filter>
        </activity>'''
manifest, count = main_activity.subn(replacement, manifest, count=1)
if count != 1:
    raise SystemExit("Could not locate the upstream MainActivity launcher declaration")
manifest_path.write_text(manifest, encoding="utf-8")

gradle_path = app / "build.gradle.kts"
gradle = gradle_path.read_text(encoding="utf-8")
gradle, count = re.subn(
    r'applicationId\s*=\s*"su\.xash\.engine"',
    'applicationId = "com.cgjfmgslcjc.zombieditionlauncher"',
    gradle,
    count=1,
)
if count != 1:
    raise SystemExit("Could not locate the upstream applicationId")
gradle, count = re.subn(
    r'setOf\("armeabi-v7a", "arm64-v8a", "x86"\)',
    'setOf("arm64-v8a")',
    gradle,
    count=1,
)
if count != 1:
    raise SystemExit("Could not restrict the native build to ARM64")
gradle_path.write_text(gradle, encoding="utf-8")

strings_path = app / "src/main/res/values/strings.xml"
strings = strings_path.read_text(encoding="utf-8")
strings = re.sub(
    r'<string\s+name="app_name"[^>]*>.*?</string>',
    '<string name="app_name">Zombie Edition Launcher</string>',
    strings,
    count=1,
    flags=re.DOTALL,
)
strings_path.write_text(strings, encoding="utf-8")

print("Zombie Edition launcher overlay applied.")
