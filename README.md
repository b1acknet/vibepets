[**EN**] [[RU](README_ru.md)] [[Download](https://github.com/b1acknet/vibepets/releases/latest)]

<div align="center">

<img src="packaging/vibepets.png" alt="Vibe Pets" width="120" />

# Vibe Pets

**Relaxing on screen pad.**

</div>

Vibe Pets is an animated desktop companion for **Linux, Windows, and macOS**. Give your pet a look, choose how it reacts to clicks, and let it loose on your screen.

---

## ✨ Overview

The editor opens on first launch. Click the preview to test your pet’s reaction, then choose **Save**. Next time, your pet will appear directly on the desktop.

## 🧩 Features

- **Appearance** — pick a shape, color, eyes, and texture or try a random look.
- **Movement** — drag your pet between screens, toss it, and catch it on the rebound.
- **Pinning** — give your pet a favorite spot. It remembers the position across restarts.
- **Sleep** — leave your pet alone for 80 seconds and it will drift off.

## 🛠 Tech stack

| Component | Technology |
|---|---|
| Application | C++17, Qt 6 Widgets |
| Graphics | Qt SVG, WebP |
| Data and settings | JSON, INI |
| Build | qmake, make |

## 🌐 Interface language

On startup, Vibe Pets uses the first language in `QLocale::system().uiLanguages()`, falling back to the system locale if the list is empty. On Linux, a nonempty `LC_ALL` overrides the list, including `LANGUAGE`. Slavic languages select Russian and all others select English, regardless of region or script. English strings live in the code and `data.json`. The build embeds `ru.json` through `editor.qrc`. Missing translations fall back to English.

## 🚀 Build and run

Run an existing Linux build from the repository root.

```sh
./build/vibepets
```

To rebuild, install a C++17 compiler, Qt 6 Widgets and SVG, qmake6, make, and Qt WebP support. On Debian or Ubuntu, install `build-essential`, `qt6-base-dev`, `qt6-svg-dev`, and `qt6-image-formats-plugins`.

```sh
mkdir -p build
cd build
qmake6 ../pets.pro
make -j2
./vibepets --test
./vibepets
```

**Linux** — With `DISPLAY` set, the app selects xcb (X11 or XWayland). If your environment forces Wayland, run `QT_QPA_PLATFORM=xcb ./vibepets`. Transparency requires a compositor. Native Wayland limits free window movement. To test without a display, run `QT_QPA_PLATFORM=offscreen ./vibepets --test`.

**Windows** — Open a Qt 6 MinGW shell in `build`. Run `qmake ../pets.pro`, `mingw32-make`, then `windeployqt release/vibepets.exe`. Check for `release/imageformats/qwebp.dll` and launch `release/vibepets.exe`.

## 🎮 Controls

Drag the fixed-size, frameless editor by the header with your pet’s name. If you have no system tray, launch `./build/vibepets --editor` from the repository root.

The editor follows light and dark theme changes. It uses the system color scheme on Qt 6.5 or newer when available, otherwise the Qt palette background. On Linux this depends on desktop integration. The window icon is a matte black square with pixel eyes. The tray shows your saved pet at rest.

- **Rename** — Click the pencil beside the default name, Vibe. Enter confirms and Esc cancels. Only the name in “Vibe Pet” or “Питомец Vibe” is editable. Save writes it to the `name` field in `pet.ini`.
- **Shape** — Width changes proportions. Pet size ranges from 64 to 216 pixels. Click the ellipsis for more options. Click the number beside the width, pet size, or eye size slider to type a value. Press Enter or click away to confirm, or Esc to cancel.
- **Appearance** — Color offers a palette, HEX input, and a color picker. Eyes and Texture show thumbnails. Animations lets you choose idle behavior and click reactions. The arrows undo and redo edits. Randomizing preserves sizes and animations.
- **Preview and save** — Click the preview to test a reaction. Save closes the editor and releases your pet.
- **Play** — Left-click for a reaction. Hold and drag to move, reverse direction sharply to shake, or release in motion to throw.
- **Pin** — Right-click while holding the pet with the left button. Drag it to reposition it permanently. Right-click again to restore gravity.
- **Screen edges** — The top and sides stop your pet, except where monitors share an edge. Drag the pointer farther past the edge for a stronger bounce. Holding still adds no force. Release below the bottom edge and your pet gently hops back.
- **Sleep** — Shaking makes the eyes focus. After the pet appears or you release the mouse, its eyes grow sleepy at 67 seconds and close at 77 seconds. A looping sleep animation starts at 80 seconds. Pressing resets the timer and holding prevents sleep. Hovering, flight, and bouncing leave the timer running.
- **Edit and quit** — Click the tray icon or choose **Edit** from its menu. Save applies changes. Esc or the close button discards them and exits on first launch. Quit from the tray menu or the reopened editor.
- **Settings** — Save writes `pet.ini` under `QStandardPaths::AppConfigLocation`, usually `~/.config/VibePets/pet.ini` on Linux. Missing or invalid settings open the editor on startup.

## ⚙️ Resources and physics

`data.json` stores outlines, eye geometry, placement, lists, and reaction mappings from the original web editor. At build time, `pets.qrc` embeds materials and masks from `assets/surfaces`, and `editor.qrc` embeds icons from `assets/icons`. The web editor folder is optional for both building and running.

Motion is adapted from CSS and shapes crossfade. Collisions use an axis-aligned rectangle within the work area excluding system panels. Different display scales and gaps between monitors can affect throws.

## 📦 Packaging from the repository root on Linux x86_64

On Debian install `build-essential`, `debhelper`, `dpkg-dev`, `qmake6`, `qt6-base-dev`, `qt6-svg-dev`, `libxcb1-dev`, `qt6-image-formats-plugins`, and `qt6-svg-plugins`.

- **DEB** — `dpkg-buildpackage -us -uc` creates binary and source packages in the parent directory. The package also installs sources under `/usr/src/vibepets`.
- **AppImage** — `./scripts/build-appimage.sh` creates `dist/VibePets-x86_64.AppImage`. Install curl and squashfs-tools with zstd support. For Wayland, install qt6-wayland before building. The build host determines glibc compatibility.
- **Windows** — `./scripts/build-exe.sh` creates `dist/VibePets.exe`. Install g++-mingw-w64-x86-64-posix, binutils-mingw-w64-x86-64, nsis, and python3-venv. The script downloads Qt 6.8.3 through aqtinstall. Alternatively, set `QT_WINDOWS` to the absolute path of an existing `mingw_64` directory. NSIS extracts the app to a temporary directory for the lifetime of the process.

The first portable build requires internet access. Caches and intermediate files stay in `build/`. Test on Linux without a display or FUSE with the following command.

```sh
QT_QPA_PLATFORM=offscreen ./dist/VibePets-x86_64.AppImage --appimage-extract-and-run --test
```

### macOS from Linux

`scripts/build-macos.sh` builds a Universal 2 app for Intel and Apple Silicon. Install osxcross with a macOS SDK from Xcode and add its `target/bin` to `PATH`. You need o64-clang++, oa64-clang++, lipo (or set `LIPO=llvm-lipo-21`), rcodesign from apple-codesign, zip, qmake6, and rcc. From the repository root, install Qt for macOS in the project cache and build.

```sh
python3 -m venv build/pkg/env
build/pkg/env/bin/pip install aqtinstall==3.3.0
(cd build/pkg && env/bin/aqt install-qt mac desktop 6.8.3 clang_64 -m qtimageformats --archives qtbase qtsvg)
./scripts/build-macos.sh
```

For an existing installation, set `QT_MACOS` to the absolute path of the `macos` directory. The output is `dist/VibePets-macOS.zip` containing `VibePets.app`.

For a DMG, run `./scripts/build-macos.sh --ssh user@mac`. This transfers sources and resources over SSH, builds in a temporary directory on the Mac, and returns `dist/VibePets.dmg`. The Mac needs Xcode with xcrun configured and universal Qt 6.8.3 with SVG and WebP in `~/Qt/6.8.3/macos`. On the Mac itself, run the script without arguments. Both modes use ad hoc signing without Developer ID or Apple notarization.

### Version from Git

`scripts/version.sh` uses the latest commit subject. It keeps Latin letters, digits, dots, and hyphens, collapses spaces and repeated hyphens to a single hyphen, and trims leading and trailing dots and hyphens. Empty results become `0.0.0`. For example, “0.5.3 builds” becomes `0.5.3-builds`. Windows and macOS numeric fields use the leading three-part version.

Run `./scripts/build-deb.sh` to update the DEB version automatically in `dist/`. It runs dpkg-buildpackage in a separate project copy. Debian native versions replace hyphens with plus signs, as in `0.5.3+builds`. Subjects starting with a letter get a `0+` prefix. Running `dpkg-buildpackage -us -uc` directly uses `debian/changelog`. Source archives without Git keep the app version in `VERSION`.

## 📄 License

[GNU GPL v3](LICENSE)
