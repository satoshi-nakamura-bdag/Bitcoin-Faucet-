plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

val opensslRoot = providers.gradleProperty("opensslRootDir")
    .orElse("${rootProject.projectDir}/../openssl-arm64")
    .get()

android {
    namespace = "org.bitcoinfaucet.wallet"
    compileSdk = 35
    ndkVersion = "27.2.12479018"

    defaultConfig {
        applicationId = "org.bitcoinfaucet.wallet"
        minSdk = 26
        targetSdk = 35
        versionCode = 2
        versionName = "0.2.0"

        ndk {
            abiFilters += listOf("arm64-v8a")
        }

        externalNativeBuild {
            cmake {
                arguments += listOf("-DOPENSSL_ROOT_DIR=$opensslRoot")
                cppFlags += listOf("-std=c++17")
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
}
