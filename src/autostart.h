#pragma once
//
// autostart.h
//
// Whether Aura launches automatically when you log in. Implemented per-
// platform:
//   Windows: a value under HKEY_CURRENT_USER / Software / Microsoft /
//            Windows / CurrentVersion / Run - see autostart_windows.cpp.
//   Linux:   a .desktop file in ~/.config/autostart/, per the freedesktop.org
//            Desktop Application Autostart Specification - see
//            autostart_linux.cpp. Works across GNOME/KDE/XFCE/etc. since
//            it's a shared standard, unlike the gamma-ramp situation.
//   Other:   autostart_null.cpp - isAutostartSupported() returns false.
//
// Deliberately NOT persisted in our own QSettings: the OS mechanism
// itself (registry key / .desktop file) is the single source of truth,
// so there's nothing to get out of sync by querying it directly.
//
namespace careueyes {

bool isAutostartSupported();
bool isAutostartEnabled();

// Returns false on failure (including "unsupported" - callers should
// check isAutostartSupported() first if they want to distinguish the two).
bool setAutostartEnabled(bool enabled);

} // namespace careueyes
