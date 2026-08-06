#include "app_icon.h"
#include "theme.h"
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>

namespace careueyes::ui {

namespace {

// A single 4-pointed "sparkle" star: two concave-sided triangles joined at
// their tips, drawn via cubic curves so the points taper smoothly rather
// than looking like a rigid diamond. cx/cy = center, r = point-to-point
// radius.
QPainterPath sparkleStar(qreal cx, qreal cy, qreal r) {
    QPainterPath path;
    const qreal pull = r * 0.32; // how much the sides curve inward
    path.moveTo(cx, cy - r);
    path.cubicTo(cx + pull, cy - pull, cx + pull, cy - pull, cx + r, cy);
    path.cubicTo(cx + pull, cy + pull, cx + pull, cy + pull, cx, cy + r);
    path.cubicTo(cx - pull, cy + pull, cx - pull, cy + pull, cx - r, cy);
    path.cubicTo(cx - pull, cy - pull, cx - pull, cy - pull, cx, cy - r);
    path.closeSubpath();
    return path;
}

} // namespace

QIcon makeAppIcon() {
    const int size = 64;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(theme::kAccent));

    // Main sparkle, slightly upper-left of center.
    p.drawPath(sparkleStar(26, 26, 22));
    // Small satellite sparkle, lower-right - matches the two-star "sparkles"
    // motif from the mockup's logo mark.
    p.drawPath(sparkleStar(46, 46, 9));

    p.end();
    return QIcon(pixmap);
}

} // namespace careueyes::ui
