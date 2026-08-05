#pragma once
//
// bubble_slider.h
//
// Reproduces the slider style from the reference screenshot: a horizontal
// slider with a floating "bubble" label above the handle showing the
// current value (e.g. "6500K", "100%"), and static labels below the two
// ends of the track (e.g. "More Warm" / "Less Warm").
//
#include <QWidget>
#include <functional>

class QSlider;
class QLabel;

namespace careueyes::ui {

class BubbleSlider : public QWidget {
    Q_OBJECT
public:
    // formatter: converts the raw slider int value to display text, e.g.
    // [](int v){ return QString("%1K").arg(v); }
    BubbleSlider(int minValue, int maxValue, int initialValue,
                 QString leftLabel, QString rightLabel,
                 std::function<QString(int)> formatter,
                 QWidget* parent = nullptr);

    int value() const;
    void setValue(int v);

    // Like setValue(), but does not emit valueChanged(). Used when a preset
    // (or any other programmatic caller) sets the slider position and does
    // NOT want that to be mistaken for the user manually dragging it -
    // callers connected to valueChanged() use it to detect manual edits
    // (e.g. to fall back to a "Custom" state and clear preset-only effects
    // like Editing's inversion or Reading's grayscale).
    void setValueSilently(int v);

    // Optional "Reset" link shown next to the bubble (used by the
    // temperature slider in the reference screenshot). Connect to the
    // resetRequested() signal to handle it.
    void enableResetLink(bool enabled);

signals:
    void valueChanged(int value);
    void resetRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void repositionBubble();

    QSlider* slider_;
    QLabel* bubble_;
    QLabel* resetLink_ = nullptr;
    std::function<QString(int)> formatter_;
};

} // namespace careueyes::ui
