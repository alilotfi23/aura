# Aura

A cross-platform (Windows + Linux) eye-care / color-temperature utility.
The engine (gamma ramps, sunrise/sunset scheduler, presets) was originally
architected as a CareUEyes clone; the GUI has its own identity now -
"Aura", a modern-minimal, purple/violet theme distinct from CareUEyes'
teal design. See `src/ui/theme.h` for the palette and
`src/ui/main_window.cpp` for the layout. Binary names (`aura`, `aura_gui`,
`aura_core`, `aura_tests`) match the brand throughout. The internal C++
namespace (`namespace careueyes { ... }`) is deliberately left as-is - an
internal implementation detail with no user-facing visibility, not worth
the risk of a 30+ file rename for zero external benefit.

## Status

- ✅ Color-temperature → RGB gamma math (`src/core/color_temp.h`)
- ✅ Gamma ramp construction, including a true-invert variant for Editing mode (`src/core/gamma_ramp.h`)
- ✅ Sunrise/sunset scheduler, NOAA solar algorithm (`src/scheduler/sunrise_sunset.h`) - **wired to a live 60s QTimer driving the Night Light card**, not just sitting unused
- ✅ Windows backend (GDI `SetDeviceGammaRamp`, per-monitor) — `src/gamma/gamma_windows.cpp`
- ✅ Linux/X11 backend (XRandR per-CRTC gamma) — `src/gamma/gamma_x11.cpp`
- ✅ Null fallback backend for platforms without a native API — `src/gamma/gamma_null.cpp`
- ✅ Grayscale color filter for Reading mode (Windows, via the Magnification API) — `src/gamma/color_filter_windows.cpp` (**confirmed working on real Windows hardware**)
- ✅ CLI front-end — `src/main.cpp`
- ✅ Qt6 GUI (`aura_gui`) — Aura's card-based design: tray icon, gradient/solid sliders, icon-labeled presets and nav, whole-window light/dark mode — `src/ui/`, `src/main_gui.cpp`
- ✅ Preset values (`src/presets.h`) cross-checked against screenshots of the real CareUEyes app
- ✅ "Custom" preset genuinely remembers your last manual adjustment (persisted across restarts too), not a fixed value
- ✅ Unit tests (Catch2) — 32 test cases, all passing
- ✅ Timer page (eye break reminders) and Focus page (Pomodoro timer) - real functionality, not placeholders - see below
- ✅ Autostart-on-login (Windows registry `Run` key; Linux `.desktop` per freedesktop.org spec) — see below
- ⬜ Wayland gamma backend — not feasible in general (see below)
- ⬜ Grayscale/Reading mode on Linux — no standard cross-desktop API exists (see below)
- ✅ Settings persistence via `QSettings` (temperature/brightness/preset selection/Night Light location+enabled/dark mode/window geometry) - see below

### Timer & Focus pages

Both use plain `QTimer`s, no new architecture needed:

- **Timer** (eye break reminders): a toggle + interval spinbox (default 20
  minutes, the "20" in the 20-20-20 rule). While enabled, a `QTimer` fires
  at that interval and calls `QSystemTrayIcon::showMessage()` - a real
  system tray notification, not just an in-app banner.
- **Focus** (Pomodoro): Start/Pause/Reset with a live MM:SS countdown, a
  1-second-interval `QTimer` driving it, and configurable work/break
  durations. Phase transitions (work → break → work) also fire tray
  notifications.

Both toggles had the same class of bug the "Custom" preset fix caught
earlier in this project's history: setting a `ToggleSwitch`'s checked
state at construction time (to visually match a restored setting) doesn't
emit its `toggled` signal, so the timer that's supposed to start alongside
that visual state silently doesn't. Caught this in `eyeBreakToggle_` before
shipping by checking it against how `nightLightToggle_` was already
written (which never pre-sets its checked state, relying solely on the
constructor's restoration logic to both set state and fire the signal) -
fixed the same way.

Verified by actually watching the countdown decrement in real time across
real screenshots (24:59 → 24:56 over 3 real elapsed seconds) in a running
Xvfb session, not just confirming the initial static layout renders. Pause
is verified the same way: paused at 24:43, confirmed it was still exactly
24:43 three real seconds later (proving the countdown genuinely froze
rather than just hiding a still-running timer, and the phase label
correctly read "Focus time (paused)"). Reset from a *running* state (not
just idle) correctly returned to "Ready to start" / 25:00. Resuming after
a pause (does it continue from where it stopped, or restart?) wasn't
independently confirmed - that specific screenshot attempt hit the
Xvfb/`xdotool` navigation flakiness documented further down - but the
code path is a simple `if (running) start() else stop()` with no reset of
`pomodoroSecondsRemaining_`, so restarting isn't possible without a
separate code path actually doing that, which doesn't exist.

### Autostart-on-login

A "Launch at login" card on the Options page, backed by `src/autostart.h` +
platform implementations. Deliberately uses raw platform APIs (Win32
registry functions on Windows, POSIX file I/O on Linux) rather than Qt's
`QSettings`/`QFile` - `aura_core` (which this lives in) is linked into
the Qt-free CLI and test binaries too, so nothing in it can depend on Qt,
matching how the gamma backends use raw GDI/XRandR rather than any Qt
equivalent. Not persisted in our own settings file: the OS mechanism
itself (registry key / `.desktop` file) is the single source of truth, so
the toggle just queries it directly on launch.

Verified two ways: **4 unit tests (20 assertions)** that actually create/
read/remove real files under a temporary `$HOME` (not mocked), and a real
GUI interaction test - clicked the toggle in a running Xvfb session and
confirmed the actual `~/.config/autostart/aura.desktop` file appeared with
correct content. The Windows registry path has also been confirmed working
on real Windows hardware.

### Settings persistence

Uses `QSettings` (defaults to `~/.config/Aura/Aura.conf` on Linux, the
registry under `HKEY_CURRENT_USER\Software\Aura\Aura` on Windows). Saved on
every discrete action (preset click, toggle flip, slider release, location
field change) rather than only at clean shutdown - verified this actually
matters by force-killing (`SIGTERM`) the app mid-session and confirming the
settings file still had the latest state, not just whatever `aboutToQuit`
would have caught. What's persisted: temperature/brightness, which preset
(if any) was selected, paused/invert/grayscale state, Night Light's
enabled flag and location, dark mode, and window geometry. Verified
restore-on-relaunch two ways: visually (screenshot) and by reading back
the actual gamma table after relaunch and confirming it matched the
expected math for the restored preset's values, not just that the UI
*looked* right.

### Night Light auto-schedule

Toggling the Night Light card on starts a `QTimer` (60s interval) that calls
`checkNightLightSchedule()`, which computes today's sunrise/sunset via
`calculateSunTimes()` for whatever latitude/longitude is set on the Options
page (defaults to New York - **there's no geolocation, you need to set this
yourself** for the schedule to mean anything for your actual location).
When it's night, a fixed 3400K/80% warm ramp is applied directly,
independent of whatever the sliders/preset show; during the day it steps
aside and lets the normal slider/preset-driven `applyCurrentSettings()`
take back over. Verified end-to-end (not just written and assumed correct)
by reading back the actual X11 gamma table with real-vs-fake coordinates -
NYC during its daytime correctly applied no override, and Shanghai during
its nighttime correctly applied the expected 3400K/80% values almost
exactly.

One known UX rough edge: the Color Temperature/Brightness sliders don't
visually update while Night Light's auto-override is active (they still
show whatever was last manually set), so there's no on-screen indication
*why* the display looks warm beyond the toggle itself being on.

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

There are two separate workflows, on purpose - CI validates every push/PR,
release automation only runs after CI passes on `main` and is driven by
commit messages, not manual version bumps:

- **`.github/workflows/ci.yml`** ("CI") - builds `aura_gui.exe` on
  GitHub's Windows runner (MSVC preinstalled) and runs the test suite, on
  every push and PR. [jurplel/install-qt-action](https://github.com/jurplel/install-qt-action)
  fetches a matching prebuilt Qt automatically - no local Qt/Visual Studio
  setup required.
- **`.github/workflows/release.yml`** ("Release") - runs after CI succeeds
  on `main`, uses [semantic-release](https://semantic-release.gitbook.io/)
  to figure out the next version number from your commit messages, updates
  `CHANGELOG.md` and `CMakeLists.txt`'s version, tags it, and publishes a
  GitHub Release with the Windows build attached as a zip.

1. Push this repo to GitHub (create a repo, then `git init && git add . && git commit -m "feat: initial commit" && git push`).
2. Go to the **Actions** tab. CI runs automatically; once it succeeds on
   `main`, Release runs automatically right after.
3. **Without a release** (any push/PR): open the completed CI run and
   download the **`aura-windows`** artifact - a zip with
   `aura_gui.exe`, `aura.exe`, and the Qt DLLs it needs.
4. **With a release** (a `main` push that CI passed): check the
   **Releases** page on the repo sidebar instead - each release has
   `aura-windows-x64.zip` attached, plus auto-generated release notes.

### Commit message format (drives versioning)

semantic-release reads [Conventional Commits](https://www.conventionalcommits.org/)
to decide the next version - no manual "bump to 1.2.0" step:

| Commit prefix | Effect |
|---|---|
| `fix: ...` | Patch release (0.1.0 → 0.1.1) |
| `feat: ...` | Minor release (0.1.0 → 0.2.0) |
| `feat!: ...` or a `BREAKING CHANGE:` footer | Major release (0.1.0 → 1.0.0) |
| `chore: ...`, `docs: ...`, `refactor: ...`, etc. | No release triggered |

Only commits on `main` count. If nothing release-worthy landed, the
Release workflow runs and simply does nothing (not an error - semantic-release
exits cleanly when there's nothing to release).

### Trying the release config locally before pushing

`.releaserc.json` and `scripts/bump-version.sh` can be sanity-checked
without touching GitHub:

```bash
npm install
git init && git add -A && git commit -m "feat: initial commit"
git remote add origin <path-to-a-local-bare-repo-or-your-real-repo>
GITHUB_TOKEN=<token> npx semantic-release --dry-run --no-ci
```

`--dry-run` skips the actual publish/push step but still runs commit
analysis and shows what version/notes it would produce. Note: the
`@semantic-release/github` plugin's `verifyConditions` step needs a real
GitHub repo + valid token to fully pass, even in dry-run - see the plugin's
own docs if you want to test that part locally too.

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
./build/aura_gui
```

If Qt6 isn't found, CMake prints a warning and simply skips the
`aura_gui` target — the CLI and tests still build fine.

### Windows (MSVC or MinGW)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The Windows gamma backend links `gdi32` and `user32` automatically.

## Usage (CLI)

```
aura --temp 3400 --brightness 80      # set 3400K, 80% brightness, all monitors
aura --reset                          # restore normal display
aura --list-monitors                  # show detected monitor IDs
aura --sun-times --lat 40.71 --lon -74.01   # today's sunrise/sunset (UTC)
aura --version                        # print the current version (see CMakeLists.txt/version.h.in)
```

## Usage (GUI)

Run `aura_gui`. It opens a frameless window with Aura's own card-based
design (see the mockup this was built against - a purple/violet theme with
a white icon-labeled sidebar, an "Aura is active" status card, and a
card-based Display page), not CareUEyes' original teal/block layout:

- **Title bar**: logo + "Aura" + tagline, minimize/maximize/close.
- **Sidebar**: icon-labeled nav (Display/Timer/Focus/Options/About) with a
  purple left-accent on the selected item, a decorative mountain/moon
  illustration, and an "Aura is active" status card at the bottom.
- **Display page**: a header with title/subtitle, a "Restore Defaults"
  button, and a sun/moon toggle for **whole-window** light/dark mode (title
  bar and sidebar included, not just the page content) - a real, working
  toggle. Below that: Color Temperature and Brightness cards (each with a
  value badge and a slider - temperature's has a blue-to-orange gradient
  track), a **Night Light card that's genuinely wired to the sunrise/sunset
  scheduler** (toggle it on and it checks every 60s whether it's currently
  night at your configured location, applying a 3400K/80% warm override
  automatically - independent of whatever preset/manual values the sliders
  show, and stepping back out of the way during the day), a Light Mode card
  with 8 icon-labeled presets (Pause/Health/Game/Movie/Office/Editing/
  Reading/Custom), and a dismissible info banner. Editing genuinely inverts
  the screen; Reading genuinely converts to grayscale on Windows (verified
  on real hardware) and is a no-op on Linux beyond its temperature/
  brightness values (see Status above for why).
- **Options page**: latitude/longitude fields for the Night Light schedule
  (defaults to New York - there's no geolocation, so set this to your own
  location for the schedule to be meaningful), and a "Launch at login"
  toggle for autostart.
- **Timer page**: eye break reminders (20-20-20 rule) - a toggle + interval
  spinbox, backed by a `QTimer` firing a real tray notification via
  `QSystemTrayIcon::showMessage()`.
- **Focus page**: a genuine Pomodoro-style work/break timer with a live
  countdown, Start/Pause/Reset, and configurable work/break durations -
  verified end-to-end by watching the countdown decrement in real time
  (24:59 → 24:56 over 3 real seconds) via a running Xvfb session, not just
  visually inspecting a static screenshot.
- **About**: still a placeholder page.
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
aura/
├── CMakeLists.txt
├── package.json                 semantic-release tooling only (no runtime JS)
├── package-lock.json
├── .releaserc.json               semantic-release plugin pipeline config
├── .gitignore
├── scripts/
│   └── bump-version.sh          Rewrites CMakeLists.txt's VERSION (called by release CI)
├── .github/workflows/
│   ├── ci.yml                   Build + test on every push/PR
│   └── release.yml              semantic-release, after CI passes on main
├── src/
│   ├── main.cpp                 CLI entry point (--temp/--reset/--version/etc.)
│   ├── main_gui.cpp             Qt GUI entry point
│   ├── presets.h                Preset table (kelvin, brightness, invert, grayscale)
│   ├── version.h.in              Templated by CMake into <build>/generated/version.h
│   ├── autostart.h              Cross-platform autostart-on-login interface
│   ├── autostart_windows.cpp    Win32 registry Run key (raw API, no Qt - see Status above)
│   ├── autostart_linux.cpp      freedesktop.org .desktop autostart spec (raw POSIX, no Qt)
│   ├── autostart_null.cpp       No-op fallback (anything other than Windows/Linux)
│   ├── core/
│   │   ├── color_temp.h         Kelvin -> RGB factor math
│   │   └── gamma_ramp.h         256-entry gamma ramp builder + inverted-ramp variant
│   ├── scheduler/
│   │   └── sunrise_sunset.h     NOAA sunrise/sunset calculation
│   ├── gamma/
│   │   ├── gamma_backend.h      Platform-agnostic gamma interface
│   │   ├── gamma_windows.cpp    GDI backend (compiled on Windows only)
│   │   ├── gamma_x11.cpp        XRandR backend (compiled on Linux w/ X11 dev libs)
│   │   ├── gamma_null.cpp       No-op gamma fallback
│   │   ├── color_filter_backend.h   Interface for effects a gamma ramp can't do (grayscale)
│   │   ├── color_filter_windows.cpp Grayscale via Windows Magnification API
│   │   └── color_filter_null.cpp    No-op fallback (Linux - no standard API exists)
│   └── ui/
│       ├── theme.h              Aura's color palette (single source of truth for QSS + painters)
│       ├── icons.h/.cpp         Hand-drawn line icon set (QPainter, ~18 icons)
│       ├── sidebar_illustration.h/.cpp  Mountain/moon scene at the bottom of the sidebar
│       ├── main_window.h/.cpp   Top-level frameless window: title bar, sidebar, card-based Display page
│       ├── bubble_slider.h/.cpp Floating-value-bubble QSlider (not currently used anywhere - kept for potential future reuse)
│       ├── toggle_switch.h/.cpp Self-drawn pill toggle switch
│       └── app_icon.h/.cpp      Generated app icon/logo (QPainter) - violet sparkle mark
└── tests/
    ├── CMakeLists.txt
    ├── test_main.cpp            Catch2 main()
    ├── test_color_temp.cpp
    ├── test_gamma_ramp.cpp      Includes invert-ramp math tests
    ├── test_sunrise_sunset.cpp
    ├── test_version.cpp         Confirms the CMake->version.h substitution actually ran
    ├── test_autostart.cpp       Creates/reads/removes real files under a temp $HOME (Linux)
    └── thirdparty/catch.hpp     Catch2 v2.13.10 (single header, vendored)
```

## Next steps

1. Implement grayscale (Reading mode) on Linux - no standard cross-desktop
   API exists; would mean a compositor-specific shader (see Status above).
2. Show Night Light's auto-applied values on the sliders while it's active,
   so there's an on-screen "why does this look warm" indicator beyond the
   toggle (see the Night Light section above for the current behavior).
3. Confirm Focus page's resume-after-pause behavior via the same live-Xvfb
   method used for Start/Pause/Reset (see the Timer & Focus section above) -
   the code path is simple and shouldn't restart instead of resuming, but
   this specific case wasn't independently screenshotted due to the
   Xvfb/xdotool navigation flakiness documented above.
4. First real version-bumping release: the CI → Release workflow chain has
   been confirmed working end-to-end (including the Visual Studio
   generator and artifact-download permission fixes along the way) - keep
   using Conventional Commits (`feat:`, `fix:`, etc.) on `main` for future
   releases to version automatically.
