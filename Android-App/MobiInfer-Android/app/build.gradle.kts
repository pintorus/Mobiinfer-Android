plugins {
    alias(libs.plugins.android.application)
}

android {
    namespace = "com.mobiinfer.demo"
    compileSdk {
        version = release(36) {
            minorApiLevel = 1
        }
    }
    ndkVersion = "27.0.12077973"

    defaultConfig {
        // `namespace` stays as the Kotlin package (it only names the generated R
        // class). `applicationId` is the real app identity seen by the device and
        // Play Store, so it must not be the `com.example.*` scaffold default.
        applicationId = "com.pintorus.mobiinfer.xiaomi14"
        // minSdk = 24 (Android 7.0) covers ~99% of in-use devices.
        // The native code only requires arm64-v8a (Android 5.0+), and the
        // app itself uses no Android 13+ APIs. The adaptive icon XML is
        // placed under mipmap-anydpi-v26/ so pre-Oreo devices fall back
        // to the WebP icons in mipmap-{m,h,xh,xxh,xxxh}dpi/.
        minSdk = 24
        targetSdk = 36
        versionCode = 28
        versionName = "0.5.9-x14-hybrid"

        // Where UpdateChecker looks for the update manifest. Kept out of the
        // Kotlin source so the endpoint can move without editing code:
        //   ./gradlew assembleRelease -PupdateManifestUrl=https://example/update.json
        resValue(
            "string",
            "update_manifest_url",
            providers.gradleProperty("updateManifestUrl")
                .getOrElse("https://mobiinfer.yiguzhaojin.cn/update.json"),
        )

        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"

        ndk {
            abiFilters.add("arm64-v8a")
        }

    }

    // Release signing config. Credentials live in ~/.gradle/gradle.properties
    // (outside any git repo, only readable by your local mac account).
    // If those properties aren't set the release build still works but produces
    // an unsigned apk - useful e.g. on CI without secrets.
    signingConfigs {
        create("release") {
            val keystorePath = providers.gradleProperty("MINICPMV_KEYSTORE").orNull
            if (!keystorePath.isNullOrBlank()) {
                storeFile = file(keystorePath)
                storePassword = providers.gradleProperty("MINICPMV_KEYSTORE_PASSWORD").orNull
                keyAlias = providers.gradleProperty("MINICPMV_KEY_ALIAS").orNull
                keyPassword = providers.gradleProperty("MINICPMV_KEY_PASSWORD").orNull
            }
            // minSdk is 24, so v2 alone would be enough for every device this
            // ships to - but the release that came before this one was signed
            // with v2+v3, and an update path should not quietly narrow what a
            // package offers. State both rather than inheriting a default.
            enableV2Signing = true
            enableV3Signing = true
        }
    }

    // Required for resValue(...) in defaultConfig: the update manifest endpoint
    // is injected as a string resource instead of being hardcoded in Kotlin.
    buildFeatures {
        resValues = true
    }

    buildTypes {
        debug {
            // Debug builds ship on their own update channel (see update.json's
            // "debug" block); the suffix keeps them distinguishable on-device.
            versionNameSuffix = "-debug"
        }
        release {
            // Keep ProGuard/R8 disabled: the app calls native JNI symbols and
            // shrinking the Kotlin side has no measurable benefit here, while
            // an over-aggressive shrinker is the most common cause of crashes
            // in apps with lots of JNI bindings.
            isMinifyEnabled = false
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
            // Only attach the signing config when the keystore actually exists,
            // so contributors without the secret can still run :assembleRelease
            // (it'll produce an unsigned apk in that case).
            val signingCfg = signingConfigs.getByName("release")
            if (signingCfg.storeFile?.exists() == true) {
                signingConfig = signingCfg
            }
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_11
        targetCompatibility = JavaVersion.VERSION_11
    }
    buildFeatures {
        viewBinding = true
    }

    androidResources {
        noCompress.add("gguf")
        noCompress.add("bin")
    }

    packaging {
        jniLibs {
            // The HTP skel is a Qualcomm DSP6 ELF loaded by the DSP at runtime;
            // the NDK strip step must not touch it.
            keepDebugSymbols.add("**/libggml-htp-*.so")
            // FastRPC resolves the skel as a real file on disk (ADSP_LIBRARY_PATH
            // -> nativeLibraryDir). With extractNativeLibs=false the libs only
            // exist inside the APK and the DSP loader fails with
            // AEE_EUNABLETOLOAD (0x80000406). Force extraction.
            useLegacyPackaging = true
        }
    }
}

dependencies {
    implementation(libs.androidx.core.ktx)
    implementation(libs.androidx.appcompat)
    implementation(libs.material)
    implementation(libs.androidx.constraintlayout)
    implementation(libs.androidx.lifecycle.runtime.ktx)
    implementation(libs.androidx.lifecycle.viewmodel.ktx)
    implementation(libs.androidx.activity.ktx)
    implementation("androidx.coordinatorlayout:coordinatorlayout:1.2.0")
    implementation("androidx.recyclerview:recyclerview:1.3.2")

    // Markdown rendering for AI streaming responses (headings, bold, lists, code, tables, etc.)
    implementation("io.noties.markwon:core:4.6.2")
    implementation("io.noties.markwon:ext-tables:4.6.2")
    implementation("io.noties.markwon:syntax-highlight:4.6.2") {
        // Kotlin already supplies these annotations under the newer artifact.
        exclude(group = "org.jetbrains", module = "annotations-java5")
    }
    annotationProcessor("io.noties:prism4j-bundler:2.0.0")
    testImplementation(libs.junit)
    androidTestImplementation(libs.androidx.junit)
    androidTestImplementation(libs.androidx.espresso.core)
}
