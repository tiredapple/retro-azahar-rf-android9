# Azahar RF

> **This is a personal fork that builds Azahar RF for Android 9 (API 28).** The changes are on the
> [`android9`](https://github.com/tiredapple/retro-azahar-rf-android9/tree/android9) branch; the rest of this README is upstream's.
> Upstream RF needs Android 10. Tested on an HTC 5G Hub (Snapdragon 855 / Adreno 640). Not supported by
> upstream: please don't report problems with this build there.
>
> What the `android9` branch changes:
>
> - `minSdk` 29 → 28 (the NDK then uses emulated TLS), and an API-level check for `StorageVolume.getDirectory()`.
> - adrenotools gets a private temp directory before Android 10 (no memfd), and linkernsbypass takes the
>   linker's namespace functions from `ld-android.so` when `libdl_android.so` is missing
>   (`.ci/patches/linkernsbypass-android9.patch`, applied by CI).
> - `libtc9.so` (`src/android/app/src/main/jni/turnip_compat/`) lets current Turnip builds run on Android 9: it
>   supplies C11 threads, `AHardwareBuffer_isSupported` and atrace, and fills in the ELF TLS descriptors the
>   Android 9 linker leaves empty. A Turnip driver needs its `libsync.so` dependency renamed to `libtc9.so`
>   before it is installed.
> - CI builds only the vanilla APK, on pushes to `android9`. Unlike upstream's releases, these builds don't
>   include a Vulkan driver: the stock Android 9 Qualcomm driver fails to create pipelines, so use Turnip.

**Azahar RF is an experimental fork of Azahar, the Nintendo 3DS emulator. It targets Adreno GPUs only.**

- **Adreno only:** it is made for Android devices with a Qualcomm Adreno GPU. Other GPUs are neither supported nor tested.
- **Experimental:** expect bugs, and things that change from one build to the next.
- **Not an official Azahar release:** please don't report problems with it to the Azahar project.

Builds are on the [Releases](https://github.com/rfandango/azahar-rf/releases) page. They come with a Vulkan driver for Adreno GPUs, based on Mesa's Turnip, and install next to Azahar.

*Azahar RF is not affiliated with or endorsed by Nintendo or the Azahar project.*
