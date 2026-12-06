#!/bin/bash -ex

export NDK_CCACHE=$(which ccache)

if [ ! -z "${ANDROID_KEYSTORE_B64}" ]; then
    export ANDROID_KEYSTORE_FILE="${GITHUB_WORKSPACE}/ks.jks"
    base64 --decode <<< "${ANDROID_KEYSTORE_B64}" > "${ANDROID_KEYSTORE_FILE}"
fi

# Android 9: libdl_android.so doesn't exist there, take the loader symbols from ld-android.so
git -C externals/libadrenotools/lib/linkernsbypass apply "${GITHUB_WORKSPACE}/.ci/patches/linkernsbypass-android9.patch"

# Fail fast if libtc9.so doesn't compile (the full build takes ~45 minutes)
NDK_CLANG="${ANDROID_NDK_LATEST_HOME:-$ANDROID_NDK_HOME}/toolchains/llvm/prebuilt/linux-x86_64/bin/clang"
"$NDK_CLANG" --target=aarch64-linux-android28 -shared -fPIC -O2 -Wall -fvisibility=hidden     src/android/app/src/main/jni/turnip_compat/*.c -o /tmp/libtc9.so -lsync -lnativewindow -llog

cd src/android
chmod +x ./gradlew

if [[ "$TARGET" == "googleplay" ]]; then
    ./gradlew assembleGooglePlayRelease
    ./gradlew bundleGooglePlayRelease
else
    ./gradlew assembleVanillaRelease
    ./gradlew copyBundleVanillaRelease # copies the APK to build/bundle (bundle step skipped)
fi

ccache -s -v

if [ ! -z "${ANDROID_KEYSTORE_B64}" ]; then
    rm "${ANDROID_KEYSTORE_FILE}"
fi
