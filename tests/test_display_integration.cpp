#include "ui/main_window.h"
#include "ui/toggle_switch.h"
#include "core/color_temp.h"

#include <QApplication>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QTemporaryDir>
#include <QDateTime>
#include <QThread>

#include <cmath>
#include <iostream>
#include <windows.h>
#include <magnification.h>

namespace {

bool verifyEffect(int kelvin, int brightness, bool grayscale) {
    QApplication::processEvents();
    QThread::msleep(250); // Allow the desktop compositor to apply each effect.
    QApplication::processEvents();
    MAGCOLOREFFECT actual{};
    if (!MagGetFullscreenColorEffect(&actual)) { std::cerr << "MagGetFullscreenColorEffect failed: " << GetLastError() << std::endl; return false; }
    const auto factors = careueyes::applyBrightness(
        grayscale ? careueyes::RGBFactors{} : careueyes::kelvinToRGBFactors(kelvin),
        brightness / 100.0f);
    const float channels[] = {factors.r, factors.g, factors.b};
    const float luma[] = {0.30f, 0.59f, 0.11f};
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            float expected = row == col ? 1.0f : 0.0f;
            if (row < 3 && col < 3)
                expected = channels[col] * (grayscale ? luma[row] : expected);
            if (std::abs(actual.transform[row][col] - expected) > 0.002f) { std::cerr << "Matrix [" << row << "," << col << "]: expected " << expected << ", actual " << actual.transform[row][col] << std::endl; return false; }
        }
    }
    return true;
}

QPushButton* presetButton(careueyes::ui::MainWindow& window, const QString& name) {
    for (auto* button : window.findChildren<QPushButton*>("presetBtn"))
        if (button->text().trimmed() == name) return button;
    return nullptr;
}

} // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setApplicationName("AuraDisplayIntegration");
    app.setOrganizationName("AuraTesting");
    QTemporaryDir settingsDir;
    if (!settingsDir.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());

    careueyes::ui::MainWindow window;
    window.show();
    app.processEvents();

    auto* kelvin = window.findChild<QSlider*>("tempSlider");
    auto* brightness = window.findChild<QSlider*>("brightnessSlider");
    auto* grayscale = window.findChild<careueyes::ui::ToggleSwitch*>("readingGrayscaleToggle");
    auto* night = window.findChild<careueyes::ui::ToggleSwitch*>("nightLightToggle");
    if (!kelvin || !brightness || !grayscale || !night) return 1;

    bool ok = true;
    const auto check = [&ok](const char* name, bool pass) {
        std::cout << name << ": " << (pass ? "PASS" : "FAIL") << std::endl;
        ok = pass && ok;
    };

    for (const auto& preset : careueyes::builtinPresets()) {
        auto* button = presetButton(window, QString::fromStdString(preset.name));
        if (!button) { check(preset.name.c_str(), false); continue; }
        button->click();
        check(preset.name.c_str(), kelvin->value() == preset.kelvin &&
            brightness->value() == preset.brightnessPct &&
            verifyEffect(preset.kelvin, preset.brightnessPct, false));
    }

    presetButton(window, "Reading")->click();
    grayscale->setChecked(true);
    check("Reading grayscale enabled", verifyEffect(4500, 65, true));
    grayscale->setChecked(false);
    check("Reading grayscale disabled", verifyEffect(4500, 65, false));

    kelvin->setValue(4100);
    brightness->setValue(77);
    check("Manual controls", verifyEffect(4100, 77, false));
    presetButton(window, "Game")->click();
    presetButton(window, "Custom")->click();
    check("Custom remembers changes", kelvin->value() == 4100 &&
          brightness->value() == 77 && verifyEffect(4100, 77, false));

    const auto locationFields = window.findChildren<QDoubleSpinBox*>();
    if (locationFields.size() == 2) {
        const auto now = QDateTime::currentDateTimeUtc().time();
        double lon = -(now.hour() + now.minute() / 60.0) * 15.0;
        if (lon < -180.0) lon += 360.0;
        locationFields[0]->setValue(0);
        locationFields[1]->setValue(lon);
        night->setChecked(true);
        check("Night Light", verifyEffect(careueyes::kNightKelvin, careueyes::kNightBrightnessPct, false));
        night->setChecked(false);
        check("Night Light disabled", verifyEffect(4100, 77, false));
    } else {
        check("Night Light", false);
    }

    for (auto* button : window.findChildren<QPushButton*>("restoreBtn")) {
        if (button->text().trimmed() == "Restore Defaults") button->click();
    }
    check("Restore Defaults", kelvin->value() == 6500 && brightness->value() == 100 &&
          verifyEffect(6500, 100, false));
    return ok ? 0 : 1;
}
