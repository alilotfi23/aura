#pragma once
//
// app_icon.h
//
// Draws a simple "eye" icon in code so the app has a window/tray icon
// without shipping a binary asset. Swap for a real .ico/.png later if
// you want custom branding.
//
#include <QIcon>

namespace careueyes::ui {

QIcon makeAppIcon();

} // namespace careueyes::ui
