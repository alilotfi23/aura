# Aura

**A cross-platform eye-care and color-temperature utility for Windows and Linux.**

Aura lets you adjust your display's color temperature and software brightness for comfortable viewing throughout the day. Choose a preset for your activity, customize it, or enable automatic Night Light based on local sunrise and sunset.

[**Download the latest Windows release**](https://github.com/alilotfi23/aura/releases/latest/download/aura-windows-x64.zip) · [All releases](https://github.com/alilotfi23/aura/releases)

<img width="970" height="673" alt="Aura" src="https://github.com/user-attachments/assets/36d51584-d936-4cac-851f-bdf801bc1cd3" />


## Features

- **Color temperature & brightness control** with live adjustments from 1000K to 10000K and 10% to 100% in the GUI
- **8 built-in presets** for common activities, with separately saved temperature and brightness settings
- **Editing mode** inverts screen colors and keeps the effect active while you adjust its temperature and brightness
- **Reading mode** uses a warmer, dimmer display and offers optional grayscale in Options on supported Windows systems
- **Night Light**: automatic warm-tone schedule based on your location's real sunrise/sunset times
- **Eye break reminders**: configurable interval notifications based on the 20-20-20 rule
- **Focus timer**: a Pomodoro-style work/break timer with system tray notifications
- **Light and dark themes**, a resizable window and scrolling for smaller displays
- **Launch at login** support on both platforms
- Runs quietly in the system tray

## Installation

### Download a release

1. Download [aura-windows-x64.zip](https://github.com/alilotfi23/aura/releases/latest/download/aura-windows-x64.zip).
2. If an earlier version is running, choose **Quit** from its system tray menu.
3. Extract the entire archive and open `aura_gui.exe`.

Aura runs as a portable Windows application. The archive includes the required Qt libraries and plugins.

### Build from source

See [Building](#building) below.

## Usage

### Display presets

| Mode | Default color temperature | Default brightness | Effect |
|---|---:|---:|---|
| Pause | 6500K | 100% | Restore normal display |
| Health | 4000K | 75% | Warmer everyday display |
| Game | 6500K | 90% | Neutral colors |
| Movie | 6500K | 80% | Neutral colors with reduced brightness |
| Office | 5000K | 80% | Warm display for office work |
| Editing | 6500K | 100% | Inverted screen colors |
| Reading | 4500K | 65% | Warm display with optional grayscale |
| Custom | 5500K | 80% | Personal settings |

The values are starting points. Adjust the temperature or brightness slider after selecting a preset. Aura keeps that preset selected, remembers its individual settings, and restores them on the next launch. Adjusting a slider while paused selects Custom.

- **Reset** next to Color Temperature restores the selected preset's default temperature.
- **Restore Defaults** resets all preset values and returns to Pause.
- **Night Light** uses 3000K and 60% software brightness after sunset, based on the location configured in Options. Its scheduled settings take precedence over the preset's slider values while active.
- **Reading grayscale** can be enabled in Options on supported Windows systems. Editing's color inversion is enabled whenever Editing is selected.

### Command line

The CLI provides gamma-ramp control and sunrise/sunset calculations for scripting and automation:

```bash
aura --temp 3400 --brightness 80            # set 3400K, 80% brightness
aura --reset                                # restore normal display settings
aura --list-monitors                        # list detected monitors
aura --sun-times --lat 40.71 --lon -74.01   # print today's sunrise/sunset for a location
aura --version
```

### System tray and other tools

- **Timer** provides configurable eye-break reminders.
- **Focus** provides a Pomodoro-style work/break timer.
- **Options** includes Night Light location, optional Reading grayscale and launch at login.

Closing the window keeps Aura running in the system tray. Use **Quit** from the tray menu to exit and restore normal display colors.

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

Qt6 Widgets is required for the GUI. Without the X11 development libraries, Linux uses a no-op display backend. The CLI and unit tests can still be built without Qt.

### Windows

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Install Qt6 Widgets for MSVC and point CMake at its installation using `-DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\msvc2022_64"` if it is not detected automatically. Use the Qt kit directory matching your installed toolchain. The CLI and unit tests do not require Qt.

### Via GitHub Actions

This repo ships two workflows:

- **`ci.yml`** — builds and tests on every push/PR using GitHub's hosted Windows runner, no local toolchain needed. Download the built `aura-windows` artifact from any completed run.
- **`release.yml`** — after `ci.yml` passes on `main`, uses [semantic-release](https://semantic-release.gitbook.io/) to automatically version, changelog, tag, and publish a GitHub Release with the Windows build attached.

## Contributing

Contributions are welcome. A few notes:

- Commit messages follow [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `chore:`, etc.) — this drives automatic versioning on `main`, so it's not just a style preference.
- Run `ctest --test-dir build --output-on-failure` before submitting a PR. For multi-configuration generators, add `-C Release`.
- On an interactive Windows desktop, build the optional `aura_display_integration` target to test presets, inversion, grayscale, Night Light, slider adjustments, persistence, and reset against the Windows color-effect API. Exit other Aura instances before running it.

  ```powershell
  cmake --build build --config Release --target aura_display_integration
  # Ensure the Qt bin directory is on PATH first.
  .\build\Release\aura_display_integration.exe
  ```
- New platform-specific code should follow the existing pattern: an abstract interface (see `gamma_backend.h`, `color_filter_backend.h`, `autostart.h`) with per-platform implementations selected at compile time.

## Architecture

- **Software brightness and color transforms.** The Windows GUI uses the Magnification API with a GDI gamma-ramp fallback. The Linux backend uses XRandR gamma ramps. Brightness percentages scale screen colors relative to the existing display settings; the physical backlight and measured luminance depend on the display.
- **Color temperature** uses Tanner Helland's polynomial approximation of blackbody radiation, the same approach used by f.lux and Redshift. See `src/core/color_temp.h`.
- **Sunrise/sunset** calculation uses the standard NOAA solar position equations. See `src/scheduler/sunrise_sunset.h`.
- **Editing mode** applies an inverted color transform with adjustable temperature and brightness.
- **Reading mode's optional grayscale** blends the RGB channels using the Windows Magnification API (`MagSetFullscreenColorEffect()`). This produces monochrome output while retaining the selected brightness.

## Platform support

| Feature | Windows | Linux |
|---|---|---|
| Color temperature / brightness | ✅ Magnification API / GDI fallback | ✅ X11/XRandR |
| Editing (invert) | ✅ Magnification API / GDI fallback | ✅ X11/XRandR |
| Reading (grayscale) | ✅ Magnification API | ❌ no standard cross-desktop API |
| Autostart | ✅ Registry | ✅ `.desktop` (freedesktop.org spec) |
| Wayland | — | ❌ not supported |

**Display compatibility:** effects depend on the graphics driver and available display APIs. Concurrent display-color utilities or multiple running instances can interfere with the applied effect.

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
└── tests/                       Catch2 unit tests and Windows display integration test
```

## License

Distributed under the [MIT License](LICENSE).

## Acknowledgments

Inspired by [CareUEyes](https://care-eyes.com), a Windows eye-care utility. Aura is an independent, from-scratch implementation with its own visual identity.
