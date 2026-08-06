#pragma once
//
// main_window.h
//
// Frameless top-level window matching the Aura mockup: custom title bar
// with logo+tagline+window controls, a white icon-labeled sidebar (with a
// decorative mountain/moon illustration and an "Aura is active" status
// card at the bottom), and a card-based Display page (temperature +
// brightness cards, a Night Light card, a Light Mode preset grid, and a
// dismissible info banner). Backed by careueyes_core for the actual
// gamma-ramp application.
//
#include <QWidget>
#include <QPoint>
#include <memory>

#include "gamma/gamma_backend.h"
#include "gamma/color_filter_backend.h"

class QStackedWidget;
class QLabel;
class QPushButton;
class QButtonGroup;
class QSystemTrayIcon;
class QSlider;
class QTimer;
class QDoubleSpinBox;

namespace careueyes::ui {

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
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    QWidget* buildTitleBar();
    QWidget* buildSidebar();
    QWidget* buildDisplayPage();
    QWidget* buildOptionsPage();
    QWidget* buildPlaceholderPage(const QString& title, const QString& body,
                                   const QIcon& icon);
    QWidget* buildStatusCard();
    QWidget* buildInfoBanner();
    void buildTrayIcon();
    void applyTheme(bool dark);
    void checkNightLightSchedule();

    void applyCurrentSettings();
    void applyPreset(int index);
    void resetToNormal();
    void updateStatusText();
    void updateSliderBadges();

    std::unique_ptr<IGammaBackend> gammaBackend_;
    std::unique_ptr<IColorFilterBackend> colorFilterBackend_;

    QStackedWidget* pages_ = nullptr;
    QWidget* contentArea_ = nullptr;

    QSlider* tempSlider_ = nullptr;
    QSlider* brightnessSlider_ = nullptr;
    QLabel* tempBadge_ = nullptr;
    QLabel* brightnessBadge_ = nullptr;

    ToggleSwitch* nightLightToggle_ = nullptr;
    ToggleSwitch* darkModeToggle_ = nullptr;
    QTimer* nightLightTimer_ = nullptr;
    bool nightLightEnabled_ = false;
    bool nightLightActive_ = false; // true while the auto warm override is currently applied
    // Manual location for the sunrise/sunset calculation - defaults to New
    // York since there's no geolocation in this app; editable on the
    // Options page. See scheduler/sunrise_sunset.h for the actual math.
    double locationLat_ = 40.7128;
    double locationLon_ = -74.0060;

    QLabel* statusLabel_ = nullptr;
    QButtonGroup* presetGroup_ = nullptr;
    QButtonGroup* navGroup_ = nullptr;

    QPushButton* maximizeBtn_ = nullptr;
    QWidget* infoBanner_ = nullptr;

    QSystemTrayIcon* trayIcon_ = nullptr;

    QPoint dragStartPos_;
    bool dragging_ = false;

    bool paused_ = true;     // "Pause" preset = normal display, matches screenshot default
    bool invert_ = false;    // Editing preset: screen colors inverted
    bool grayscale_ = false; // Reading preset: screen desaturated (Windows only, see color_filter_backend.h)
    bool darkMode_ = false;  // whole-window dark theme, toggled from the Display page header
};

} // namespace careueyes::ui
