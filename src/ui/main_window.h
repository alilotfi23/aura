#pragma once
//
// main_window.h
//
// Frameless top-level window reproducing the reference screenshot layout:
// custom title bar, teal left sidebar nav (Display/Timer/Focus/Options/
// About), a Display page with two bubble sliders (temperature, brightness),
// a sunrise/sunset toggle, and a grid of preset buttons. Backed by
// careueyes_core for the actual gamma-ramp application.
//
#include <QWidget>
#include <QPoint>
#include <memory>

#include "gamma/gamma_backend.h"
#include "gamma/color_filter_backend.h"

class QListWidget;
class QStackedWidget;
class QLabel;
class QPushButton;
class QButtonGroup;
class QSystemTrayIcon;

namespace careueyes::ui {

class BubbleSlider;
class ToggleSwitch;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    // Frameless-window dragging.
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QWidget* buildTitleBar();
    QWidget* buildSidebar();
    QWidget* buildDisplayPage();
    QWidget* buildPlaceholderPage(const QString& title, const QString& body);
    void buildTrayIcon();

    void applyCurrentSettings();
    void applyPreset(int index);
    void resetToNormal();
    void updateStatusText();

    std::unique_ptr<IGammaBackend> gammaBackend_;
    std::unique_ptr<IColorFilterBackend> colorFilterBackend_;

    QStackedWidget* pages_ = nullptr;
    BubbleSlider* tempSlider_ = nullptr;
    BubbleSlider* brightnessSlider_ = nullptr;
    ToggleSwitch* sunToggle_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QButtonGroup* presetGroup_ = nullptr;

    QSystemTrayIcon* trayIcon_ = nullptr;

    QPoint dragStartPos_;
    bool dragging_ = false;

    bool paused_ = true;    // "Pause" preset = normal display, matches screenshot default
    bool invert_ = false;   // Editing preset: screen colors inverted
    bool grayscale_ = false; // Reading preset: screen desaturated (Windows only, see color_filter_backend.h)
};

} // namespace careueyes::ui
