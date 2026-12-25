# Aura

**A cross-platform eye-care and color-temperature utility for Windows and Linux.**

Aura reduces eye strain by adjusting your screen's color temperature and brightness throughout the day — warmer and dimmer at night, neutral during the day — with one-click presets for common activities (gaming, reading, movies, and more) and an automatic sunrise/sunset schedule.

<p align="center">
  <img src="docs/screenshot-light.png" alt="Aura light mode" width="45%">
  <img src="docs/screenshot-dark.png" alt="Aura dark mode" width="45%">
</p>

<img width="970" height="673" alt="Aura" src="https://github.com/user-attachments/assets/36d51584-d936-4cac-851f-bdf801bc1cd3" />


## Features

- **Color temperature & brightness control** via display gamma ramps — instant, works with any GPU, fully reversible
- **8 built-in presets**: Pause, Health, Game, Movie, Office, Editing, Reading, and Custom. Each preset remembers its own temperature and brightness adjustments
- **Editing mode** inverts screen colors with adjustable temperature and brightness
- **Reading mode** uses a warmer, dimmer display with optional grayscale on supported Windows systems
- **Night Light**: automatic warm-tone schedule based on your location's real sunrise/sunset times
- **Eye break reminders**: configurable interval notifications based on the 20-20-20 rule
- **Focus timer**: a Pomodoro-style work/break timer with system tray notifications
- **Light and dark themes**, switchable from within the app
- **Launch at login** support on both platforms
- Runs quietly in the system tray

## Installation

### Download a release

Prebuilt Windows binaries are attached to each [GitHub Release](../../releases). Download the zip, extract, and run `aura_gui.exe` — no installation or admin rights required.

### Build from source

See [Building](#building) below.

## Usage

Launch `aura_gui` for the full graphical app, or use the CLI for scripting/automation:

```bash
aura --temp 3400 --brightness 80            # set 3400K, 80% brightness
aura --reset                                # restore normal display settings
aura --list-monitors                        # list detected monitors
aura --sun-times --lat 40.71 --lon -74.01   # print today's sunrise/sunset for a location
aura --version
```

The GUI includes a Display page (temperature/brightness/presets), a Timer page (eye break reminders), a Focus page (Pomodoro timer), and an Options page (location for the Night Light schedule, launch-at-login). Closing the window minimizes it to the system tray rather than quitting; right-click the tray icon to fully exit.

## Building

Requires CMake 3.16+ and a C++17 compiler.

### Linux

```bash
sudo apt install build-essential cmake libx11-dev libxrandr-dev qt6-base-dev
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/aura_gui
```

Qt6 and the X11 development libraries are optional — without them, CMake falls back to a no-op backend for the parts that need them, and the CLI/tests still build and run.

### Windows

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Requires a Qt6 install for the GUI target; point CMake at it with `-DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\msvc2019_64"` if it isn't found automatically. The CLI and test targets don't need Qt.

### Via GitHub Actions

This repo ships two workflows:

- **`ci.yml`** — builds and tests on every push/PR using GitHub's hosted Windows runner, no local toolchain needed. Download the built `aura-windows` artifact from any completed run.
- **`release.yml`** — after `ci.yml` passes on `main`, uses [semantic-release](https://semantic-release.gitbook.io/) to automatically version, changelog, tag, and publish a GitHub Release with the Windows build attached.

## Contributing

Contributions are welcome. A few notes:

- Commit messages follow [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `chore:`, etc.) — this drives automatic versioning on `main`, so it's not just a style preference.
- Run `ctest --test-dir build --output-on-failure` before submitting a PR.
- New platform-specific code should follow the existing pattern: an abstract interface (see `gamma_backend.h`, `color_filter_backend.h`, `autostart.h`) with per-platform implementations selected at compile time.

## Architecture

- **Gamma ramps, not real brightness.** Like f.lux and Redshift, the brightness control doesn't touch backlight hardware — it scales the gamma lookup table applied before output. This makes it instant, GPU-agnostic, and fully reversible.
- **Color temperature** uses Tanner Helland's polynomial approximation of blackbody radiation, the same approach used by f.lux and Redshift. See `src/core/color_temp.h`.
- **Sunrise/sunset** calculation uses the standard NOAA solar position equations. See `src/scheduler/sunrise_sunset.h`.
- **Editing mode** applies an inverted color transform with adjustable temperature and brightness.
- **Reading mode's optional grayscale** can't be done with a gamma ramp at all — a gamma ramp is an independent lookup table per channel, and grayscale requires blending R/G/B together, which no per-channel table can express. On Windows this uses the Magnification API's `MagSetFullscreenColorEffect()`, the same mechanism behind Windows' own Settings → Ease of Access → Color Filters.

## Platform support

| Feature | Windows | Linux |
|---|---|---|
| Color temperature / brightness | ✅ Magnification API / GDI fallback | ✅ X11/XRandR |
| Editing (invert) | ✅ | ✅ |
| Reading (grayscale) | ✅ Magnification API | ❌ no standard cross-desktop API |
| Autostart | ✅ Registry | ✅ `.desktop` (freedesktop.org spec) |
| Wayland | — | ❌ not supported |

**Wayland**: there is no cross-compositor gamma protocol. `wlr-gamma-control-unstable-v1` covers wlroots-based compositors (Sway, etc.), but GNOME/Mutter and KDE/KWin don't implement it, exposing their own Night Light toggles via D-Bus instead. Currently unsupported; contributions adding compositor-specific support are welcome.

**Linux grayscale**: no standard equivalent to Windows' Magnification API exists across Linux desktop environments. A full implementation would require compositor-specific work (e.g. a KWin/picom shader). Not currently implemented — Reading mode still applies its temperature/brightness values on Linux, just without the grayscale effect.

## Project layout

```
aura/
├── CMakeLists.txt
├── src/
│   ├── main.cpp                 CLI entry point
│   ├── main_gui.cpp             Qt GUI entry point
│   ├── presets.h                Preset definitions
│   ├── autostart.h              Cross-platform autostart interface
│   ├── autostart_windows.cpp    Registry-based implementation
│   ├── autostart_linux.cpp      .desktop-based implementation
│   ├── core/
│   │   ├── color_temp.h         Kelvin → RGB conversion
│   │   └── gamma_ramp.h         Gamma ramp construction
│   ├── scheduler/
│   │   └── sunrise_sunset.h     Sunrise/sunset calculation
│   ├── gamma/                   Platform gamma-control backends
│   └── ui/                      Qt widgets, theme, icons
└── tests/                       Catch2 unit tests
```

## License

MIT — see [LICENSE](LICENSE) for details. *(Add a `LICENSE` file with the standard MIT text, or swap this section for whichever license you prefer.)*

## Acknowledgments

Inspired by [CareUEyes](https://care-eyes.com), a Windows eye-care utility. Aura is an independent, from-scratch implementation with its own visual identity.
