#pragma once
//
// icons.h
//
// Aura has no bundled icon font/SVG library (this is a plain Qt Widgets
// app, not React - lucide-react etc. aren't available), so these are
// hand-drawn stroke-based line icons via QPainter, styled to resemble the
// thin-outline icon set used in the reference mockup. Each function draws
// in a fixed 24x24 coordinate space (scaled to the requested pixel size),
// so proportions stay consistent across different icon sizes.
//
// These are deliberately simple/geometric rather than pixel-faithful
// recreations of any specific icon library's glyphs.
//
#include <QIcon>
#include <QColor>

namespace careueyes::ui::icons {

QIcon monitor(const QColor& color, int size = 20);
QIcon clock(const QColor& color, int size = 20);
QIcon target(const QColor& color, int size = 20);
QIcon gear(const QColor& color, int size = 20);
QIcon info(const QColor& color, int size = 20);
QIcon thermometer(const QColor& color, int size = 20);
QIcon sun(const QColor& color, int size = 20);
QIcon moon(const QColor& color, int size = 20);
QIcon restore(const QColor& color, int size = 20);
QIcon heart(const QColor& color, int size = 20);
QIcon gamepad(const QColor& color, int size = 20);
QIcon film(const QColor& color, int size = 20);
QIcon pencil(const QColor& color, int size = 20);
QIcon book(const QColor& color, int size = 20);
QIcon sliders(const QColor& color, int size = 20);
QIcon shieldCheck(const QColor& color, int size = 20);
QIcon lightbulb(const QColor& color, int size = 20);
QIcon closeX(const QColor& color, int size = 20);
QIcon power(const QColor& color, int size = 20);
QIcon sparkle(const QColor& color, int size = 20);

} // namespace careueyes::ui::icons
