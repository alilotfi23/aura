#include "main_window.h"
#include "toggle_switch.h"
#include "app_icon.h"
#include "icons.h"
#include "theme.h"
#include "sidebar_illustration.h"

#include "core/gamma_ramp.h"
#include "presets.h"
#include "version.h"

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

namespace careueyes::ui {

namespace {
constexpr int kSidebarWidth = 220;
constexpr int kWindowWidth = 980;
constexpr int kWindowHeight = 680;

struct PresetIconInfo {
    QIcon (*iconFn)(const QColor&, int);
    QColor color;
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
    setMinimumSize(720, 540);
    setWindowIcon(makeAppIcon());
    setObjectName("mainWindow");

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

        #contentArea { background: #F5F4FC; }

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

        /* --- Dark mode (toggled via the header sun/moon switch) ---
           Scoped to #contentArea only - sidebar/title bar stay light,
           matching the mockup (the toggle lives in the Display page
           header, implying it affects the content view). */
        #contentArea[dark="true"] { background: #1E1B2E; }
        #contentArea[dark="true"] #pageTitle { color: #F5F4FC; }
        #contentArea[dark="true"] #pageSubtitle,
        #contentArea[dark="true"] #cardSubtitle,
        #contentArea[dark="true"] #sliderEndLabel,
        #contentArea[dark="true"] #statusLabel,
        #contentArea[dark="true"] #infoBannerBody { color: #B8B3CC; }
        #contentArea[dark="true"] #cardTitle,
        #contentArea[dark="true"] #sectionTitle,
        #contentArea[dark="true"] #infoBannerTitle { color: #F5F4FC; }
        #contentArea[dark="true"] QFrame#card {
            background: #2A2640; border: 1px solid #3A3452;
        }
        #contentArea[dark="true"] QPushButton#presetBtn {
            background: #2A2640; border: 1px solid #3A3452; color: #F5F4FC;
        }
        #contentArea[dark="true"] QPushButton#presetBtn:checked {
            background: #3A3452; border: 1.5px solid #7C5CFC;
        }
        #contentArea[dark="true"] QPushButton#restoreBtn {
            background: #2A2640; border: 1px solid #3A3452; color: #F5F4FC;
        }
        #contentArea[dark="true"] #infoBanner { background: #2A2640; }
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
    pages_->addWidget(buildDisplayPage());
    pages_->addWidget(buildPlaceholderPage("Timer", "Scheduled on/off timers go here.", icons::clock(QColor(theme::kAccent), 28)));
    pages_->addWidget(buildPlaceholderPage("Focus", "Pomodoro-style focus sessions go here.", icons::target(QColor(theme::kAccent), 28)));
    pages_->addWidget(buildPlaceholderPage("Options", "App preferences (autostart, hotkeys) go here.", icons::gear(QColor(theme::kAccent), 28)));
    pages_->addWidget(buildPlaceholderPage("About", QString("Aura v%1 - built with Qt6.").arg(AURA_VERSION), icons::info(QColor(theme::kAccent), 28)));
    contentLayout->addWidget(pages_);

    body->addWidget(contentArea_, 1);
    root->addLayout(body, 1);

    buildTrayIcon();

    connect(qApp, &QApplication::aboutToQuit, this, [this]() {
        gammaBackend_->resetAll();
        if (colorFilterBackend_) colorFilterBackend_->setGrayscale(false);
    });

    applyPreset(0); // default to "Pause" (normal display)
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
    sep->setStyleSheet("color: #EBE8F2;");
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

    struct NavItem { const char* label; QIcon (*iconFn)(const QColor&, int); };
    static const NavItem items[] = {
        {"Display", icons::monitor},
        {"Timer",   icons::clock},
        {"Focus",   icons::target},
        {"Options", icons::gear},
        {"About",   icons::info},
    };

    navGroup_ = new QButtonGroup(sidebar);
    navGroup_->setExclusive(true);

    for (int i = 0; i < static_cast<int>(std::size(items)); ++i) {
        auto* btn = new QPushButton(QString("  %1").arg(items[i].label), sidebar);
        btn->setObjectName("navBtn");
        btn->setCheckable(true);
        btn->setIcon(items[i].iconFn(QColor(i == 0 ? theme::kAccent : theme::kTextSecondary), 18));
        btn->setIconSize(QSize(18, 18));
        btn->setMinimumHeight(38);
        btn->setCursor(Qt::PointingHandCursor);
        navGroup_->addButton(btn, i);
        layout->addWidget(btn);

        // Swap the icon's color to match the text color per state (QIcon
        // is a static pixmap, so re-render it rather than trying to
        // recolor via QSS, which can't reach into icon pixels).
        auto iconFn = items[i].iconFn;
        connect(btn, &QPushButton::toggled, btn, [btn, iconFn](bool checked) {
            btn->setIcon(iconFn(QColor(checked ? theme::kAccent : theme::kTextSecondary), 18));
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
    sunIcon->setPixmap(icons::sun(QColor(theme::kTextSecondary), 16).pixmap(16, 16));
    darkModeToggle_ = new ToggleSwitch(page);
    auto* moonIcon = new QLabel(page);
    moonIcon->setPixmap(icons::moon(QColor(theme::kTextSecondary), 16).pixmap(16, 16));
    modeToggleRow->addWidget(sunIcon);
    modeToggleRow->addWidget(darkModeToggle_);
    modeToggleRow->addWidget(moonIcon);
    headerRow->addLayout(modeToggleRow);
    outer->addLayout(headerRow);

    connect(darkModeToggle_, &ToggleSwitch::toggled, this, [this](bool on) {
        applyContentTheme(on);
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
    tempSlider_->setValue(6500);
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
    brightnessSlider_->setValue(100);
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
    connect(resetLink, &QLabel::linkActivated, this, [this](const QString&) {
        { QSignalBlocker b1(tempSlider_); tempSlider_->setValue(6500); }
        { QSignalBlocker b2(brightnessSlider_); brightnessSlider_->setValue(100); }
        updateSliderBadges();
        paused_ = true;
        invert_ = false;
        grayscale_ = false;
        resetToNormal();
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
    nightLayout->addWidget(nightLightToggle_, 0, Qt::AlignVCenter);
    outer->addWidget(nightCard);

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

void MainWindow::applyContentTheme(bool dark) {
    if (!contentArea_) return;
    contentArea_->setProperty("dark", dark);
    style()->unpolish(contentArea_);
    style()->polish(contentArea_);
    for (QObject* child : contentArea_->findChildren<QWidget*>()) {
        auto* w = qobject_cast<QWidget*>(child);
        if (w) { style()->unpolish(w); style()->polish(w); }
    }
    contentArea_->update();
}

void MainWindow::updateSliderBadges() {
    if (tempBadge_ && tempSlider_) tempBadge_->setText(QString("%1K").arg(tempSlider_->value()));
    if (brightnessBadge_ && brightnessSlider_) brightnessBadge_->setText(QString("%1%").arg(brightnessSlider_->value()));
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
    { QSignalBlocker b1(tempSlider_); tempSlider_->setValue(preset.kelvin); }
    { QSignalBlocker b2(brightnessSlider_); brightnessSlider_->setValue(preset.brightnessPct); }
    updateSliderBadges();
    applyCurrentSettings();
}

void MainWindow::resetToNormal() {
    bool ok = gammaBackend_->resetAll();
    (void)ok;
    if (colorFilterBackend_) {
        colorFilterBackend_->setGrayscale(false);
    }
    if (presetGroup_ && presetGroup_->button(0)) presetGroup_->button(0)->setChecked(true);
    updateStatusText();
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

void MainWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && event->position().y() <= 48) {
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
