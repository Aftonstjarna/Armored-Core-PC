# Android (`arm64-v8a`)

This Gradle project builds `libmain.so` via NDK + CMake (`-DAC_PIE=ON -DAC_FETCH_SDL3=ON -DAC_INSTALLER_GUI=OFF`) and packages it with SDL3's `SDLActivity`.

## Requirements

- Android SDK (`compileSdk 37`, `minSdk 26`, CMake `3.22.1`) and NDK `29.0.14206865`
- JDK 21 (builds Java 17 bytecode)
- Gradle wrapper (`./gradlew`, Gradle `9.9.4` / AGP `9.5.3`)
- Rust toolchain with the Android target installed:
  ```sh
  rustup target add aarch64-linux-android
  ```
- Python 3 (for build-time `gen_ram_syms.py` and `ac1_pie_transform.py`)

## Build

From `android/`:

```sh
./gradlew assembleDebug
```

Optional Gradle properties:

- `-PacEmbedInstaller=OFF`: omit the headless Rust `ac_disc` library (requires manually placed extracted assets under `<app external files>/assets/ac1/`).
- `-PacCargoOffline=ON`: pass `--offline` to Cargo when crate deps are already cached.
- `-PacSdl3SrcDir=/path/to/SDL`: reuse a local SDL3 checkout (defaults to `../build/android-sdl3` if present, avoiding FetchContent network downloads and providing SDL3's Java sources immediately).
- `-PacSdl3JavaDir=/path/to/SDL/android-project/app/src/main/java`: override the SDL3 Java source directory directly.

Install and inspect logs:

```sh
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb logcat -s AC1
```

## First Run & Storage

- On first launch with no disc image or extracted assets, `AcActivity` asks you to pick **Modern (Recommended)** or **Original** settings and select a single-file `.chd` (recommended), `.iso`, or `.bin` image through the system file picker.
- After importing the base disc (or anytime later from the Back menu via **Install Locale Pack**), you can install a Japanese retail disc, a PT-BR fan translation disc (`.chd`, `.bin`, or `.iso`), or an UNDUB `.xdelta` patch into `assets/ac1/locale/`.
- Saves, `settings.ini`, `ac1.log`, imported discs (`disc/`), and optional `assets/ac1/`, `music/`, and `emblems/` folders are stored in the app's external files directory (`Android/data/io.github.aftonstjarna.ac1/files/`).

## Touch Controls & Back Menu

- On-screen controls use the vendored [RetroTouch](https://github.com/Andiweli/RetroTouch) `1.0.0-beta.14` library (`app/libs/retrotouch.aar`, MIT license; see `app/libs/RETROTOUCH_NOTICES.txt`), mounted above SDL's surface.
- Tap the on-screen gear icon (or choose **Edit Touch Layout** from the Back menu) to move, resize, add, remove, adjust opacity, or switch between the `PS1` icon skin and `LABELS` skin. Layouts persist across launches.
- Press Android Back (or back-swipe) to open the pause/settings overlay (`Touch Controls`: `Auto`/`On`/`Off`, `Right-Screen Look`, `Touch Haptics`, `Edit Touch Layout`, `Reset Touch Layout`, `Install Locale Pack`, `Disconnect LAN`, and `Exit Game`).
