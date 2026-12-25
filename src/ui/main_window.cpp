#include "main_window.h"
#include "toggle_switch.h"
#include "app_icon.h"
#include "icons.h"
#include "theme.h"
#include "sidebar_illustration.h"

#include "core/gamma_ramp.h"
#include "scheduler/sunrise_sunset.h"
#include "presets.h"
#include "version.h"
#include "autostart.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QButtonGroup>
#include <QSlider>
#include <QFrame>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QMouseEvent>
#include <QCloseEvent>
#include <QApplication>
#include <QSignalBlocker>
#include <QGraphicsDropShadowEffect>
#include <QTimer>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QDateTime>
#include <QSettings>
#include <QScreen>
#include <QWindow>
#include <QScrollArea>
#include <QEvent>

namespace careueyes::ui {

namespace {
constexpr int kSidebarWidth = 220;
constexpr int kWindowWidth = 980;
constexpr int kWindowHeight = 680;

struct PresetIconInfo {
    QIcon (*iconFn)(const QColor&, int);
    QColor color;
};

struct NavItem { const char* label; QIcon (*iconFn)(const QColor&, int); };
const NavItem kNavItems[] = {
    {"Display", icons::monitor},
    {"Timer",   icons::clock},
    {"Focus",   icons::target},
    {"Options", icons::gear},
    {"About",   icons::info},
};

PresetIconInfo presetIconFor(const Preset& preset) {
    if (preset.isPause)     return {icons::sparkle, QColor(theme::kIconPause)};
    if (preset.name == "Health")  return {icons::heart,   QColor(theme::kIconHealth)};
    if (preset.name == "Game")    return {icons::gamepad, QColor(theme::kIconGame)};
    if (preset.name == "Movie")   return {icons::film,    QColor(theme::kIconMovie)};
    if (preset.name == "Office")  return {icons::monitor, QColor(theme::kIconOffice)};
    if (preset.name == "Editing") return {icons::pencil,  QColor(theme::kIconEditing)};
    if (preset.name == "Reading") return {icons::book,    QColor(theme::kIconReading)};
    return {icons::sliders, QColor(theme::kIconCustom)}; // Custom
}

// Wraps content in a white rounded "card" QFrame, object name "card" so it
// picks up the shared card styling (and the dark-mode attribute-selector
// override) from the main stylesheet.
QFrame* makeCard(QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName("card");
    return card;
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground, false);
    resize(kWindowWidth, kWindowHeight);
    setMinimumSize(480, 360);
    setWindowTitle("Aura");
    setWindowIcon(makeAppIcon());
    setObjectName("mainWindow");

    // Loaded before any widgets exist, since it populates locationLat_/
    // locationLon_ (read by buildOptionsPage()'s spin boxes) and
    // darkMode_ (read by the stylesheet property below) directly. Slider
    // values, preset selection, and toggle states are stashed in
    // saved*_ members and applied at the tail of this constructor, once
    // the widgets that hold them actually exist.
    loadSettings();
    if (!savedGeometry_.isEmpty()) {
        restoreGeometry(savedGeometry_);
    }

    gammaBackend_ = createGammaBackend();
    colorFilterBackend_ = createColorFilterBackend();

    setStyleSheet(R"(
        /* Aura theme - card-based layout, modern minimal, purple/violet
           accent. Palette here should match ui/theme.h. */
        #mainWindow { background: #FFFFFF; }
        #titleBar { background: #FFFFFF; border-bottom: 1px solid #EBE8F2; }
        #titleLabel { font-weight: 700; font-size: 15px; color: #221F2E; letter-spacing: 0.2px; }
        #taglineLabel { color: #6B6775; font-size: 12px; }
        #titleBarBtn {
            border: none;
            background: transparent;
            font-size: 13px;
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

        #sidebar { background: #FFFFFF; border-right: 1px solid #EBE8F2; }

        QPushButton#navBtn {
            text-align: left;
            border: none;
            border-left: 3px solid transparent;
            background: transparent;
            color: #6B6775;
            font-size: 13px;
            padding: 10px 14px;
            border-radius: 8px;
            margin: 2px 10px;
        }
        QPushButton#navBtn:checked {
            background: #F1EDFE;
            color: #7C5CFC;
            font-weight: 600;
            border-left: 3px solid #7C5CFC;
        }
        QPushButton#navBtn:!checked:hover { background: #F7F6FB; color: #221F2E; }

        #statusCard {
            background: #F1EDFE;
            border-radius: 10px;
        }
        #statusTitle { color: #221F2E; font-weight: 600; font-size: 12px; }
        #statusSubtitle { color: #6B6775; font-size: 11px; }
        #statusDot { background: #22C55E; border-radius: 4px; }

        #contentArea, #pageScroll, #pageStack, #qt_scrollarea_viewport { background: #F5F4FC; }

        #pageTitle { color: #221F2E; font-size: 20px; font-weight: 700; }
        #pageSubtitle { color: #6B6775; font-size: 12px; }

        QFrame#card {
            background: #FFFFFF;
            border: 1px solid #ECE9F5;
            border-radius: 12px;
        }
        #cardTitle { color: #221F2E; font-size: 14px; font-weight: 600; }
        #cardSubtitle { color: #6B6775; font-size: 12px; }
        #sectionTitle { color: #221F2E; font-size: 15px; font-weight: 700; }

        #badge {
            background: #F1EDFE;
            color: #7C5CFC;
            font-weight: 700;
            font-size: 12px;
            border-radius: 11px;
            padding: 3px 12px;
        }
        #resetLink { font-size: 12px; color: #7C5CFC; font-weight: 600; }

        QSlider#tempSlider::groove:horizontal {
            height: 6px;
            border-radius: 3px;
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #4F8EF7, stop:1 #FF8A4C);
        }
        QSlider#tempSlider::handle:horizontal {
            width: 18px; height: 18px; margin: -6px 0; border-radius: 9px;
            background: white; border: 2px solid #7C5CFC;
        }
        QSlider#brightnessSlider::groove:horizontal {
            height: 6px; border-radius: 3px; background: #E5E2ED;
        }
        QSlider#brightnessSlider::sub-page:horizontal {
            background: #7C5CFC; border-radius: 3px;
        }
        QSlider#brightnessSlider::handle:horizontal {
            width: 18px; height: 18px; margin: -6px 0; border-radius: 9px;
            background: white; border: 2px solid #7C5CFC;
        }
        #sliderEndLabel { color: #6B6775; font-size: 11px; }

        QPushButton#presetBtn {
            background: #FFFFFF;
            color: #221F2E;
            border: 1px solid #ECE9F5;
            border-radius: 10px;
            padding: 10px 6px;
            font-size: 12px;
            text-align: center;
        }
        QPushButton#presetBtn:checked {
            background: #F1EDFE;
            border: 1.5px solid #7C5CFC;
            font-weight: 600;
        }
        QPushButton#presetBtn:!checked:hover { background: #FAF9FD; border: 1px solid #DCD6F5; }

        QPushButton#restoreBtn {
            background: #FFFFFF;
            color: #221F2E;
            border: 1px solid #ECE9F5;
            border-radius: 8px;
            padding: 7px 14px;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton#restoreBtn:hover { background: #FAF9FD; }

        #infoBanner { background: #F1EDFE; border-radius: 10px; }
        #infoBannerTitle { color: #221F2E; font-size: 12px; font-weight: 600; }
        #infoBannerBody { color: #6B6775; font-size: 11px; }
        #bannerCloseBtn { border: none; background: transparent; color: #6B6775; }
        #bannerCloseBtn:hover { color: #221F2E; }

        #titleSep { color: #EBE8F2; }

        /* --- Dark mode (toggled via the header sun/moon switch) ---
           Scoped via #mainWindow[dark="true"] so it reaches the sidebar
           and title bar too, not just the page content. */
        #mainWindow[dark="true"] #titleBar { background: #1E1B2E; border-bottom: 1px solid #3A3452; }
        #mainWindow[dark="true"] #titleLabel { color: #F5F4FC; }
        #mainWindow[dark="true"] #taglineLabel { color: #9C97B5; }
        #mainWindow[dark="true"] #titleSep { color: #3A3452; }
        #mainWindow[dark="true"] #titleBarBtn { color: #9C97B5; }
        #mainWindow[dark="true"] #titleBarBtn:hover { background: #2A2640; color: #F5F4FC; }
        #mainWindow[dark="true"] #closeBtn { color: #9C97B5; }

        #mainWindow[dark="true"] #sidebar { background: #1E1B2E; border-right: 1px solid #3A3452; }
        #mainWindow[dark="true"] QPushButton#navBtn { color: #9C97B5; }
        #mainWindow[dark="true"] QPushButton#navBtn:checked { background: #2A2640; color: #A78BFA; border-left: 3px solid #7C5CFC; }
        #mainWindow[dark="true"] QPushButton#navBtn:!checked:hover { background: #2A2640; color: #F5F4FC; }
        #mainWindow[dark="true"] #statusCard { background: #2A2640; }
        #mainWindow[dark="true"] #statusTitle { color: #F5F4FC; }
        #mainWindow[dark="true"] #statusSubtitle { color: #9C97B5; }

        #mainWindow[dark="true"] #contentArea, #mainWindow[dark="true"] #pageScroll, #mainWindow[dark="true"] #pageStack, #mainWindow[dark="true"] #qt_scrollarea_viewport { background: #1E1B2E; }
        #mainWindow[dark="true"] #pageTitle { color: #F5F4FC; }
        #mainWindow[dark="true"] #pageSubtitle,
        #mainWindow[dark="true"] #cardSubtitle,
        #mainWindow[dark="true"] #sliderEndLabel,
        #mainWindow[dark="true"] #statusLabel,
        #mainWindow[dark="true"] #infoBannerBody { color: #B8B3CC; }
        #mainWindow[dark="true"] #cardTitle,
        #mainWindow[dark="true"] #sectionTitle,
        #mainWindow[dark="true"] #infoBannerTitle { color: #F5F4FC; }
        #mainWindow[dark="true"] #badge { background: #3A3452; color: #C9BFF2; }
        #mainWindow[dark="true"] QFrame#card {
            background: #2A2640; border: 1px solid #3A3452;
        }
        #mainWindow[dark="true"] QPushButton#presetBtn {
            background: #2A2640; border: 1px solid #3A3452; color: #F5F4FC;
        }
        #mainWindow[dark="true"] QPushButton#presetBtn:checked {
            background: #3A3452; border: 1.5px solid #7C5CFC;
        }
        #mainWindow[dark="true"] QPushButton#restoreBtn {
            background: #2A2640; border: 1px solid #3A3452; color: #F5F4FC;
        }
        #mainWindow[dark="true"] #infoBanner { background: #2A2640; }
    )");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(buildTitleBar());

    auto* body = new QHBoxLayout();
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(0);
    body->addWidget(buildSidebar());

    contentArea_ = new QWidget(this);
    contentArea_->setObjectName("contentArea");
    auto* contentLayout = new QVBoxLayout(contentArea_);
    contentLayout->setContentsMargins(0, 0, 0, 0);

    pages_ = new QStackedWidget(contentArea_);
    pages_->setObjectName("pageStack");
    pages_->addWidget(buildDisplayPage());
    pages_->addWidget(buildTimerPage());
    pages_->addWidget(buildFocusPage());
    pages_->addWidget(buildOptionsPage());
    pages_->addWidget(buildPlaceholderPage("About", QString("Aura v%1 - built with Qt6.").arg(AURA_VERSION), icons::info(QColor(theme::kAccent), 28)));
    auto* scroll = new QScrollArea(contentArea_);
    scroll->setObjectName("pageScroll");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(pages_);
    contentLayout->addWidget(scroll);

    body->addWidget(contentArea_, 1);
    root->addLayout(body, 1);

    buildTrayIcon();

    // Restored geometry can be outside the current work area after a monitor
    // disconnect or a DPI/resolution change.
    QScreen* display = QGuiApplication::screenAt(frameGeometry().center());
    if (!display) display = QGuiApplication::primaryScreen();
    if (display && !isMaximized()) {
        const QRect available = display->availableGeometry();
        resize(size().boundedTo(available.size()));
        if (!available.contains(frameGeometry()))
            move(available.center() - rect().center());
    }
    setMouseTracking(true);
    for (auto* child : findChildren<QWidget*>()) child->setMouseTracking(true);
    qApp->installEventFilter(this);

    nightLightTimer_ = new QTimer(this);
    nightLightTimer_->setInterval(60 * 1000); // re-check once a minute
    connect(nightLightTimer_, &QTimer::timeout, this, &MainWindow::checkNightLightSchedule);

    eyeBreakTimer_ = new QTimer(this);
    connect(eyeBreakTimer_, &QTimer::timeout, this, &MainWindow::checkEyeBreakReminder);

    pomodoroTimer_ = new QTimer(this);
    pomodoroTimer_->setInterval(1000); // one tick per second
    connect(pomodoroTimer_, &QTimer::timeout, this, &MainWindow::pomodoroTick);

    connect(qApp, &QApplication::aboutToQuit, this, [this]() {
        saveSettings();
        gammaBackend_->resetAll();
        if (colorFilterBackend_) colorFilterBackend_->setGrayscale(false);
    });

    // Apply whatever was loaded by loadSettings() earlier - or, on first
    // run (no saved settings), fall back to the original default of
    // "Pause" (normal display), matching the reference screenshot.
    if (hasSavedSettings_) {
        if (currentPresetIndex_ >= 0 && presetGroup_ && presetGroup_->button(currentPresetIndex_)) {
            presetGroup_->button(currentPresetIndex_)->setChecked(true); // visual only - setChecked() doesn't emit idClicked
            applyPreset(currentPresetIndex_);
        } else {
            // Custom/manual values with no preset selected.
            { QSignalBlocker b1(tempSlider_); tempSlider_->setValue(savedKelvin_); }
            { QSignalBlocker b2(brightnessSlider_); brightnessSlider_->setValue(savedBrightness_); }
            updateSliderBadges();
            if (presetGroup_) {
                presetGroup_->setExclusive(false);
                for (auto* btn : presetGroup_->buttons()) btn->setChecked(false);
                presetGroup_->setExclusive(true);
            }
            applyCurrentSettings(); // paused_/invert_/grayscale_ already restored by loadSettings()
        }
        if (savedNightLightEnabled_ && nightLightToggle_) {
            nightLightToggle_->setChecked(true); // triggers the toggled lambda: starts the timer + applies immediately
        }
        if (eyeBreakEnabled_ && eyeBreakToggle_) {
            eyeBreakToggle_->setChecked(true); // triggers the toggled lambda: starts the reminder timer
        }
        if (darkMode_ && darkModeToggle_) {
            darkModeToggle_->setChecked(true); // triggers the toggled lambda: applyTheme(true)
        }
    } else {
        applyPreset(0); // first run: default to "Pause" (normal display)
    }
}

MainWindow::~MainWindow() = default;

QWidget* MainWindow::buildTitleBar() {
    auto* bar = new QWidget(this);
    bar->setObjectName("titleBar");
    bar->setFixedHeight(48);

    auto* layout = new QHBoxLayout(bar);
    layout->setContentsMargins(16, 0, 0, 0);
    layout->setSpacing(8);

    auto* logo = new QLabel(bar);
    logo->setPixmap(icons::sparkle(QColor(theme::kAccent), 22).pixmap(22, 22));
    layout->addWidget(logo);

    auto* title = new QLabel("Aura", bar);
    title->setObjectName("titleLabel");
    layout->addWidget(title);

    auto* sep = new QFrame(bar);
    sep->setFrameShape(QFrame::VLine);
    sep->setObjectName("titleSep");
    sep->setFixedHeight(16);
    layout->addWidget(sep);

    auto* tagline = new QLabel("Better light. Better you.", bar);
    tagline->setObjectName("taglineLabel");
    layout->addWidget(tagline);
    layout->addStretch(1);

    auto* minBtn = new QPushButton("\u2013", bar); // en-dash minimize glyph
    minBtn->setObjectName("titleBarBtn");
    connect(minBtn, &QPushButton::clicked, this, &QWidget::showMinimized);
    layout->addWidget(minBtn);

    maximizeBtn_ = new QPushButton("\u25A1", bar); // small square = maximize glyph
    maximizeBtn_->setObjectName("titleBarBtn");
    connect(maximizeBtn_, &QPushButton::clicked, this, [this]() {
        if (isMaximized()) { showNormal(); maximizeBtn_->setText(QString::fromUtf8("\u25A1")); }
        else { showMaximized(); maximizeBtn_->setText(QString::fromUtf8("\u2750")); }
    });
    layout->addWidget(maximizeBtn_);

    auto* closeBtn = new QPushButton("\u2715", bar);
    closeBtn->setObjectName("closeBtn");
    connect(closeBtn, &QPushButton::clicked, this, [this]() { hide(); }); // close-to-tray
    layout->addWidget(closeBtn);

    return bar;
}

QWidget* MainWindow::buildSidebar() {
    auto* sidebar = new QWidget(this);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(kSidebarWidth);

    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, 16, 0, 12);
    layout->setSpacing(2);

    navGroup_ = new QButtonGroup(sidebar);
    navGroup_->setExclusive(true);

    for (int i = 0; i < static_cast<int>(std::size(kNavItems)); ++i) {
        auto* btn = new QPushButton(QString("  %1").arg(kNavItems[i].label), sidebar);
        btn->setObjectName("navBtn");
        btn->setCheckable(true);
        btn->setIcon(kNavItems[i].iconFn(QColor(i == 0 ? theme::kAccent : theme::kTextSecondary), 18));
        btn->setIconSize(QSize(18, 18));
        btn->setMinimumHeight(38);
        btn->setCursor(Qt::PointingHandCursor);
        navGroup_->addButton(btn, i);
        layout->addWidget(btn);

        // Swap the icon's color to match the text color per state (QIcon
        // is a static pixmap, so re-render it rather than trying to
        // recolor via QSS, which can't reach into icon pixels). Also
        // re-applied on dark-mode toggle - see applyTheme().
        auto iconFn = kNavItems[i].iconFn;
        connect(btn, &QPushButton::toggled, btn, [this, btn, iconFn](bool checked) {
            QColor c = checked ? QColor(theme::kAccent)
                                : QColor(darkMode_ ? theme::kTextSecondaryOnDark : theme::kTextSecondary);
            btn->setIcon(iconFn(c, 18));
        });
    }
    navGroup_->button(0)->setChecked(true);
    connect(navGroup_, &QButtonGroup::idClicked, this, [this](int row) {
        if (pages_) pages_->setCurrentIndex(row);
    });

    layout->addStretch(1);

    auto* illustration = new SidebarIllustration(sidebar);
    layout->addWidget(illustration);

    auto* statusWrap = new QWidget(sidebar);
    auto* statusWrapLayout = new QVBoxLayout(statusWrap);
    statusWrapLayout->setContentsMargins(12, 8, 12, 0);
    statusWrapLayout->addWidget(buildStatusCard());
    layout->addWidget(statusWrap);

    return sidebar;
}

QWidget* MainWindow::buildStatusCard() {
    auto* card = new QFrame(this);
    card->setObjectName("statusCard");

    auto* layout = new QHBoxLayout(card);
    layout->setContentsMargins(12, 10, 10, 10);
    layout->setSpacing(10);

    auto* dot = new QLabel(card);
    dot->setObjectName("statusDot");
    dot->setFixedSize(8, 8);
    layout->addWidget(dot, 0, Qt::AlignTop);

    auto* textCol = new QVBoxLayout();
    textCol->setSpacing(1);
    auto* title = new QLabel("Aura is active", card);
    title->setObjectName("statusTitle");
    auto* subtitle = new QLabel("Protecting your eyes", card);
    subtitle->setObjectName("statusSubtitle");
    textCol->addWidget(title);
    textCol->addWidget(subtitle);
    layout->addLayout(textCol, 1);

    auto* badge = new QLabel(card);
    badge->setPixmap(icons::shieldCheck(QColor(theme::kAccent), 26).pixmap(26, 26));
    layout->addWidget(badge, 0, Qt::AlignVCenter);

    return card;
}

QWidget* MainWindow::buildInfoBanner() {
    auto* banner = new QFrame(this);
    banner->setObjectName("infoBanner");
    infoBanner_ = banner;

    auto* layout = new QHBoxLayout(banner);
    layout->setContentsMargins(14, 12, 10, 12);
    layout->setSpacing(12);

    auto* icon = new QLabel(banner);
    icon->setPixmap(icons::lightbulb(QColor(theme::kAccent), 22).pixmap(22, 22));
    layout->addWidget(icon, 0, Qt::AlignTop);

    auto* textCol = new QVBoxLayout();
    textCol->setSpacing(2);
    auto* title = new QLabel("Aura automatically restores your original display settings", banner);
    title->setObjectName("infoBannerTitle");
    title->setWordWrap(true);
    auto* body = new QLabel("when disabled or when you change modes.", banner);
    body->setObjectName("infoBannerBody");
    body->setWordWrap(true);
    textCol->addWidget(title);
    textCol->addWidget(body);
    layout->addLayout(textCol, 1);

    auto* closeBtn = new QPushButton(banner);
    closeBtn->setObjectName("bannerCloseBtn");
    closeBtn->setIcon(icons::closeX(QColor(theme::kTextSecondary), 14));
    closeBtn->setFlat(true);
    closeBtn->setCursor(Qt::PointingHandCursor);
    connect(closeBtn, &QPushButton::clicked, this, [this]() {
        if (infoBanner_) infoBanner_->hide();
    });
    layout->addWidget(closeBtn, 0, Qt::AlignTop);

    return banner;
}

QWidget* MainWindow::buildDisplayPage() {
    auto* page = new QWidget(this);
    auto* outer = new QVBoxLayout(page);
    outer->setContentsMargins(28, 22, 28, 20);
    outer->setSpacing(16);

    // --- Header row: title/subtitle + Restore Defaults + dark-mode toggle ---
    auto* headerRow = new QHBoxLayout();
    auto* headerText = new QVBoxLayout();
    headerText->setSpacing(2);
    auto* pageTitle = new QLabel("Display Settings", page);
    pageTitle->setObjectName("pageTitle");
    auto* pageSubtitle = new QLabel("Fine-tune your display to match your environment and activity.", page);
    pageSubtitle->setObjectName("pageSubtitle");
    pageSubtitle->setWordWrap(true);
    headerText->addWidget(pageTitle);
    headerText->addWidget(pageSubtitle);
    headerRow->addLayout(headerText, 1);
    headerRow->addStretch(0);

    auto* restoreBtn = new QPushButton(page);
    restoreBtn->setObjectName("restoreBtn");
    restoreBtn->setIcon(icons::restore(QColor(theme::kTextPrimary), 14));
    restoreBtn->setText("  Restore Defaults");
    restoreBtn->setCursor(Qt::PointingHandCursor);
    headerRow->addWidget(restoreBtn);
    headerRow->addSpacing(10);

    auto* modeToggleRow = new QHBoxLayout();
    modeToggleRow->setSpacing(6);
    auto* sunIcon = new QLabel(page);
    sunIcon->setObjectName("modeSunIcon");
    sunIcon->setPixmap(icons::sun(QColor(theme::kTextSecondary), 16).pixmap(16, 16));
    darkModeToggle_ = new ToggleSwitch(page);
    auto* moonIcon = new QLabel(page);
    moonIcon->setObjectName("modeMoonIcon");
    moonIcon->setPixmap(icons::moon(QColor(theme::kTextSecondary), 16).pixmap(16, 16));
    modeToggleRow->addWidget(sunIcon);
    modeToggleRow->addWidget(darkModeToggle_);
    modeToggleRow->addWidget(moonIcon);
    headerRow->addLayout(modeToggleRow);
    outer->addLayout(headerRow);

    connect(darkModeToggle_, &ToggleSwitch::toggled, this, [this](bool on) {
        applyTheme(on);
        saveSettings();
    });

    // --- Temperature + Brightness cards, side by side ---
    auto* cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(16);

    auto* tempCard = makeCard(page);
    auto* tempLayout = new QVBoxLayout(tempCard);
    tempLayout->setContentsMargins(18, 16, 18, 16);
    tempLayout->setSpacing(10);

    auto* tempHeader = new QHBoxLayout();
    auto* tempIcon = new QLabel(tempCard);
    tempIcon->setPixmap(icons::thermometer(QColor(theme::kAccent), 20).pixmap(20, 20));
    auto* tempTitle = new QLabel("Color Temperature", tempCard);
    tempTitle->setObjectName("cardTitle");
    tempHeader->addWidget(tempIcon);
    tempHeader->addSpacing(4);
    tempHeader->addWidget(tempTitle);
    tempHeader->addStretch(1);
    tempBadge_ = new QLabel(tempCard);
    tempBadge_->setObjectName("badge");
    tempHeader->addWidget(tempBadge_);
    auto* resetLink = new QLabel("<a href='#'>Reset</a>", tempCard);
    resetLink->setObjectName("resetLink");
    resetLink->setTextInteractionFlags(Qt::TextBrowserInteraction);
    resetLink->setCursor(Qt::PointingHandCursor);
    tempHeader->addSpacing(6);
    tempHeader->addWidget(resetLink);
    tempLayout->addLayout(tempHeader);

    tempSlider_ = new QSlider(Qt::Horizontal, tempCard);
    tempSlider_->setObjectName("tempSlider");
    tempSlider_->setMinimum(1000);
    tempSlider_->setMaximum(10000);
    tempSlider_->setValue(savedKelvin_);
    tempLayout->addWidget(tempSlider_);

    auto* tempLabelsRow = new QHBoxLayout();
    auto* tempLeftLbl = new QLabel("More Warm", tempCard);
    auto* tempRightLbl = new QLabel("Less Warm", tempCard);
    tempLeftLbl->setObjectName("sliderEndLabel");
    tempRightLbl->setObjectName("sliderEndLabel");
    tempRightLbl->setAlignment(Qt::AlignRight);
    tempLabelsRow->addWidget(tempLeftLbl);
    tempLabelsRow->addWidget(tempRightLbl);
    tempLayout->addLayout(tempLabelsRow);
    cardsRow->addWidget(tempCard, 1);

    auto* brightCard = makeCard(page);
    auto* brightLayout = new QVBoxLayout(brightCard);
    brightLayout->setContentsMargins(18, 16, 18, 16);
    brightLayout->setSpacing(10);

    auto* brightHeader = new QHBoxLayout();
    auto* brightIcon = new QLabel(brightCard);
    brightIcon->setPixmap(icons::sun(QColor(theme::kAccent), 20).pixmap(20, 20));
    auto* brightTitle = new QLabel("Brightness", brightCard);
    brightTitle->setObjectName("cardTitle");
    brightHeader->addWidget(brightIcon);
    brightHeader->addSpacing(4);
    brightHeader->addWidget(brightTitle);
    brightHeader->addStretch(1);
    brightnessBadge_ = new QLabel(brightCard);
    brightnessBadge_->setObjectName("badge");
    brightHeader->addWidget(brightnessBadge_);
    brightLayout->addLayout(brightHeader);

    brightnessSlider_ = new QSlider(Qt::Horizontal, brightCard);
    brightnessSlider_->setObjectName("brightnessSlider");
    brightnessSlider_->setMinimum(10);
    brightnessSlider_->setMaximum(100);
    brightnessSlider_->setValue(savedBrightness_);
    brightLayout->addWidget(brightnessSlider_);

    auto* brightLabelsRow = new QHBoxLayout();
    auto* brightLeftLbl = new QLabel("Less Bright", brightCard);
    auto* brightRightLbl = new QLabel("More Bright", brightCard);
    brightLeftLbl->setObjectName("sliderEndLabel");
    brightRightLbl->setObjectName("sliderEndLabel");
    brightRightLbl->setAlignment(Qt::AlignRight);
    brightLabelsRow->addWidget(brightLeftLbl);
    brightLabelsRow->addWidget(brightRightLbl);
    brightLayout->addLayout(brightLabelsRow);
    cardsRow->addWidget(brightCard, 1);

    outer->addLayout(cardsRow);

    auto commonSliderChange = [this]() {
        paused_ = false;
        invert_ = false;
        grayscale_ = false;
        currentPresetIndex_ = -1;
        // Remember this as the "Custom" slot's value - it's not a fixed
        // preset value, it's whatever the user last set manually.
        customKelvin_ = tempSlider_->value();
        customBrightness_ = brightnessSlider_->value();
        if (presetGroup_) {
            presetGroup_->setExclusive(false);
            for (auto* btn : presetGroup_->buttons()) btn->setChecked(false);
            presetGroup_->setExclusive(true);
        }
        updateSliderBadges();
        applyCurrentSettings();
    };
    connect(tempSlider_, &QSlider::valueChanged, this, commonSliderChange);
    connect(brightnessSlider_, &QSlider::valueChanged, this, commonSliderChange);
    connect(tempSlider_, &QSlider::sliderReleased, this, &MainWindow::saveSettings);
    connect(brightnessSlider_, &QSlider::sliderReleased, this, &MainWindow::saveSettings);
    connect(resetLink, &QLabel::linkActivated, this, [this](const QString&) {
        { QSignalBlocker b1(tempSlider_); tempSlider_->setValue(6500); }
        { QSignalBlocker b2(brightnessSlider_); brightnessSlider_->setValue(100); }
        updateSliderBadges();
        paused_ = true;
        invert_ = false;
        grayscale_ = false;
        currentPresetIndex_ = 0;
        if (nightLightToggle_ && nightLightToggle_->isChecked()) nightLightToggle_->setChecked(false);
        resetToNormal();
        saveSettings();
    });
    connect(restoreBtn, &QPushButton::clicked, resetLink, [resetLink]() {
        emit resetLink->linkActivated(QString());
    });

    // --- Night Light card ---
    auto* nightCard = makeCard(page);
    auto* nightLayout = new QHBoxLayout(nightCard);
    nightLayout->setContentsMargins(18, 14, 18, 14);
    nightLayout->setSpacing(12);
    auto* nightIcon = new QLabel(nightCard);
    nightIcon->setPixmap(icons::moon(QColor(theme::kAccent), 20).pixmap(20, 20));
    nightLayout->addWidget(nightIcon, 0, Qt::AlignTop);
    auto* nightText = new QVBoxLayout();
    nightText->setSpacing(2);
    auto* nightTitle = new QLabel("Night Light", nightCard);
    nightTitle->setObjectName("cardTitle");
    auto* nightSubtitle = new QLabel("Reduce blue light and make colors warmer at night.", nightCard);
    nightSubtitle->setObjectName("cardSubtitle");
    nightSubtitle->setWordWrap(true);
    nightText->addWidget(nightTitle);
    nightText->addWidget(nightSubtitle);
    nightLayout->addLayout(nightText, 1);
    nightLightToggle_ = new ToggleSwitch(nightCard);
    nightLightToggle_->setObjectName("nightLightToggle");
    nightLayout->addWidget(nightLightToggle_, 0, Qt::AlignVCenter);
    outer->addWidget(nightCard);

    connect(nightLightToggle_, &ToggleSwitch::toggled, this, [this](bool on) {
        nightLightEnabled_ = on;
        if (on) {
            nightLightTimer_->start();
            checkNightLightSchedule(); // apply immediately rather than waiting up to 60s
        } else {
            nightLightTimer_->stop();
            if (nightLightActive_) {
                nightLightActive_ = false;
                applyCurrentSettings(); // hand control back to whatever the sliders/preset show
            }
        }
        saveSettings();
    });

    // --- Light Mode section (preset grid) ---
    auto* modeCard = makeCard(page);
    auto* modeLayout = new QVBoxLayout(modeCard);
    modeLayout->setContentsMargins(18, 16, 18, 16);
    modeLayout->setSpacing(10);

    auto* modeTitle = new QLabel("Light Mode", modeCard);
    modeTitle->setObjectName("sectionTitle");
    modeLayout->addWidget(modeTitle);
    auto* modeSubtitle = new QLabel("Choose a mode that best suits your activity.", modeCard);
    modeSubtitle->setObjectName("cardSubtitle");
    modeLayout->addWidget(modeSubtitle);

    auto* grid = new QGridLayout();
    grid->setSpacing(12);
    presetGroup_ = new QButtonGroup(modeCard);
    presetGroup_->setExclusive(true);

    const auto& presets = builtinPresets();
    for (size_t i = 0; i < presets.size(); ++i) {
        const Preset& preset = presets[i];
        PresetIconInfo iconInfo = presetIconFor(preset);

        auto* btn = new QPushButton(modeCard);
        btn->setObjectName("presetBtn");
        btn->setCheckable(true);
        btn->setMinimumHeight(46);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(iconInfo.iconFn(iconInfo.color, 18));
        btn->setIconSize(QSize(18, 18));
        btn->setText(QString("  %1").arg(QString::fromStdString(preset.name)));
        btn->setLayoutDirection(Qt::LeftToRight);

        int row = static_cast<int>(i) / 4;
        int col = static_cast<int>(i) % 4;
        grid->addWidget(btn, row, col);
        presetGroup_->addButton(btn, static_cast<int>(i));
    }
    presetGroup_->button(0)->setChecked(true); // Pause selected by default
    connect(presetGroup_, &QButtonGroup::idClicked, this, &MainWindow::applyPreset);
    modeLayout->addLayout(grid);
    outer->addWidget(modeCard);

    statusLabel_ = new QLabel(page);
    statusLabel_->setObjectName("statusLabel");
    statusLabel_->setWordWrap(true);
    statusLabel_->hide(); // status text now conveyed by the card/badge state; kept for logic reuse
    outer->addWidget(statusLabel_);

    outer->addWidget(buildInfoBanner());

    updateSliderBadges();
    return page;
}

QWidget* MainWindow::buildPlaceholderPage(const QString& title, const QString& body, const QIcon& icon) {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(10);

    auto* headerRow = new QHBoxLayout();
    auto* iconLbl = new QLabel(page);
    iconLbl->setPixmap(icon.pixmap(28, 28));
    headerRow->addWidget(iconLbl);
    auto* titleLbl = new QLabel(title, page);
    titleLbl->setObjectName("pageTitle");
    headerRow->addWidget(titleLbl);
    headerRow->addStretch(1);
    layout->addLayout(headerRow);

    auto* bodyLbl = new QLabel(body, page);
    bodyLbl->setObjectName("pageSubtitle");
    bodyLbl->setWordWrap(true);
    layout->addWidget(bodyLbl);

    layout->addStretch(1);
    return page;
}

QWidget* MainWindow::buildOptionsPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);

    auto* headerRow = new QHBoxLayout();
    auto* iconLbl = new QLabel(page);
    iconLbl->setPixmap(icons::gear(QColor(theme::kAccent), 28).pixmap(28, 28));
    headerRow->addWidget(iconLbl);
    auto* titleLbl = new QLabel("Options", page);
    titleLbl->setObjectName("pageTitle");
    headerRow->addWidget(titleLbl);
    headerRow->addStretch(1);
    layout->addLayout(headerRow);

    auto* subtitleLbl = new QLabel("App preferences.", page);
    subtitleLbl->setObjectName("pageSubtitle");
    layout->addWidget(subtitleLbl);

    auto* locationCard = makeCard(page);
    auto* locLayout = new QVBoxLayout(locationCard);
    locLayout->setContentsMargins(18, 16, 18, 16);
    locLayout->setSpacing(8);

    auto* locTitle = new QLabel("Location", locationCard);
    locTitle->setObjectName("cardTitle");
    locLayout->addWidget(locTitle);
    auto* locSubtitle = new QLabel(
        "Used to calculate today's sunrise/sunset for Night Light's auto "
        "schedule. Not detected automatically - enter your coordinates "
        "manually (e.g. from a maps app).", locationCard);
    locSubtitle->setObjectName("cardSubtitle");
    locSubtitle->setWordWrap(true);
    locLayout->addWidget(locSubtitle);

    auto* fieldsRow = new QHBoxLayout();
    fieldsRow->setSpacing(16);

    auto* latCol = new QVBoxLayout();
    auto* latLabel = new QLabel("Latitude", locationCard);
    latLabel->setObjectName("sliderEndLabel");
    auto* latSpin = new QDoubleSpinBox(locationCard);
    latSpin->setRange(-90.0, 90.0);
    latSpin->setDecimals(4);
    latSpin->setValue(locationLat_);
    latSpin->setSuffix(QString::fromUtf8("\u00B0"));
    latCol->addWidget(latLabel);
    latCol->addWidget(latSpin);
    fieldsRow->addLayout(latCol);

    auto* lonCol = new QVBoxLayout();
    auto* lonLabel = new QLabel("Longitude", locationCard);
    lonLabel->setObjectName("sliderEndLabel");
    auto* lonSpin = new QDoubleSpinBox(locationCard);
    lonSpin->setRange(-180.0, 180.0);
    lonSpin->setDecimals(4);
    lonSpin->setValue(locationLon_);
    lonSpin->setSuffix(QString::fromUtf8("\u00B0"));
    lonCol->addWidget(lonLabel);
    lonCol->addWidget(lonSpin);
    fieldsRow->addLayout(lonCol);
    fieldsRow->addStretch(1);

    locLayout->addLayout(fieldsRow);
    layout->addWidget(locationCard);

    connect(latSpin, &QDoubleSpinBox::valueChanged, this, [this](double v) {
        locationLat_ = v;
        if (nightLightEnabled_) checkNightLightSchedule();
        saveSettings();
    });
    connect(lonSpin, &QDoubleSpinBox::valueChanged, this, [this](double v) {
        locationLon_ = v;
        if (nightLightEnabled_) checkNightLightSchedule();
        saveSettings();
    });

    // Reading stays comfortably warm by default; grayscale is optional.
    auto* readingCard = makeCard(page);
    auto* readingLayout = new QHBoxLayout(readingCard);
    readingLayout->setContentsMargins(18, 14, 18, 14);
    auto* readingText = new QVBoxLayout();
    auto* readingTitle = new QLabel("Reading grayscale", readingCard);
    readingTitle->setObjectName("cardTitle");
    auto* readingSubtitle = new QLabel("Use monochrome colors instead of the warm tint in Reading mode.", readingCard);
    readingSubtitle->setObjectName("cardSubtitle");
    readingSubtitle->setWordWrap(true);
    readingText->addWidget(readingTitle);
    readingText->addWidget(readingSubtitle);
    readingLayout->addLayout(readingText, 1);
    readingGrayscaleToggle_ = new ToggleSwitch(readingCard);
    readingGrayscaleToggle_->setObjectName("readingGrayscaleToggle");
    readingGrayscaleToggle_->setChecked(readingGrayscale_);
    readingGrayscaleToggle_->setEnabled(colorFilterBackend_ && colorFilterBackend_->isSupported());
    readingLayout->addWidget(readingGrayscaleToggle_, 0, Qt::AlignVCenter);
    layout->addWidget(readingCard);
    connect(readingGrayscaleToggle_, &ToggleSwitch::toggled, this, [this](bool on) {
        readingGrayscale_ = on;
        if (currentPresetIndex_ >= 0 && currentPresetIndex_ < static_cast<int>(builtinPresets().size())
            && builtinPresets()[currentPresetIndex_].name == "Reading") {
            grayscale_ = on;
            applyCurrentSettings();
        }
        saveSettings();
    });

    // --- Autostart card ---
    auto* autostartCard = makeCard(page);
    auto* autostartLayout = new QHBoxLayout(autostartCard);
    autostartLayout->setContentsMargins(18, 14, 18, 14);
    autostartLayout->setSpacing(12);

    auto* autostartIcon = new QLabel(autostartCard);
    autostartIcon->setPixmap(icons::power(QColor(theme::kAccent), 20).pixmap(20, 20));
    autostartLayout->addWidget(autostartIcon, 0, Qt::AlignTop);

    auto* autostartText = new QVBoxLayout();
    autostartText->setSpacing(2);
    auto* autostartTitle = new QLabel("Launch at login", autostartCard);
    autostartTitle->setObjectName("cardTitle");
    autostartText->addWidget(autostartTitle);

    const bool autostartSupported = isAutostartSupported();
    auto* autostartSubtitle = new QLabel(
        autostartSupported
            ? "Start Aura automatically when you log in."
            : "Not available on this platform/build.",
        autostartCard);
    autostartSubtitle->setObjectName("cardSubtitle");
    autostartSubtitle->setWordWrap(true);
    autostartText->addWidget(autostartSubtitle);
    autostartLayout->addLayout(autostartText, 1);

    autostartToggle_ = new ToggleSwitch(autostartCard);
    autostartToggle_->setChecked(autostartSupported && isAutostartEnabled());
    autostartToggle_->setEnabled(autostartSupported);
    autostartLayout->addWidget(autostartToggle_, 0, Qt::AlignVCenter);
    layout->addWidget(autostartCard);

    connect(autostartToggle_, &ToggleSwitch::toggled, this, [this, autostartSubtitle](bool on) {
        bool ok = setAutostartEnabled(on);
        if (!ok) {
            // Reflect reality if the OS call failed (e.g. no write
            // permission to the registry/autostart directory) rather than
            // silently showing a toggle state that isn't actually true.
            const QSignalBlocker blocker(autostartToggle_);
            autostartToggle_->setChecked(!on);
            autostartSubtitle->setText("Couldn't update autostart - check app permissions.");
        }
    });

    layout->addStretch(1);
    return page;
}

QWidget* MainWindow::buildTimerPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);

    auto* headerRow = new QHBoxLayout();
    auto* iconLbl = new QLabel(page);
    iconLbl->setPixmap(icons::clock(QColor(theme::kAccent), 28).pixmap(28, 28));
    headerRow->addWidget(iconLbl);
    auto* titleLbl = new QLabel("Timer", page);
    titleLbl->setObjectName("pageTitle");
    headerRow->addWidget(titleLbl);
    headerRow->addStretch(1);
    layout->addLayout(headerRow);

    auto* subtitleLbl = new QLabel("Periodic reminders to rest your eyes.", page);
    subtitleLbl->setObjectName("pageSubtitle");
    layout->addWidget(subtitleLbl);

    auto* card = makeCard(page);
    auto* cardLayout = new QHBoxLayout(card);
    cardLayout->setContentsMargins(18, 14, 18, 14);
    cardLayout->setSpacing(12);

    auto* icon = new QLabel(card);
    icon->setPixmap(icons::clock(QColor(theme::kAccent), 20).pixmap(20, 20));
    cardLayout->addWidget(icon, 0, Qt::AlignTop);

    auto* textCol = new QVBoxLayout();
    textCol->setSpacing(2);
    auto* title = new QLabel("Eye break reminders", card);
    title->setObjectName("cardTitle");
    textCol->addWidget(title);
    auto* subtitle = new QLabel(
        "The 20-20-20 rule: every so often, look at something 20 feet "
        "away for 20 seconds.", card);
    subtitle->setObjectName("cardSubtitle");
    subtitle->setWordWrap(true);
    textCol->addWidget(subtitle);

    auto* intervalRow = new QHBoxLayout();
    auto* intervalLabel = new QLabel("Remind me every", card);
    intervalLabel->setObjectName("sliderEndLabel");
    auto* intervalSpin = new QSpinBox(card);
    intervalSpin->setRange(1, 180);
    intervalSpin->setValue(eyeBreakIntervalMinutes_);
    intervalSpin->setSuffix(" min");
    intervalRow->addWidget(intervalLabel);
    intervalRow->addWidget(intervalSpin);
    intervalRow->addStretch(1);
    textCol->addLayout(intervalRow);
    cardLayout->addLayout(textCol, 1);

    eyeBreakToggle_ = new ToggleSwitch(card);
    cardLayout->addWidget(eyeBreakToggle_, 0, Qt::AlignVCenter);
    layout->addWidget(card);

    connect(eyeBreakToggle_, &ToggleSwitch::toggled, this, [this](bool on) {
        eyeBreakEnabled_ = on;
        if (on) {
            eyeBreakTimer_->start(eyeBreakIntervalMinutes_ * 60 * 1000);
        } else {
            eyeBreakTimer_->stop();
        }
        saveSettings();
    });
    connect(intervalSpin, &QSpinBox::valueChanged, this, [this](int minutes) {
        eyeBreakIntervalMinutes_ = minutes;
        if (eyeBreakEnabled_) {
            eyeBreakTimer_->start(eyeBreakIntervalMinutes_ * 60 * 1000); // restart with the new interval
        }
        saveSettings();
    });

    layout->addStretch(1);
    return page;
}

QWidget* MainWindow::buildFocusPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);

    auto* headerRow = new QHBoxLayout();
    auto* iconLbl = new QLabel(page);
    iconLbl->setPixmap(icons::target(QColor(theme::kAccent), 28).pixmap(28, 28));
    headerRow->addWidget(iconLbl);
    auto* titleLbl = new QLabel("Focus", page);
    titleLbl->setObjectName("pageTitle");
    headerRow->addWidget(titleLbl);
    headerRow->addStretch(1);
    layout->addLayout(headerRow);

    auto* subtitleLbl = new QLabel("Pomodoro-style work/break sessions.", page);
    subtitleLbl->setObjectName("pageSubtitle");
    layout->addWidget(subtitleLbl);

    auto* card = makeCard(page);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 24, 24, 24);
    cardLayout->setSpacing(12);
    cardLayout->setAlignment(Qt::AlignHCenter);

    pomodoroPhaseLabel_ = new QLabel("Ready to start", card);
    pomodoroPhaseLabel_->setObjectName("cardTitle");
    pomodoroPhaseLabel_->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(pomodoroPhaseLabel_);

    pomodoroCountdownLabel_ = new QLabel(card);
    pomodoroCountdownLabel_->setAlignment(Qt::AlignHCenter);
    pomodoroCountdownLabel_->setStyleSheet("font-size: 48px; font-weight: 700; color: #7C5CFC;");
    cardLayout->addWidget(pomodoroCountdownLabel_);

    auto* buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(10);
    pomodoroStartPauseBtn_ = new QPushButton("Start", card);
    pomodoroStartPauseBtn_->setObjectName("restoreBtn");
    pomodoroStartPauseBtn_->setCursor(Qt::PointingHandCursor);
    auto* resetBtn = new QPushButton("Reset", card);
    resetBtn->setObjectName("restoreBtn");
    resetBtn->setCursor(Qt::PointingHandCursor);
    buttonRow->addStretch(1);
    buttonRow->addWidget(pomodoroStartPauseBtn_);
    buttonRow->addWidget(resetBtn);
    buttonRow->addStretch(1);
    cardLayout->addLayout(buttonRow);

    layout->addWidget(card);

    auto* settingsCard = makeCard(page);
    auto* settingsLayout = new QHBoxLayout(settingsCard);
    settingsLayout->setContentsMargins(18, 14, 18, 14);
    settingsLayout->setSpacing(24);

    auto* workCol = new QVBoxLayout();
    auto* workLabel = new QLabel("Work session", settingsCard);
    workLabel->setObjectName("sliderEndLabel");
    pomodoroWorkSpin_ = new QSpinBox(settingsCard);
    pomodoroWorkSpin_->setRange(1, 180);
    pomodoroWorkSpin_->setValue(pomodoroWorkMinutes_);
    pomodoroWorkSpin_->setSuffix(" min");
    workCol->addWidget(workLabel);
    workCol->addWidget(pomodoroWorkSpin_);
    settingsLayout->addLayout(workCol);

    auto* breakCol = new QVBoxLayout();
    auto* breakLabel = new QLabel("Break", settingsCard);
    breakLabel->setObjectName("sliderEndLabel");
    pomodoroBreakSpin_ = new QSpinBox(settingsCard);
    pomodoroBreakSpin_->setRange(1, 60);
    pomodoroBreakSpin_->setValue(pomodoroBreakMinutes_);
    pomodoroBreakSpin_->setSuffix(" min");
    breakCol->addWidget(breakLabel);
    breakCol->addWidget(pomodoroBreakSpin_);
    settingsLayout->addLayout(breakCol);
    settingsLayout->addStretch(1);

    layout->addWidget(settingsCard);
    layout->addStretch(1);

    connect(pomodoroStartPauseBtn_, &QPushButton::clicked, this, &MainWindow::togglePomodoroRunning);
    connect(resetBtn, &QPushButton::clicked, this, &MainWindow::resetPomodoro);
    connect(pomodoroWorkSpin_, &QSpinBox::valueChanged, this, [this](int minutes) {
        pomodoroWorkMinutes_ = minutes;
        if (pomodoroPhase_ == PomodoroPhase::Idle) updatePomodoroDisplay();
        saveSettings();
    });
    connect(pomodoroBreakSpin_, &QSpinBox::valueChanged, this, [this](int minutes) {
        pomodoroBreakMinutes_ = minutes;
        saveSettings();
    });

    updatePomodoroDisplay();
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

void MainWindow::applyTheme(bool dark) {
    darkMode_ = dark;

    // Repolish the whole window (not just contentArea_) so the QSS
    // attribute-selector rules below (scoped to #mainWindow[dark="true"])
    // take effect on the sidebar and title bar too, not just the page
    // content - see the earlier bug report: dark mode previously only
    // changed the content area and left the sidebar/title bar white.
    setProperty("dark", dark);
    style()->unpolish(this);
    style()->polish(this);
    for (QWidget* w : findChildren<QWidget*>()) {
        style()->unpolish(w);
        style()->polish(w);
    }
    update();

    // Re-render icons that were baked as static pixmaps at a fixed color -
    // QSS can restyle backgrounds/text/borders live via the repolish
    // above, but it has no way to recolor pixels already rendered into a
    // QIcon's pixmap, so those need to be explicitly redrawn here.
    const QColor secondary(dark ? theme::kTextSecondaryOnDark : theme::kTextSecondary);
    const QColor primary(dark ? theme::kTextPrimaryOnDark : theme::kTextPrimary);

    if (navGroup_) {
        for (QAbstractButton* btn : navGroup_->buttons()) {
            int id = navGroup_->id(btn);
            if (id < 0 || static_cast<size_t>(id) >= std::size(kNavItems)) continue;
            QColor c = btn->isChecked() ? QColor(theme::kAccent) : secondary;
            btn->setIcon(kNavItems[id].iconFn(c, 18));
        }
    }
    if (auto* restoreBtn = findChild<QPushButton*>("restoreBtn")) {
        restoreBtn->setIcon(icons::restore(primary, 14));
    }
    if (auto* sunIcon = findChild<QLabel*>("modeSunIcon")) {
        sunIcon->setPixmap(icons::sun(secondary, 16).pixmap(16, 16));
    }
    if (auto* moonIcon = findChild<QLabel*>("modeMoonIcon")) {
        moonIcon->setPixmap(icons::moon(secondary, 16).pixmap(16, 16));
    }
    if (auto* bannerClose = findChild<QPushButton*>("bannerCloseBtn")) {
        bannerClose->setIcon(icons::closeX(secondary, 14));
    }
    if (nightLightToggle_) nightLightToggle_->setDarkMode(dark);
    if (darkModeToggle_) darkModeToggle_->setDarkMode(dark);
    if (autostartToggle_) autostartToggle_->setDarkMode(dark);
    if (readingGrayscaleToggle_) readingGrayscaleToggle_->setDarkMode(dark);
}

void MainWindow::updateSliderBadges() {
    if (tempBadge_ && tempSlider_) tempBadge_->setText(QString("%1K").arg(tempSlider_->value()));
    if (brightnessBadge_ && brightnessSlider_) brightnessBadge_->setText(QString("%1%").arg(brightnessSlider_->value()));
}

void MainWindow::loadSettings() {
    QSettings settings; // uses QApplication::setOrganizationName/setApplicationName("Aura") from main_gui.cpp
    // Use presence of one key as the "has this app ever saved before?"
    // sentinel, rather than a separate bool flag that could itself get
    // out of sync with the real data.
    hasSavedSettings_ = settings.contains("display/kelvin");
    if (!hasSavedSettings_) return; // first run - member initializer defaults already apply

    savedKelvin_ = settings.value("display/kelvin", savedKelvin_).toInt();
    savedBrightness_ = settings.value("display/brightness", savedBrightness_).toInt();
    currentPresetIndex_ = settings.value("display/presetIndex", currentPresetIndex_).toInt();
    paused_ = settings.value("display/paused", paused_).toBool();
    readingGrayscale_ = settings.value("display/readingGrayscale", false).toBool();
    savedNightLightEnabled_ = settings.value("nightLight/enabled", false).toBool();
    locationLat_ = settings.value("nightLight/lat", locationLat_).toDouble();
    locationLon_ = settings.value("nightLight/lon", locationLon_).toDouble();
    darkMode_ = settings.value("ui/darkMode", darkMode_).toBool();
    savedGeometry_ = settings.value("window/geometry").toByteArray();
    customKelvin_ = settings.value("display/customKelvin", customKelvin_).toInt();
    customBrightness_ = settings.value("display/customBrightness", customBrightness_).toInt();
    eyeBreakEnabled_ = settings.value("timer/eyeBreakEnabled", false).toBool();
    eyeBreakIntervalMinutes_ = settings.value("timer/eyeBreakIntervalMinutes", eyeBreakIntervalMinutes_).toInt();
    pomodoroWorkMinutes_ = settings.value("focus/workMinutes", pomodoroWorkMinutes_).toInt();
    pomodoroBreakMinutes_ = settings.value("focus/breakMinutes", pomodoroBreakMinutes_).toInt();
}

void MainWindow::saveSettings() {
    QSettings settings;
    settings.setValue("display/kelvin", tempSlider_ ? tempSlider_->value() : savedKelvin_);
    settings.setValue("display/brightness", brightnessSlider_ ? brightnessSlider_->value() : savedBrightness_);
    settings.setValue("display/presetIndex", currentPresetIndex_);
    settings.setValue("display/paused", paused_);
    settings.setValue("display/invert", invert_);
    settings.setValue("display/grayscale", grayscale_);
    settings.setValue("display/readingGrayscale", readingGrayscale_);
    settings.setValue("display/customKelvin", customKelvin_);
    settings.setValue("display/customBrightness", customBrightness_);
    settings.setValue("nightLight/enabled", nightLightEnabled_);
    settings.setValue("nightLight/lat", locationLat_);
    settings.setValue("nightLight/lon", locationLon_);
    settings.setValue("ui/darkMode", darkMode_);
    settings.setValue("window/geometry", saveGeometry());
    settings.setValue("timer/eyeBreakEnabled", eyeBreakEnabled_);
    settings.setValue("timer/eyeBreakIntervalMinutes", eyeBreakIntervalMinutes_);
    settings.setValue("focus/workMinutes", pomodoroWorkMinutes_);
    settings.setValue("focus/breakMinutes", pomodoroBreakMinutes_);
}

bool MainWindow::applyDisplayEffect(int kelvin, float brightness, bool invert, bool grayscale) {
    // The full-screen transform supports strong warmth, dimming and inversion
    // even on drivers that reject GDI gamma ramps.
    if (colorFilterBackend_ && colorFilterBackend_->isSupported()) {
        if (colorFilterBackend_->applyDisplayEffect(kelvin, brightness, invert, grayscale))
            return true;
        colorFilterBackend_->setGrayscale(false);
    }
    const auto ramp = invert ? buildInvertedGammaRamp(kelvin, brightness)
                             : buildGammaRamp(kelvin, brightness);
    const bool gammaOk = gammaBackend_->applyRampAll(ramp);
    return gammaOk && (!grayscale || (colorFilterBackend_ && colorFilterBackend_->setGrayscale(true)));
}

void MainWindow::reportDisplayResult(bool ok) {
    updateStatusText();
    if (statusLabel_) {
        statusLabel_->setVisible(!ok);
        if (!ok) statusLabel_->setText("Display effect could not be applied on this system.");
    }
}

void MainWindow::applyCurrentSettings() {
    if (!tempSlider_ || !brightnessSlider_) return;
    if (paused_ && !nightLightActive_) {
        resetToNormal();
        return;
    }
    const bool night = nightLightEnabled_ && nightLightActive_;
    const int kelvin = night ? kNightKelvin : tempSlider_->value();
    const float brightness = night ? kNightBrightnessPct / 100.0f : brightnessSlider_->value() / 100.0f;
    reportDisplayResult(applyDisplayEffect(kelvin, brightness, night ? false : invert_, night ? false : grayscale_));
}

void MainWindow::checkNightLightSchedule() {
    if (!nightLightEnabled_) return;

    const QDateTime nowUtc = QDateTime::currentDateTimeUtc();
    const int dayOfYear = nowUtc.date().dayOfYear();
    const double nowMinutesUtc = nowUtc.time().hour() * 60.0 + nowUtc.time().minute();

    SunTimes times = calculateSunTimes(locationLat_, locationLon_, dayOfYear);

    // Polar day/night, or any other case where sunrise/sunset don't both
    // exist: leave whatever the user has set alone rather than guessing.
    if (!times.sunriseMinutesUtc || !times.sunsetMinutesUtc) {
        return;
    }

    const double sunrise = *times.sunriseMinutesUtc;
    const double sunset = *times.sunsetMinutesUtc;
    const bool isDay = sunrise <= sunset
        ? nowMinutesUtc >= sunrise && nowMinutesUtc < sunset
        : nowMinutesUtc >= sunrise || nowMinutesUtc < sunset;
    const bool isNight = !isDay;

    if (nightLightActive_ != isNight) {
        nightLightActive_ = isNight;
        if (paused_ && isNight)
            reportDisplayResult(applyDisplayEffect(kNightKelvin, kNightBrightnessPct / 100.0f, false, false));
        else
            applyCurrentSettings();
    }
}

void MainWindow::checkEyeBreakReminder() {
    if (!eyeBreakEnabled_) return;
    if (trayIcon_ && QSystemTrayIcon::isSystemTrayAvailable()) {
        trayIcon_->showMessage(
            "Time for an eye break",
            "Look at something 20 feet away for 20 seconds.",
            QSystemTrayIcon::Information,
            8000);
    }
}

void MainWindow::updatePomodoroDisplay() {
    if (!pomodoroCountdownLabel_) return;

    int secondsToShow = pomodoroSecondsRemaining_;
    if (pomodoroPhase_ == PomodoroPhase::Idle) {
        secondsToShow = pomodoroWorkMinutes_ * 60;
    }
    int minutes = secondsToShow / 60;
    int seconds = secondsToShow % 60;
    pomodoroCountdownLabel_->setText(QString("%1:%2")
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0')));

    if (pomodoroPhaseLabel_) {
        switch (pomodoroPhase_) {
            case PomodoroPhase::Idle:
                pomodoroPhaseLabel_->setText("Ready to start");
                break;
            case PomodoroPhase::Work:
                pomodoroPhaseLabel_->setText(pomodoroRunning_ ? "Focus time" : "Focus time (paused)");
                break;
            case PomodoroPhase::Break:
                pomodoroPhaseLabel_->setText(pomodoroRunning_ ? "Break time" : "Break time (paused)");
                break;
        }
    }

    if (pomodoroStartPauseBtn_) {
        pomodoroStartPauseBtn_->setText(pomodoroRunning_ ? "Pause" : "Start");
    }
}

void MainWindow::togglePomodoroRunning() {
    if (pomodoroPhase_ == PomodoroPhase::Idle) {
        pomodoroPhase_ = PomodoroPhase::Work;
        pomodoroSecondsRemaining_ = pomodoroWorkMinutes_ * 60;
    }
    pomodoroRunning_ = !pomodoroRunning_;
    if (pomodoroRunning_) {
        pomodoroTimer_->start();
    } else {
        pomodoroTimer_->stop();
    }
    updatePomodoroDisplay();
}

void MainWindow::resetPomodoro() {
    pomodoroTimer_->stop();
    pomodoroRunning_ = false;
    pomodoroPhase_ = PomodoroPhase::Idle;
    pomodoroSecondsRemaining_ = pomodoroWorkMinutes_ * 60;
    updatePomodoroDisplay();
}

void MainWindow::pomodoroTick() {
    if (!pomodoroRunning_) return;

    --pomodoroSecondsRemaining_;
    if (pomodoroSecondsRemaining_ <= 0) {
        // Phase transition: Work -> Break -> Work -> ...
        if (pomodoroPhase_ == PomodoroPhase::Work) {
            pomodoroPhase_ = PomodoroPhase::Break;
            pomodoroSecondsRemaining_ = pomodoroBreakMinutes_ * 60;
            if (trayIcon_ && QSystemTrayIcon::isSystemTrayAvailable()) {
                trayIcon_->showMessage("Focus session done", "Time for a break.",
                                       QSystemTrayIcon::Information, 8000);
            }
        } else {
            pomodoroPhase_ = PomodoroPhase::Work;
            pomodoroSecondsRemaining_ = pomodoroWorkMinutes_ * 60;
            if (trayIcon_ && QSystemTrayIcon::isSystemTrayAvailable()) {
                trayIcon_->showMessage("Break's over", "Back to focus time.",
                                       QSystemTrayIcon::Information, 8000);
            }
        }
    }
    updatePomodoroDisplay();
}

void MainWindow::applyPreset(int index) {
    const auto& presets = builtinPresets();
    if (index < 0 || static_cast<size_t>(index) >= presets.size()) return;
    const Preset& preset = presets[index];
    currentPresetIndex_ = index;

    if (preset.isPause) {
        paused_ = true;
        invert_ = false;
        grayscale_ = false;
        if (nightLightToggle_ && nightLightToggle_->isChecked()) nightLightToggle_->setChecked(false);
        { QSignalBlocker b1(tempSlider_); tempSlider_->setValue(6500); }
        { QSignalBlocker b2(brightnessSlider_); brightnessSlider_->setValue(100); }
        updateSliderBadges();
        resetToNormal();
        saveSettings();
        return;
    }

    paused_ = false;
    invert_ = preset.invert;
    grayscale_ = preset.name == "Reading" && readingGrayscale_
        && colorFilterBackend_ && colorFilterBackend_->isSupported();
    // "Custom" isn't a fixed value like the other presets - it's a slot
    // that remembers whatever the user last set manually (see
    // commonSliderChange, which keeps customKelvin_/customBrightness_
    // up to date on every manual drag).
    const bool isCustom = (preset.name == "Custom");
    const int kelvin = isCustom ? customKelvin_ : preset.kelvin;
    const int brightnessPct = isCustom ? customBrightness_ : preset.brightnessPct;
    { QSignalBlocker b1(tempSlider_); tempSlider_->setValue(kelvin); }
    { QSignalBlocker b2(brightnessSlider_); brightnessSlider_->setValue(brightnessPct); }
    updateSliderBadges();
    applyCurrentSettings();
    saveSettings();
}

void MainWindow::resetToNormal() {
    const bool gammaOk = gammaBackend_->resetAll();
    const bool filterOk = colorFilterBackend_ && colorFilterBackend_->isSupported()
        && colorFilterBackend_->setGrayscale(false);
    if (presetGroup_ && presetGroup_->button(0)) presetGroup_->button(0)->setChecked(true);
    reportDisplayResult(gammaOk || filterOk);
}

void MainWindow::updateStatusText() {
    if (!statusLabel_) return;
    if (paused_) {
        statusLabel_->setText("Maintain the system normal brightness and color temperature.");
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

bool MainWindow::eventFilter(QObject* object, QEvent* event) {
    auto* widget = qobject_cast<QWidget*>(object);
    if (!widget || widget->window() != this || isMaximized())
        return QWidget::eventFilter(object, event);
    if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseMove ||
        event->type() == QEvent::MouseButtonRelease) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        const QPoint global = mouse->globalPosition().toPoint();
        if (resizingEdges_) {
            if (event->type() == QEvent::MouseButtonRelease) {
                resizingEdges_ = {};
                releaseMouse();
                unsetCursor();
            } else if (event->type() == QEvent::MouseMove) {
                const QPoint delta = global - resizeStartPos_;
                QRect target = resizeStartGeometry_;
                if (resizingEdges_.testFlag(Qt::LeftEdge))
                    target.setLeft(qMin(target.left() + delta.x(), target.right() - minimumWidth() + 1));
                if (resizingEdges_.testFlag(Qt::RightEdge))
                    target.setRight(qMax(target.right() + delta.x(), target.left() + minimumWidth() - 1));
                if (resizingEdges_.testFlag(Qt::TopEdge))
                    target.setTop(qMin(target.top() + delta.y(), target.bottom() - minimumHeight() + 1));
                if (resizingEdges_.testFlag(Qt::BottomEdge))
                    target.setBottom(qMax(target.bottom() + delta.y(), target.top() + minimumHeight() - 1));
                setGeometry(target);
            }
            return true;
        }

        const QPoint position = mapFromGlobal(global);
        constexpr int edgeWidth = 8;
        Qt::Edges edges;
        if (position.x() < edgeWidth) edges |= Qt::LeftEdge;
        else if (position.x() >= width() - edgeWidth) edges |= Qt::RightEdge;
        if (position.y() < edgeWidth) edges |= Qt::TopEdge;
        else if (position.y() >= height() - edgeWidth) edges |= Qt::BottomEdge;

        if (event->type() == QEvent::MouseMove && !mouse->buttons()) {
            const bool horizontal = edges.testFlag(Qt::LeftEdge) || edges.testFlag(Qt::RightEdge);
            const bool vertical = edges.testFlag(Qt::TopEdge) || edges.testFlag(Qt::BottomEdge);
            if (horizontal && vertical)
                setCursor(edges.testFlag(Qt::LeftEdge) == edges.testFlag(Qt::TopEdge)
                    ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
            else if (horizontal) setCursor(Qt::SizeHorCursor);
            else if (vertical) setCursor(Qt::SizeVerCursor);
            else unsetCursor();
        }
        if (event->type() == QEvent::MouseButtonPress && mouse->button() == Qt::LeftButton && edges) {
            resizingEdges_ = edges;
            resizeStartGeometry_ = geometry();
            resizeStartPos_ = global;
            grabMouse();
            return true;
        }
    }
    return QWidget::eventFilter(object, event);
}

void MainWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && event->position().y() <= 48) {
        if (windowHandle() && windowHandle()->startSystemMove()) {
            event->accept();
            return;
        }
        dragging_ = true;
        dragStartPos_ = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent* event) {
    if (dragging_ && (event->buttons() & Qt::LeftButton) && !isMaximized()) {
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

void MainWindow::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->position().y() <= 48 && maximizeBtn_) {
        emit maximizeBtn_->clicked();
        event->accept();
    }
}

} // namespace careueyes::ui
