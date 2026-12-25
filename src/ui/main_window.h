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
#include <QRect>
#include <QByteArray>
#include <memory>

#include "gamma/gamma_backend.h"
#include "presets.h"
#include "gamma/color_filter_backend.h"

class QStackedWidget;
class QLabel;
class QPushButton;
class QButtonGroup;
class QSystemTrayIcon;
class QSlider;
class QTimer;
class QDoubleSpinBox;
class QSpinBox;

namespace careueyes::ui {

class ToggleSwitch;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    // Frameless-window dragging.
    bool eventFilter(QObject* object, QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    QWidget* buildTitleBar();
    QWidget* buildSidebar();
    QWidget* buildDisplayPage();
    QWidget* buildOptionsPage();
    QWidget* buildTimerPage();
    QWidget* buildFocusPage();
    QWidget* buildPlaceholderPage(const QString& title, const QString& body,
                                   const QIcon& icon);
    QWidget* buildStatusCard();
    QWidget* buildInfoBanner();
    void buildTrayIcon();
    void applyTheme(bool dark);
    void checkNightLightSchedule();
    void checkEyeBreakReminder();
    void pomodoroTick();
    void updatePomodoroDisplay();
    void togglePomodoroRunning();
    void resetPomodoro();

    void applyCurrentSettings();
    bool applyDisplayEffect(int kelvin, float brightness, bool invert, bool grayscale);
    void reportDisplayResult(bool ok);
    void applyPreset(int index);
    void resetToNormal();
    void updateStatusText();
    void updateSliderBadges();
    void loadSettings();
    void saveSettings();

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
    ToggleSwitch* autostartToggle_ = nullptr;
    ToggleSwitch* eyeBreakToggle_ = nullptr;

    // --- Timer page: eye break reminders (20-20-20 rule style) ---
    QTimer* eyeBreakTimer_ = nullptr;
    bool eyeBreakEnabled_ = false;
    int eyeBreakIntervalMinutes_ = 20;

    // --- Focus page: Pomodoro-style work/break timer ---
    QTimer* pomodoroTimer_ = nullptr;
    enum class PomodoroPhase { Idle, Work, Break };
    PomodoroPhase pomodoroPhase_ = PomodoroPhase::Idle;
    bool pomodoroRunning_ = false;
    int pomodoroWorkMinutes_ = 25;
    int pomodoroBreakMinutes_ = 5;
    int pomodoroSecondsRemaining_ = 0;
    QLabel* pomodoroCountdownLabel_ = nullptr;
    QLabel* pomodoroPhaseLabel_ = nullptr;
    QPushButton* pomodoroStartPauseBtn_ = nullptr;
    QSpinBox* pomodoroWorkSpin_ = nullptr;
    QSpinBox* pomodoroBreakSpin_ = nullptr;
    QTimer* nightLightTimer_ = nullptr;
    bool nightLightEnabled_ = false;
    bool nightLightActive_ = false; // true while the auto warm override is currently applied
    // Manual location for the sunrise/sunset calculation - defaults to New
    // York since there's no geolocation in this app; editable on the
    // Options page. See scheduler/sunrise_sunset.h for the actual math.
    double locationLat_ = 40.7128;
    double locationLon_ = -74.0060;

    // --- Loaded-but-not-yet-applied settings state ---
    // QSettings is read in loadSettings(), called early in the
    // constructor before the sliders/toggles/window exist to receive the
    // values directly, so they're stashed here and applied once those
    // widgets are built (see the tail of the constructor).
    bool hasSavedSettings_ = false;
    int savedKelvin_ = 6500;
    int savedBrightness_ = 100;
    bool savedNightLightEnabled_ = false;
    QByteArray savedGeometry_;

    // The "Custom" preset isn't a fixed value like the others - it's a
    // slot that remembers whatever the user last set manually (dragging
    // a slider with no preset selected). Tracked separately from
    // savedKelvin_/savedBrightness_ above, which reflect whatever's
    // *currently* active (which might be a different, named preset).
    int customKelvin_ = kCustomKelvin;
    int customBrightness_ = kCustomBrightnessPct;

    QLabel* statusLabel_ = nullptr;
    QButtonGroup* presetGroup_ = nullptr;
    QButtonGroup* navGroup_ = nullptr;

    QPushButton* maximizeBtn_ = nullptr;
    QWidget* infoBanner_ = nullptr;

    QSystemTrayIcon* trayIcon_ = nullptr;

    Qt::Edges resizingEdges_;
    QPoint resizeStartPos_;
    QRect resizeStartGeometry_;
    QPoint dragStartPos_;
    bool dragging_ = false;

    bool paused_ = true;     // "Pause" preset = normal display, matches screenshot default
    bool invert_ = false;
    bool grayscale_ = false;
    bool readingGrayscale_ = false;
    ToggleSwitch* readingGrayscaleToggle_ = nullptr;
    bool darkMode_ = false;  // whole-window dark theme, toggled from the Display page header
    // -1 = manual/custom slider values with no preset selected; matches
    // presetGroup_ having every button unchecked. Tracked separately from
    // the button group so loadSettings() can restore this without
    // synthesizing a fake button click.
    int currentPresetIndex_ = 0;
};

} // namespace careueyes::ui
