#include "sidebar_illustration.h"
#include "theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>

namespace careueyes::ui {

SidebarIllustration::SidebarIllustration(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

QSize SidebarIllustration::sizeHint() const {
    return QSize(220, 220);
}

namespace {

QPainterPath triangle(qreal cx, qreal baseY, qreal halfWidth, qreal peakY) {
    QPainterPath path;
    path.moveTo(cx - halfWidth, baseY);
    path.lineTo(cx, peakY);
    path.lineTo(cx + halfWidth, baseY);
    path.closeSubpath();
    return path;
}

} // namespace

void SidebarIllustration::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int w = width();
    const int h = height();

    // Background wash: deep violet at the bottom fading to transparent at
    // the top, so the illustration blends into the plain sidebar above it.
    QLinearGradient bg(0, 0, 0, h);
    bg.setColorAt(0.0, QColor(0xF5, 0xF4, 0xFC, 0));
    bg.setColorAt(0.45, QColor(0xC9, 0xBF, 0xF2, 120));
    bg.setColorAt(1.0, QColor(theme::kAccentPressed));
    p.fillRect(rect(), bg);

    // Moon.
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0xFF, 0xFF, 0xFF, 235));
    p.drawEllipse(QPointF(w * 0.72, h * 0.28), w * 0.14, w * 0.14);

    // Back mountain range (lighter, further away).
    p.setBrush(QColor(0xA6, 0x93, 0xE8, 200));
    QPainterPath back;
    back.addPath(triangle(w * 0.15, h * 0.78, w * 0.32, h * 0.42));
    back.addPath(triangle(w * 0.55, h * 0.78, w * 0.38, h * 0.30));
    back.addPath(triangle(w * 0.92, h * 0.78, w * 0.30, h * 0.48));
    p.drawPath(back);

    // Front mountain range (darker, closer).
    p.setBrush(QColor(theme::kAccentHover));
    QPainterPath front;
    front.addPath(triangle(w * 0.05, h * 0.95, w * 0.28, h * 0.58));
    front.addPath(triangle(w * 0.40, h * 0.95, w * 0.35, h * 0.50));
    front.addPath(triangle(w * 0.78, h * 0.95, w * 0.32, h * 0.62));
    front.addPath(triangle(w * 1.05, h * 0.95, w * 0.30, h * 0.55));
    p.drawPath(front);

    // A few simple pine trees along the bottom edge, alternating heights.
    p.setBrush(QColor(theme::kAccentPressed));
    const qreal treeXs[] = {0.10, 0.20, 0.30, 0.62, 0.70, 0.85, 0.95};
    for (size_t i = 0; i < std::size(treeXs); ++i) {
        qreal cx = w * treeXs[i];
        qreal treeH = h * (0.10 + 0.03 * (i % 3));
        qreal baseY = h * 0.99;
        QPainterPath tree;
        tree.addPath(triangle(cx, baseY, treeH * 0.30, baseY - treeH));
        tree.addPath(triangle(cx, baseY - treeH * 0.35, treeH * 0.22, baseY - treeH * 1.3));
        p.drawPath(tree);
    }
}

} // namespace careueyes::ui
