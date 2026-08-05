#include "app_icon.h"
#include "theme.h"
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

namespace careueyes::ui {

QIcon makeAppIcon() {
    const int size = 64;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);

    // Soft outer "aura" glow ring, tying the icon to the app name - a subtle
    // radial gradient rather than a hard edge, matching the modern-minimal
    // theme's preference for soft tints over solid blocks.
    QRadialGradient glow(size / 2.0, size / 2.0, size / 2.0);
    glow.setColorAt(0.72, QColor(theme::kAccent));
    glow.setColorAt(1.0, QColor(0x7C, 0x5C, 0xFC, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(0, 0, size, size);

    // Solid violet core circle.
    p.setBrush(QColor(theme::kAccent));
    p.drawEllipse(6, 6, size - 12, size - 12);

    // Eye shape (almond outline) in white - keeps the eye-care motif from
    // the original reference design, just recolored.
    QPainterPath eye;
    eye.moveTo(12, 32);
    eye.cubicTo(21, 16, 43, 16, 52, 32);
    eye.cubicTo(43, 48, 21, 48, 12, 32);
    p.setBrush(Qt::white);
    p.drawPath(eye);

    // Pupil.
    p.setBrush(QColor(theme::kAccent));
    p.drawEllipse(QPointF(32, 32), 8, 8);

    p.end();
    return QIcon(pixmap);
}

} // namespace careueyes::ui
