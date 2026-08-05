# Aura (formerly careueyes-clone)

A cross-platform (Windows + Linux) eye-care / color-temperature utility.
The engine (gamma ramps, sunrise/sunset scheduler, presets) was originally
architected as a CareUEyes clone; the GUI now has its own identity - "Aura",
a modern-minimal, purple/violet theme distinct from CareUEyes' teal design.
See `src/ui/theme.h` for the palette and `src/ui/main_window.cpp` for the
layout. The repo/binary names (`careueyes`, `careueyes_gui`) are unchanged
for now to avoid a bigger restructure - only user-facing branding (window
title, tray tooltip, app icon, `--help` text) says "Aura". Rename the repo/
binaries too if you want full consistency; happy to do that pass whenever
you're ready.

## Status

- ✅ Color-temperature → RGB gamma math (`src/core/color_temp.h`)
- ✅ Gamma ramp construction, including a true-invert variant for Editing mode (`src/core/gamma_ramp.h`)
- ✅ Sunrise/sunset scheduler, NOAA solar algorithm (`src/scheduler/sunrise_sunset.h`)
- ✅ Windows backend (GDI `SetDeviceGammaRamp`, per-monitor) — `src/gamma/gamma_windows.cpp`
- ✅ Linux/X11 backend (XRandR per-CRTC gamma) — `src/gamma/gamma_x11.cpp`
- ✅ Null fallback backend for platforms without a native API — `src/gamma/gamma_null.cpp`
- ✅ Grayscale color filter for Reading mode (Windows, via the Magnification API) — `src/gamma/color_filter_windows.cpp` (**not visually verified on real Windows - see caveat below**)
- ✅ CLI front-end — `src/main.cpp`
- ✅ Qt6 GUI (`careueyes_gui`) — tray icon, bubble sliders, presets, sidebar nav — `src/ui/`, `src/main_gui.cpp`
- ✅ Preset values (`src/presets.h`) cross-checked against screenshots of the real CareUEyes app
- ✅ Unit tests (Catch2) — 26 test cases, all passing
- ⬜ Wayland gamma backend — not feasible in general (see below)
- ⬜ Grayscale/Reading mode on Linux — no standard cross-desktop API exists (see below)
- ⬜ Scheduler-driven auto-apply at sunrise/sunset (the math exists; nothing wires it to a timer yet)
- ⬜ Autostart integration (Windows registry / Linux `.desktop`)

### Editing mode (screen inversion)

Implemented as a genuinely different, *descending* gamma ramp (`buildInvertedGammaRamp()`), not a visual trick - each channel maps input `i` to what input `255-i` would have produced. This works because inversion is still expressible as an independent per-channel lookup, unlike grayscale (see below). Verified end-to-end on Linux by reading back the actual X11 CRTC gamma table after clicking the preset (not just eyeballing a screenshot - see the caveat right below on why that matters):

```
red[0]=55704 red[255]=0   (descending, as expected for 6500K/85% inverted)
```

### Grayscale (Reading mode) - platform gap, and a caveat on how this was tested

Grayscale can't be done with a gamma ramp at all: a gamma ramp is an independent lookup table per channel, and grayscale needs to blend R, G, and B together per pixel (`luma = 0.3R + 0.59G + 0.11B`), which no per-channel-independent table can express. On Windows this is implemented via the Magnification API's `MagSetFullscreenColorEffect()` - the same documented, public mechanism behind Windows' own Settings → Ease of Access → Color Filters feature. **This code compiles under MSVC (verified via this project's Windows CI) but has not been visually confirmed on a real Windows desktop** - there was no Windows machine available while writing it. Please verify Reading mode actually renders grayscale and report back if not.

On Linux there is no standard equivalent - GNOME/KDE each have their own accessibility color-filter toggles, and a real implementation would mean a compositor-specific shader (similar in spirit to the Wayland gamma gap below). Not implemented; `color_filter_null.cpp` reports "unsupported" rather than silently doing nothing.

### A note on how GUI behavior was actually tested (Linux/X11)

Earlier testing here mistakenly treated a fully black Xvfb screenshot as proof that a gamma change was visually applied. It later turned out that screenshot coincided with the app process being killed by an unrelated container artifact (background processes launched via `&` get reaped once a tool invocation ends), not real gamma dimming. More importantly: **Xvfb's virtual framebuffer does not visually reflect CRTC gamma changes in screenshots at all** - there's no real display DAC being color-corrected, so `import`/`XGetImage`-style screenshots read raw pixel values before any such correction would apply, even on a real display. Real hardware (a physical monitor via Xorg, or Windows GDI) does show the effect visibly - that's the whole mechanism redshift/f.lux/this app is built on.

Given that, GUI testing here now verifies correctness by directly reading back the CRTC gamma table via `XRRGetCrtcGamma` after each interaction and checking it against the expected math, rather than trusting what a screenshot shows. Screenshots are still useful for confirming slider positions, button states, and status text, just not for confirming the gamma effect itself under Xvfb.

## Building via GitHub Actions (recommended for getting a Windows .exe)

If you don't want to fight local MSVC/Qt toolchain installs, `.github/workflows/build-windows.yml`
builds `careueyes_gui.exe` on GitHub's own Windows runner, which has MSVC preinstalled;
[jurplel/install-qt-action](https://github.com/jurplel/install-qt-action) fetches a matching
prebuilt Qt automatically — no local Qt/Visual Studio setup required.

1. Push this repo to GitHub (create a repo, then `git init && git add . && git commit -m "init" && git push`).
2. Go to the **Actions** tab on GitHub. The workflow runs automatically on push, or click
   **"Run workflow"** under "Build Windows GUI" to trigger it manually.
3. Once it finishes (a few minutes), open the completed run and download the
   **`careueyes_gui-windows`** artifact — a zip containing `careueyes_gui.exe`,
   `careueyes.exe`, and all the Qt DLLs it needs, ready to run standalone on
   any Windows machine (no Qt install required on the target machine).

## Building locally

Requires CMake 3.16+ and a C++17 compiler.

### Linux

```bash
sudo apt install build-essential cmake libx11-dev libxrandr-dev
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

If `libx11-dev`/`libxrandr-dev` aren't installed, CMake falls back to the
null gamma backend automatically (everything else still builds and tests
still pass — you just can't actually change the screen).

To also build the Qt GUI on Linux:

```bash
sudo apt install qt6-base-dev
cmake -S . -B build   # picks up Qt6 automatically if found
cmake --build build -j
./build/careueyes_gui
```

If Qt6 isn't found, CMake prints a warning and simply skips the
`careueyes_gui` target — the CLI and tests still build fine.

### Windows (MSVC or MinGW)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The Windows gamma backend links `gdi32` and `user32` automatically.

## Usage (CLI)

```
careueyes --temp 3400 --brightness 80      # set 3400K, 80% brightness, all monitors
careueyes --reset                          # restore normal display
careueyes --list-monitors                  # show detected monitor IDs
careueyes --sun-times --lat 40.71 --lon -74.01   # today's sunrise/sunset (UTC)
```

## Usage (GUI)

Run `careueyes_gui`. It opens a frameless window styled after the CareUEyes
reference screenshot:

- **Display** page: temperature + brightness sliders (each with a floating
  value "bubble" that tracks the handle), a sunrise/sunset toggle (UI only
  for now — not yet wired to the scheduler), and 8 preset buttons
  (Pause/Health/Game/Movie/Office/Editing/Reading/Custom). Editing genuinely
  inverts the screen; Reading genuinely converts to grayscale on Windows
  (unverified - see Status above) and is a no-op on Linux beyond its
  temperature/brightness values.
- **Timer / Focus / Options / About**: placeholder pages — real content not
  built yet.
- Closing the window (✕) hides it instead of quitting; it keeps running via
  the system tray icon. Right-click the tray icon for Show/Pause/Quit.

## Architecture notes

**Gamma ramps, not real brightness.** Like CareUEyes/f.lux/redshift, the
"brightness" slider isn't touching backlight hardware — it scales the
gamma lookup table the GPU applies before output. This is why it's
instant, universal across GPUs, and reversible with `--reset`.

**Color temperature math** uses Tanner Helland's polynomial approximation
of blackbody radiation color (same approach redshift/f.lux use) — see
`kelvinToRGBFactors()` in `color_temp.h`.

**Sunrise/sunset** uses the standard NOAA solar position equations
(equation of time + solar declination), accurate to ~1-2 minutes, good
enough for scheduling day/night presets. See `sunrise_sunset.h`.

### Wayland

There's no cross-compositor gamma protocol on Wayland. `wlr-gamma-control-unstable-v1`
works on wlroots-based compositors (Sway, etc.), but GNOME/Mutter and KDE/KWin
don't implement it — they expose their own "Night Light" toggle via D-Bus
instead, which is a different integration per desktop environment. This
scaffold detects X11 at build/runtime and otherwise falls back to the
null backend; a real Wayland story would mean adding compositor-specific
branches later, which is a scope decision for you to make based on which
desktop environments you want to support first.

## Project layout

```
careueyes-clone/
├── CMakeLists.txt
├── src/
│   ├── main.cpp                 CLI entry point
│   ├── main_gui.cpp             Qt GUI entry point
│   ├── presets.h                Named (kelvin, brightness) preset table
│   ├── core/
│   │   ├── color_temp.h         Kelvin -> RGB factor math
│   │   └── gamma_ramp.h         256-entry gamma ramp builder
│   ├── scheduler/
│   │   └── sunrise_sunset.h     NOAA sunrise/sunset calculation
│   ├── gamma/
│   │   ├── gamma_backend.h      Platform-agnostic interface
│   │   ├── gamma_windows.cpp    GDI backend (compiled on Windows only)
│   │   ├── gamma_x11.cpp        XRandR backend (compiled on Linux w/ X11 dev libs)
│   │   └── gamma_null.cpp       No-op fallback
│   └── ui/
│       ├── main_window.h/.cpp   Top-level frameless window, sidebar nav, Display page
│       ├── bubble_slider.h/.cpp Custom QSlider with a floating value bubble
│       ├── toggle_switch.h/.cpp Self-drawn pill toggle switch
│       └── app_icon.h/.cpp      Generated placeholder app icon (QPainter)
└── tests/
    ├── CMakeLists.txt
    ├── test_main.cpp            Catch2 main()
    ├── test_color_temp.cpp
    ├── test_gamma_ramp.cpp
    ├── test_sunrise_sunset.cpp
    └── thirdparty/catch.hpp     Catch2 v2.13.10 (single header, vendored)
```

## Next steps

1. Wire the scheduler into a background timer that calls `applyRampAll()`
   automatically at sunrise/sunset transitions, and hook up the sunrise/sunset
   toggle in the Display page (currently UI-only).
2. Replace the generated placeholder app icon with real artwork/branding.
3. Build out the Timer/Focus/Options/About pages (currently placeholders).
4. Add autostart integration (Windows registry `Run` key; Linux `.desktop`
   file in `~/.config/autostart/`).
5. Persist settings (last-used temperature/brightness/preset) across restarts,
   e.g. via `QSettings`.
