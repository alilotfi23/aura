#include "icons.h"
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <cmath>

namespace careueyes::ui::icons {

namespace {

// Every icon is authored in a fixed 24x24 coordinate space and scaled to
// the requested pixel size, so stroke widths and proportions stay
// consistent regardless of where an icon is used (nav rail vs. card
// header vs. preset button).
template <typename DrawFn>
QIcon makeIcon(const QColor& color, int size, DrawFn draw) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 24.0, size / 24.0);

    QPen pen(color);
    pen.setWidthF(1.8);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    draw(p, color);

    p.end();
    return QIcon(pixmap);
}

QPainterPath sparklePath(qreal cx, qreal cy, qreal r) {
    QPainterPath path;
    const qreal pull = r * 0.32;
    path.moveTo(cx, cy - r);
    path.cubicTo(cx + pull, cy - pull, cx + pull, cy - pull, cx + r, cy);
    path.cubicTo(cx + pull, cy + pull, cx + pull, cy + pull, cx, cy + r);
    path.cubicTo(cx - pull, cy + pull, cx - pull, cy + pull, cx - r, cy);
    path.cubicTo(cx - pull, cy - pull, cx - pull, cy - pull, cx, cy - r);
    path.closeSubpath();
    return path;
}

} // namespace

QIcon monitor(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        p.drawRoundedRect(QRectF(3, 4, 18, 13), 2, 2);
        p.drawLine(QPointF(12, 17), QPointF(12, 20));
        p.drawLine(QPointF(8, 20), QPointF(16, 20));
    });
}

QIcon clock(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        p.drawEllipse(QPointF(12, 12), 9, 9);
        p.drawLine(QPointF(12, 12), QPointF(12, 7));
        p.drawLine(QPointF(12, 12), QPointF(16, 14));
    });
}

QIcon target(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        p.drawEllipse(QPointF(12, 12), 9, 9);
        p.drawEllipse(QPointF(12, 12), 5.5, 5.5);
        p.setBrush(c);
        p.drawEllipse(QPointF(12, 12), 2, 2);
    });
}

QIcon gear(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        p.drawEllipse(QPointF(12, 12), 6.5, 6.5);
        p.drawEllipse(QPointF(12, 12), 2, 2);
        for (int i = 0; i < 8; ++i) {
            qreal angle = i * (M_PI / 4.0);
            qreal x1 = 12 + std::cos(angle) * 8.3;
            qreal y1 = 12 + std::sin(angle) * 8.3;
            qreal x2 = 12 + std::cos(angle) * 10.5;
            qreal y2 = 12 + std::sin(angle) * 10.5;
            p.drawLine(QPointF(x1, y1), QPointF(x2, y2));
        }
    });
}

QIcon info(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        p.drawEllipse(QPointF(12, 12), 9, 9);
        p.drawLine(QPointF(12, 11), QPointF(12, 17));
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(QPointF(12, 7.3), 1.1, 1.1);
    });
}

QIcon thermometer(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        p.drawRoundedRect(QRectF(10, 3, 4, 13), 2, 2);
        p.setBrush(c);
        p.drawEllipse(QPointF(12, 18), 3.5, 3.5);
        p.drawRoundedRect(QRectF(11, 8, 2, 9), 1, 1);
    });
}

QIcon sun(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        p.drawEllipse(QPointF(12, 12), 4, 4);
        for (int i = 0; i < 8; ++i) {
            qreal angle = i * (M_PI / 4.0);
            qreal x1 = 12 + std::cos(angle) * 7;
            qreal y1 = 12 + std::sin(angle) * 7;
            qreal x2 = 12 + std::cos(angle) * 10;
            qreal y2 = 12 + std::sin(angle) * 10;
            p.drawLine(QPointF(x1, y1), QPointF(x2, y2));
        }
    });
}

QIcon moon(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        QPainterPath outer;
        outer.addEllipse(QPointF(12, 12), 8, 8);
        QPainterPath inner;
        inner.addEllipse(QPointF(16, 9), 7, 7);
        QPainterPath crescent = outer.subtracted(inner);
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(crescent);
    });
}

QIcon restore(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        QRectF rect(4, 4, 16, 16);
        p.drawArc(rect, 30 * 16, 300 * 16);
        // Arrowhead at the start of the arc (~30 degrees).
        qreal angle = 30.0 * M_PI / 180.0;
        qreal ax = 12 + std::cos(angle) * 8;
        qreal ay = 12 - std::sin(angle) * 8;
        QPainterPath arrow;
        arrow.moveTo(ax, ay);
        arrow.lineTo(ax + 3.5, ay - 1.5);
        arrow.lineTo(ax + 1.0, ay + 3.5);
        arrow.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(arrow);
    });
}

QIcon heart(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        QPainterPath path;
        path.moveTo(12, 19);
        path.cubicTo(3, 12, 5, 4.5, 10.2, 5.2);
        path.cubicTo(11.2, 5.4, 12, 6.3, 12, 7.2);
        path.cubicTo(12, 6.3, 12.8, 5.4, 13.8, 5.2);
        path.cubicTo(19, 4.5, 21, 12, 12, 19);
        path.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(path);
    });
}

QIcon gamepad(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        QPainterPath body;
        body.addRoundedRect(QRectF(2.5, 8, 19, 10), 5, 5);
        p.drawPath(body);
        // D-pad cross on the left.
        p.drawLine(QPointF(7.5, 11), QPointF(7.5, 15));
        p.drawLine(QPointF(5.5, 13), QPointF(9.5, 13));
        // Two face buttons on the right.
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(QPointF(16, 12), 1.3, 1.3);
        p.drawEllipse(QPointF(19, 14.5), 1.3, 1.3);
    });
}

QIcon film(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        // Clapperboard: angled top bar + body, with a couple of diagonal
        // stripes for the classic clapper-stick look.
        p.drawRoundedRect(QRectF(3, 9, 18, 11), 2, 2);
        QPainterPath top;
        top.moveTo(3.5, 9);
        top.lineTo(6, 4);
        top.lineTo(21, 4);
        top.lineTo(20.5, 9);
        top.closeSubpath();
        p.drawPath(top);
        p.drawLine(QPointF(9, 4.6), QPointF(7.6, 9));
        p.drawLine(QPointF(14, 4), QPointF(12.6, 9));
        p.drawLine(QPointF(19, 4), QPointF(17.6, 9));
    });
}

QIcon pencil(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        p.drawLine(QPointF(5, 19), QPointF(15.5, 8.5));
        QPainterPath tip;
        tip.moveTo(15.5, 8.5);
        tip.lineTo(18.5, 5.5);
        tip.lineTo(20.5, 7.5);
        tip.lineTo(17.5, 10.5);
        tip.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(tip);
        p.setPen(QPen(c, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath eraserEnd;
        eraserEnd.moveTo(4, 20);
        eraserEnd.lineTo(5, 19);
        eraserEnd.lineTo(6, 20);
        p.drawPath(eraserEnd);
    });
}

QIcon book(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        QPainterPath left;
        left.moveTo(12, 6);
        left.cubicTo(9.5, 4.3, 5.5, 4, 3.5, 4.8);
        left.lineTo(3.5, 18);
        left.cubicTo(5.5, 17.2, 9.5, 17.5, 12, 19);
        p.drawPath(left);
        QPainterPath right;
        right.moveTo(12, 6);
        right.cubicTo(14.5, 4.3, 18.5, 4, 20.5, 4.8);
        right.lineTo(20.5, 18);
        right.cubicTo(18.5, 17.2, 14.5, 17.5, 12, 19);
        p.drawPath(right);
        p.drawLine(QPointF(12, 6), QPointF(12, 19));
    });
}

QIcon sliders(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        struct Track { qreal x; qreal knobY; };
        const Track tracks[3] = {{6, 9}, {12, 15}, {18, 6}};
        for (const auto& t : tracks) {
            p.drawLine(QPointF(t.x, 4), QPointF(t.x, 20));
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawEllipse(QPointF(t.x, t.knobY), 2.2, 2.2);
            p.setPen(QPen(c, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        }
    });
}

QIcon shieldCheck(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        QPainterPath shield;
        shield.moveTo(12, 3);
        shield.lineTo(19.5, 6);
        shield.lineTo(19.5, 12);
        shield.cubicTo(19.5, 17, 16, 19.7, 12, 21);
        shield.cubicTo(8, 19.7, 4.5, 17, 4.5, 12);
        shield.lineTo(4.5, 6);
        shield.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(shield);

        QPen checkPen(Qt::white);
        checkPen.setWidthF(2.0);
        checkPen.setCapStyle(Qt::RoundCap);
        checkPen.setJoinStyle(Qt::RoundJoin);
        p.setPen(checkPen);
        QPainterPath check;
        check.moveTo(8.2, 12.2);
        check.lineTo(10.8, 14.8);
        check.lineTo(15.8, 9.2);
        p.drawPath(check);
    });
}

QIcon lightbulb(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        p.drawEllipse(QPointF(12, 10), 6, 6);
        p.drawLine(QPointF(9.5, 15.5), QPointF(9.5, 19));
        p.drawLine(QPointF(14.5, 15.5), QPointF(14.5, 19));
        p.drawLine(QPointF(9.8, 20.5), QPointF(14.2, 20.5));
        p.drawLine(QPointF(12, 4), QPointF(12, 5.5));
    });
}

QIcon closeX(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        p.drawLine(QPointF(6, 6), QPointF(18, 18));
        p.drawLine(QPointF(18, 6), QPointF(6, 18));
    });
}

QIcon power(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor&) {
        // Standard "power" glyph: a partial circle (gap at the top) with
        // a vertical line through the gap.
        QRectF rect(5, 5, 14, 14);
        p.drawArc(rect, 55 * 16, 250 * 16);
        p.drawLine(QPointF(12, 3), QPointF(12, 11));
    });
}

QIcon sparkle(const QColor& color, int size) {
    return makeIcon(color, size, [](QPainter& p, const QColor& c) {
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(sparklePath(10, 10, 8));
        p.drawPath(sparklePath(18, 18, 3.5));
    });
}

} // namespace careueyes::ui::icons
