#include "toggle_switch.h"
#include "theme.h"
#include <QPainter>
#include <QMouseEvent>

namespace careueyes::ui {

ToggleSwitch::ToggleSwitch(QWidget* parent) : QWidget(parent) {
    setCursor(Qt::PointingHandCursor);
    setFixedSize(sizeHint());
}

void ToggleSwitch::setChecked(bool checked) {
    if (checked_ == checked) return;
    checked_ = checked;
    update();
    emit toggled(checked_);
}

void ToggleSwitch::setDarkMode(bool dark) {
    if (darkMode_ == dark) return;
    darkMode_ = dark;
    update();
}

QSize ToggleSwitch::sizeHint() const {
    return QSize(44, 24);
}

void ToggleSwitch::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRectF track(0, 0, width(), height());
    const qreal radius = track.height() / 2.0;

    QColor trackColor = checked_
        ? QColor(theme::kAccent)
        : QColor(darkMode_ ? theme::kTrackInactiveOnDark : theme::kTrackInactive);
    p.setPen(Qt::NoPen);
    p.setBrush(trackColor);
    p.drawRoundedRect(track, radius, radius);

    const qreal knobDiameter = track.height() - 4;
    const qreal knobX = checked_ ? (track.width() - knobDiameter - 2) : 2;
    QRectF knob(knobX, 2, knobDiameter, knobDiameter);

    p.setBrush(Qt::white);
    p.drawEllipse(knob);
}

void ToggleSwitch::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        setChecked(!checked_);
    }
}

} // namespace careueyes::ui
