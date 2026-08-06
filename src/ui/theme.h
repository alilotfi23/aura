#pragma once
//
// theme.h
//
// Aura's visual identity: modern minimal, purple/violet accent, card-based
// layout (see the reference mockup - light lavender page background, white
// rounded cards, icon-labeled nav and presets, a status widget and an
// info banner). Centralized here so the Qt stylesheet (main_window.cpp)
// and hand-painted widgets (toggle_switch.cpp, app_icon.cpp, icons.cpp -
// anything using QPainter instead of QSS) stay in sync instead of
// drifting into slightly-different purples.
//
namespace careueyes::ui::theme {

// Core accent (buttons, active states, slider fill).
constexpr const char* kAccent        = "#7C5CFC";
constexpr const char* kAccentHover   = "#6B46F0";
constexpr const char* kAccentPressed = "#5B37D6";

// Soft accent tint, for subtle backgrounds behind selected/hovered items -
// the "modern minimal" look leans on tinted whitespace rather than solid
// filled blocks of color.
constexpr const char* kAccentTint      = "#F1EDFE";
constexpr const char* kAccentTintHover = "#E7E0FD";

// Page vs. card surfaces - the mockup uses a light lavender page
// background with white cards floating on top, rather than a flat white
// page (contrast with the earlier flat-white iteration of this theme).
constexpr const char* kPageBackground = "#F5F4FC";
constexpr const char* kCardBackground = "#FFFFFF";
constexpr const char* kCardBorder     = "#ECE9F5";

// Neutrals.
constexpr const char* kBackground    = "#FFFFFF";
constexpr const char* kSurfaceSubtle = "#FBFAFD"; // sidebar / very light panels
constexpr const char* kBorder        = "#EBE8F2";
constexpr const char* kTrackInactive = "#E5E2ED"; // slider groove, toggle off
constexpr const char* kTrackInactiveOnDark = "#4A4462"; // toggle off, dark surfaces

constexpr const char* kTextPrimary   = "#221F2E";
constexpr const char* kTextSecondary = "#6B6775";
constexpr const char* kTextOnAccent  = "#FFFFFF";

// Text color variants for dark-mode surfaces (must match the literals
// hardcoded in main_window.cpp's dark-mode QSS block - kept here too since
// re-rendered icons in C++ code can't read colors out of a stylesheet).
constexpr const char* kTextPrimaryOnDark   = "#F5F4FC";
constexpr const char* kTextSecondaryOnDark = "#9C97B5";

constexpr const char* kDanger      = "#E5484D"; // close-button hover
constexpr const char* kDangerText  = "#FFFFFF";
constexpr const char* kSuccess     = "#22C55E"; // "Aura is active" status dot

// Color-temperature slider gradient endpoints (cool blue -> warm orange),
// matching the mockup's track. Purely decorative - doesn't affect the
// actual math in core/color_temp.h.
constexpr const char* kTempGradientCool = "#4F8EF7";
constexpr const char* kTempGradientWarm = "#FF8A4C";

// Per-preset icon accent colors, matching the mockup (each preset button
// has a differently-colored icon rather than a uniform one).
constexpr const char* kIconHealth  = "#F0475C"; // heart
constexpr const char* kIconGame    = "#7C5CFC"; // gamepad
constexpr const char* kIconMovie   = "#FF8A4C"; // clapperboard
constexpr const char* kIconOffice  = "#4F8EF7"; // monitor
constexpr const char* kIconEditing = "#FF8A4C"; // pencil
constexpr const char* kIconReading = "#2FB380"; // book
constexpr const char* kIconCustom  = "#6B6775"; // sliders
constexpr const char* kIconPause   = "#7C5CFC"; // sparkle

} // namespace careueyes::ui::theme
