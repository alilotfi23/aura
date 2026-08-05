#pragma once
//
// theme.h
//
// Aura's visual identity: modern minimal, purple/violet accent. Centralized
// here so the Qt stylesheet (main_window.cpp) and hand-painted widgets
// (toggle_switch.cpp, app_icon.cpp - anything using QPainter instead of QSS)
// stay in sync instead of drifting into slightly-different purples.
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

// Neutrals.
constexpr const char* kBackground   = "#FFFFFF";
constexpr const char* kSurfaceSubtle = "#FBFAFD"; // sidebar / very light panels
constexpr const char* kBorder        = "#EBE8F2";
constexpr const char* kTrackInactive = "#E5E2ED"; // slider groove, toggle off

constexpr const char* kTextPrimary   = "#221F2E";
constexpr const char* kTextSecondary = "#6B6775";
constexpr const char* kTextOnAccent  = "#FFFFFF";

constexpr const char* kDanger      = "#E5484D"; // close-button hover
constexpr const char* kDangerText  = "#FFFFFF";

} // namespace careueyes::ui::theme
