#pragma once
//
// toggle_switch.h
//
// A small self-drawn on/off toggle switch (Qt doesn't ship one), used for
// "Enable sunrise/sunset feature" in the Display page, matching the pill
// switch in the reference screenshot.
//
#include <QWidget>

namespace careueyes::ui {

class ToggleSwitch : public QWidget {
    Q_OBJECT
public:
    explicit ToggleSwitch(QWidget* parent = nullptr);

    bool isChecked() const { return checked_; }
    void setChecked(bool checked);

    // Lets the toggle pick an appropriate "off" track color for dark
    // surfaces - the default kTrackInactive (a light gray) has poor
    // contrast against a dark card background.
    void setDarkMode(bool dark);

    QSize sizeHint() const override;

signals:
    void toggled(bool checked);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    bool checked_ = false;
    bool darkMode_ = false;
};

} // namespace careueyes::ui
