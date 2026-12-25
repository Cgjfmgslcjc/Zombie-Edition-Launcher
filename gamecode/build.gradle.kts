plugins {
    id("com.android.application")
}
android {
    namespace = "com.cgjfmgslcjc.zombiedition.gamecode"
    compileSdk = 35
    defaultConfig {
        applicationId = "com.cgjfmgslcjc.zombiedition.gamecode"
        minSdk = 23
        targetSdk = 35
        versionCode = 1
        versionName = "0.1.0"
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake { cppFlags += listOf("-std=c++14") }
        }
    }
    externalNativeBuild {
        cmake {
            path = file("../native/CMakeLists.txt")
            version = "3.22.1"
        }
    }
    packaging { jniLibs { useLegacyPackaging = false } }
    buildTypes { release { isMinifyEnabled = false } }
}
