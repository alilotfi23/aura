#include "main_window.h"
#include "bubble_slider.h"
#include "toggle_switch.h"
#include "app_icon.h"
#include "theme.h"

#include "core/gamma_ramp.h"
#include "presets.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QButtonGroup>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QMouseEvent>
#include <QCloseEvent>
#include <QApplication>

namespace careueyes::ui {

namespace {
constexpr int kSidebarWidth = 180;
constexpr int kWindowWidth = 720;
constexpr int kWindowHeight = 500;
}

MainWindow::MainWindow(QWidget* parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground, false);
    resize(kWindowWidth, kWindowHeight);
    setWindowIcon(makeAppIcon());
    setObjectName("mainWindow");

    gammaBackend_ = createGammaBackend();
    colorFilterBackend_ = createColorFilterBackend();

    setStyleSheet(R"(
        /* Aura theme - modern minimal, purple/violet accent.
           Palette here should match ui/theme.h (kept as literals rather
           than interpolated because Qt's QString::arg() has an ordering
           gotcha once you exceed %9 placeholders). */
        #mainWindow { background: #FFFFFF; }
        #titleBar { background: #FFFFFF; border-bottom: 1px solid #EBE8F2; }
        #titleLabel { font-weight: 600; color: #221F2E; letter-spacing: 0.2px; }
        #sidebar { background: #FBFAFD; border-right: 1px solid #EBE8F2; }
        QListWidget#navList {
            background: transparent;
            border: none;
            color: #6B6775;
            font-size: 13px;
            outline: none;
        }
        QListWidget#navList::item {
            height: 40px;
            padding-left: 20px;
            margin: 2px 10px;
            border-radius: 8px;
        }
        QListWidget#navList::item:selected {
            background: #F1EDFE;
            color: #7C5CFC;
            font-weight: 600;
        }
        QListWidget#navList::item:!selected:hover {
            background: #F5F3FA;
            color: #221F2E;
        }
        #bubbleLabel {
            background: #7C5CFC;
            color: white;
            border-radius: 6px;
            font-size: 12px;
            font-weight: 600;
        }
        #resetLink { font-size: 12px; color: #7C5CFC; }
        QSlider#bubbleSlider::groove:horizontal {
            height: 4px;
            background: #E5E2ED;
            border-radius: 2px;
        }
        QSlider#bubbleSlider::sub-page:horizontal {
            background: #7C5CFC;
            border-radius: 2px;
        }
        QSlider#bubbleSlider::handle:horizontal {
            width: 16px;
            height: 16px;
            margin: -6px 0;
            border-radius: 8px;
            background: white;
            border: 2px solid #7C5CFC;
        }
        QLabel#sliderEndLabel { color: #6B6775; font-size: 12px; }
        QPushButton#presetBtn {
            background: #FBFAFD;
            color: #6B6775;
            border: 1px solid #EBE8F2;
            border-radius: 8px;
            padding: 8px 4px;
            font-size: 12px;
        }
        QPushButton#presetBtn:checked {
            background: #7C5CFC;
            color: white;
            border: 1px solid #7C5CFC;
            font-weight: 600;
        }
        QPushButton#presetBtn:hover { background: #F1EDFE; color: #221F2E; }
        QPushButton#presetBtn:checked:hover { background: #6B46F0; }
        #statusLabel { color: #6B6775; font-size: 12px; }
        #titleBarBtn {
            border: none;
            background: transparent;
            font-size: 14px;
            color: #6B6775;
            padding: 6px 10px;
        }
        #titleBarBtn:hover { background: #F5F3FA; color: #221F2E; }
        #closeBtn {
            border: none;
            background: transparent;
            font-size: 13px;
            color: #6B6775;
            padding: 6px 12px;
        }
        #closeBtn:hover { background: #E5484D; color: white; }
    )");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(buildTitleBar());

    auto* body = new QHBoxLayout();
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(0);
    body->addWidget(buildSidebar());

    pages_ = new QStackedWidget(this);
    pages_->addWidget(buildDisplayPage());
    pages_->addWidget(buildPlaceholderPage("Timer", "Scheduled on/off timers go here."));
    pages_->addWidget(buildPlaceholderPage("Focus", "Pomodoro-style focus sessions go here."));
    pages_->addWidget(buildPlaceholderPage("Options", "App preferences (autostart, hotkeys) go here."));
    pages_->addWidget(buildPlaceholderPage("About", "Aura - built with Qt6."));
    body->addWidget(pages_, 1);

    root->addLayout(body, 1);

    buildTrayIcon();

    // Restore normal display if the app is actually quitting (not just
    // hidden to tray), so we never leave the user's screen tinted/inverted/
    // grayscale after exit.
    connect(qApp, &QApplication::aboutToQuit, this, [this]() {
        gammaBackend_->resetAll();
        if (colorFilterBackend_) colorFilterBackend_->setGrayscale(false);
    });

    // Default to "Pause" (normal display), matching the reference screenshot.
    applyPreset(0);
}

MainWindow::~MainWindow() = default;

QWidget* MainWindow::buildTitleBar() {
    auto* bar = new QWidget(this);
    bar->setObjectName("titleBar");
    bar->setFixedHeight(40);

    auto* layout = new QHBoxLayout(bar);
    layout->setContentsMargins(12, 0, 0, 0);
    layout->setSpacing(6);

    auto* icon = new QLabel(bar);
    icon->setPixmap(makeAppIcon().pixmap(18, 18));
    layout->addWidget(icon);

    auto* title = new QLabel("Aura", bar);
    title->setObjectName("titleLabel");
    layout->addWidget(title);
    layout->addStretch(1);

    auto* minBtn = new QPushButton("\u2013", bar); // en-dash as minimize glyph
    minBtn->setObjectName("titleBarBtn");
    connect(minBtn, &QPushButton::clicked, this, &QWidget::showMinimized);
    layout->addWidget(minBtn);

    auto* closeBtn = new QPushButton("\u2715", bar);
    closeBtn->setObjectName("closeBtn");
    connect(closeBtn, &QPushButton::clicked, this, [this]() {
        // Close-to-tray, like the reference app: hide instead of quitting.
        hide();
    });
    layout->addWidget(closeBtn);

    return bar;
}

QWidget* MainWindow::buildSidebar() {
    auto* sidebar = new QWidget(this);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(kSidebarWidth);

    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, 20, 0, 0);
    layout->setSpacing(0);

    auto* nav = new QListWidget(sidebar);
    nav->setObjectName("navList");
    nav->addItem("  Display");
    nav->addItem("  Timer");
    nav->addItem("  Focus");
    nav->addItem("  Options");
    nav->addItem("  About");
    nav->setCurrentRow(0);
    nav->setFrameShape(QFrame::NoFrame);
    connect(nav, &QListWidget::currentRowChanged, this, [this](int row) {
        if (pages_) pages_->setCurrentIndex(row);
    });
    layout->addWidget(nav, 1);

    return sidebar;
}

QWidget* MainWindow::buildDisplayPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(32, 28, 32, 24);
    layout->setSpacing(22);

    tempSlider_ = new BubbleSlider(
        1000, 10000, 6500, "More Warm", "Less Warm",
        [](int v) { return QString("%1K").arg(v); }, page);
    tempSlider_->enableResetLink(true);
    layout->addWidget(tempSlider_);

    brightnessSlider_ = new BubbleSlider(
        10, 100, 100, "Less Bright", "More Bright",
        [](int v) { return QString("%1%").arg(v); }, page);
    layout->addWidget(brightnessSlider_);

    connect(tempSlider_, &BubbleSlider::valueChanged, this, [this](int) {
        paused_ = false;
        invert_ = false;
        grayscale_ = false;
        if (presetGroup_) presetGroup_->setExclusive(false);
        for (auto* btn : presetGroup_->buttons()) btn->setChecked(false);
        if (presetGroup_) presetGroup_->setExclusive(true);
        applyCurrentSettings();
    });
    connect(brightnessSlider_, &BubbleSlider::valueChanged, this, [this](int) {
        paused_ = false;
        invert_ = false;
        grayscale_ = false;
        if (presetGroup_) presetGroup_->setExclusive(false);
        for (auto* btn : presetGroup_->buttons()) btn->setChecked(false);
        if (presetGroup_) presetGroup_->setExclusive(true);
        applyCurrentSettings();
    });
    connect(tempSlider_, &BubbleSlider::resetRequested, this, [this]() {
        tempSlider_->setValueSilently(6500);
        brightnessSlider_->setValueSilently(100);
        paused_ = true;
        invert_ = false;
        grayscale_ = false;
        resetToNormal();
    });

    // Sunrise/sunset toggle row.
    auto* toggleRow = new QHBoxLayout();
    sunToggle_ = new ToggleSwitch(page);
    auto* toggleLabel = new QLabel("Enable sunrise/sunset feature", page);
    toggleRow->addWidget(sunToggle_);
    toggleRow->addSpacing(10);
    toggleRow->addWidget(toggleLabel);
    toggleRow->addStretch(1);
    layout->addLayout(toggleRow);

    // Preset button grid (4 columns x 2 rows).
    auto* grid = new QGridLayout();
    grid->setSpacing(12);
    presetGroup_ = new QButtonGroup(page);
    presetGroup_->setExclusive(true);

    const auto& presets = builtinPresets();
    for (size_t i = 0; i < presets.size(); ++i) {
        auto* btn = new QPushButton(QString::fromStdString(presets[i].name), page);
        btn->setCheckable(true);
        btn->setObjectName("presetBtn");
        btn->setMinimumHeight(34);
        int row = static_cast<int>(i) / 4;
        int col = static_cast<int>(i) % 4;
        grid->addWidget(btn, row, col);
        presetGroup_->addButton(btn, static_cast<int>(i));
    }
    presetGroup_->button(0)->setChecked(true); // Pause selected by default
    connect(presetGroup_, &QButtonGroup::idClicked, this, &MainWindow::applyPreset);
    layout->addLayout(grid);

    statusLabel_ = new QLabel(page);
    statusLabel_->setObjectName("statusLabel");
    statusLabel_->setWordWrap(true);
    layout->addWidget(statusLabel_);

    layout->addStretch(1);
    return page;
}

QWidget* MainWindow::buildPlaceholderPage(const QString& title, const QString& body) {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);

    auto* titleLbl = new QLabel(title, page);
    titleLbl->setStyleSheet("font-size: 18px; font-weight: 600; color: #221F2E;");
    layout->addWidget(titleLbl);

    auto* bodyLbl = new QLabel(body, page);
    bodyLbl->setStyleSheet("color: #6B6775; margin-top: 8px;");
    bodyLbl->setWordWrap(true);
    layout->addWidget(bodyLbl);

    layout->addStretch(1);
    return page;
}

void MainWindow::buildTrayIcon() {
    trayIcon_ = new QSystemTrayIcon(makeAppIcon(), this);
    trayIcon_->setToolTip("Aura");

    auto* menu = new QMenu();
    auto* showAction = menu->addAction("Show");
    connect(showAction, &QAction::triggered, this, [this]() {
        showNormal();
        raise();
        activateWindow();
    });

    auto* pauseAction = menu->addAction("Pause (normal display)");
    connect(pauseAction, &QAction::triggered, this, [this]() {
        if (presetGroup_ && presetGroup_->button(0)) {
            presetGroup_->button(0)->setChecked(true);
        }
        applyPreset(0);
    });

    menu->addSeparator();
    auto* quitAction = menu->addAction("Quit");
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);

    trayIcon_->setContextMenu(menu);
    connect(trayIcon_, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            if (isVisible()) hide();
            else { showNormal(); raise(); activateWindow(); }
        }
    });

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        trayIcon_->show();
    }
}

void MainWindow::applyCurrentSettings() {
    if (!tempSlider_ || !brightnessSlider_) return;
    int kelvin = tempSlider_->value();
    float brightness = brightnessSlider_->value() / 100.0f;

    auto ramp = invert_
        ? careueyes::buildInvertedGammaRamp(kelvin, brightness)
        : careueyes::buildGammaRamp(kelvin, brightness);
    bool ok = gammaBackend_->applyRampAll(ramp);
    (void)ok;

    if (colorFilterBackend_) {
        colorFilterBackend_->setGrayscale(grayscale_);
    }

    updateStatusText();
}

void MainWindow::applyPreset(int index) {
    const auto& presets = builtinPresets();
    if (index < 0 || static_cast<size_t>(index) >= presets.size()) return;
    const Preset& preset = presets[index];

    if (preset.isPause) {
        paused_ = true;
        invert_ = false;
        grayscale_ = false;
        resetToNormal();
        return;
    }

    paused_ = false;
    invert_ = preset.invert;
    grayscale_ = preset.grayscale;
    tempSlider_->setValueSilently(preset.kelvin);
    brightnessSlider_->setValueSilently(preset.brightnessPct);
    applyCurrentSettings();
}

void MainWindow::resetToNormal() {
    bool ok = gammaBackend_->resetAll();
    (void)ok;
    if (colorFilterBackend_) {
        colorFilterBackend_->setGrayscale(false);
    }
    updateStatusText();
}

void MainWindow::updateStatusText() {
    if (!statusLabel_) return;
    if (paused_) {
        statusLabel_->setText(
            "Maintain the system normal brightness and color temperature.");
    } else if (grayscale_) {
        statusLabel_->setText(QString(
            "%1K, %2% brightness, and grayscale display for reading."
            "%3")
            .arg(tempSlider_->value())
            .arg(brightnessSlider_->value())
            .arg(colorFilterBackend_ && colorFilterBackend_->isSupported()
                     ? ""
                     : " (Grayscale isn't available on this platform yet - "
                       "temperature/brightness still apply.)"));
    } else if (invert_) {
        statusLabel_->setText(QString(
            "%1K, %2% brightness, with screen colors inverted for editing.")
            .arg(tempSlider_->value())
            .arg(brightnessSlider_->value()));
    } else {
        statusLabel_->setText(QString(
            "Adjust the color temperature to %1K and %2% brightness.")
            .arg(tempSlider_->value())
            .arg(brightnessSlider_->value()));
    }
}

void MainWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && event->position().y() <= 40) {
        dragging_ = true;
        dragStartPos_ = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent* event) {
    if (dragging_ && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - dragStartPos_);
        event->accept();
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        dragging_ = false;
        event->accept();
    }
}

} // namespace careueyes::ui
