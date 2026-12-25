#include "ui/main_window.h"
#include "ui/toggle_switch.h"
#include "core/color_temp.h"

#include <QApplication>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QTemporaryDir>
#include <QDateTime>
#include <QThread>

#include <cmath>
#include <iostream>
#include <memory>
#include <windows.h>
#include <magnification.h>

namespace {

bool verifyEffect(int kelvin, int brightness, bool grayscale, bool invert = false) {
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
                expected = channels[col] * (grayscale ? luma[row] : expected) * (invert ? -1.0f : 1.0f);
            if (invert && row == 4 && col < 3)
                expected = channels[col];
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

    auto windowOwner = std::make_unique<careueyes::ui::MainWindow>();
    auto& window = *windowOwner;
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
            verifyEffect(preset.kelvin, preset.brightnessPct, false, preset.invert));
    }

    // Exercise every adjustable preset through its normal controls.
    for (const auto& preset : careueyes::builtinPresets()) {
        if (preset.isPause) continue;
        auto* button = presetButton(window, QString::fromStdString(preset.name));
        button->click();
        kelvin->setValue(5200);
        brightness->setValue(83);
        check((preset.name + " stays selected when adjusted").c_str(),
              button->isChecked() && verifyEffect(5200, 83, false, preset.invert));
        presetButton(window, "Pause")->click();
        button->click();
        check((preset.name + " remembers adjustment").c_str(),
              button->isChecked() && kelvin->value() == 5200 && brightness->value() == 83 &&
              verifyEffect(5200, 83, false, preset.invert));
        kelvin->setValue(preset.kelvin);
        brightness->setValue(preset.brightnessPct);
    }

    auto* editing = presetButton(window, "Editing");
    editing->click();
    for (int value : {100, 70, 50}) {
        brightness->setValue(value);
        check(("Editing inversion at " + std::to_string(value) + "%").c_str(),
              editing->isChecked() && verifyEffect(6500, value, false, true));
    }
    kelvin->setValue(5100);
    check("Editing retains inversion with adjusted temperature",
          editing->isChecked() && verifyEffect(5100, 50, false, true));

    presetButton(window, "Reading")->click();
    grayscale->setChecked(true);
    check("Reading grayscale enabled", verifyEffect(4500, 65, true));
    grayscale->setChecked(false);
    check("Reading grayscale disabled", verifyEffect(4500, 65, false));

    auto* reading = presetButton(window, "Reading");
    for (int value : {100, 70, 50}) {
        brightness->setValue(value);
        check(("Reading stays selected at " + std::to_string(value) + "%").c_str(),
              reading->isChecked() && verifyEffect(4500, value, false));
    }
    kelvin->setValue(4100);
    grayscale->setChecked(true);
    brightness->setValue(100);
    check("Reading retains grayscale and selection after adjustment",
          reading->isChecked() && verifyEffect(4100, 100, true));
    grayscale->setChecked(false);
    check("Reading retains its custom values with grayscale off",
          reading->isChecked() && verifyEffect(4100, 100, false));

    auto* game = presetButton(window, "Game");
    game->click();
    brightness->setValue(77);
    check("Game retains selection", game->isChecked() && verifyEffect(6500, 77, false));
    reading->click();
    check("Reading remembers independent changes", reading->isChecked() &&
          kelvin->value() == 4100 && brightness->value() == 100 &&
          verifyEffect(4100, 100, false));
    game->click();
    check("Game remembers independent changes", kelvin->value() == 6500 &&
          brightness->value() == 77 && verifyEffect(6500, 77, false));

    auto* custom = presetButton(window, "Custom");
    custom->click();
    check("Custom remains independent", kelvin->value() == 5500 && brightness->value() == 80);
    kelvin->setValue(4100);
    brightness->setValue(77);
    game->click();
    custom->click();
    check("Custom remembers changes", custom->isChecked() && kelvin->value() == 4100 &&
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

    // Reconstruct the window using the same isolated settings directory.
    reading->click();
    windowOwner.reset();
    careueyes::ui::MainWindow restarted;
    restarted.show();
    app.processEvents();
    auto* restoredKelvin = restarted.findChild<QSlider*>("tempSlider");
    auto* restoredBrightness = restarted.findChild<QSlider*>("brightnessSlider");
    check("Reading selection and values survive restart",
          presetButton(restarted, "Reading")->isChecked() &&
          restoredKelvin->value() == 4100 && restoredBrightness->value() == 100 &&
          verifyEffect(4100, 100, false));
    presetButton(restarted, "Game")->click();
    check("Game values survive restart", restoredKelvin->value() == 6500 &&
          restoredBrightness->value() == 77 && verifyEffect(6500, 77, false));

    presetButton(restarted, "Editing")->click();
    check("Editing values and inversion survive restart", restoredKelvin->value() == 5100 &&
          restoredBrightness->value() == 50 && verifyEffect(5100, 50, false, true));

    // Resetting the temperature retains the selected preset and brightness.
    presetButton(restarted, "Reading")->click();
    auto* resetLink = restarted.findChild<QLabel*>("resetLink");
    resetLink->linkActivated(QString());
    check("Temperature reset retains Reading", presetButton(restarted, "Reading")->isChecked() &&
          restoredKelvin->value() == 4500 && restoredBrightness->value() == 100 &&
          verifyEffect(4500, 100, false));

    for (auto* button : restarted.findChildren<QPushButton*>("restoreBtn")) {
        if (button->text().trimmed() == "Restore Defaults") button->click();
    }
    check("Restore Defaults", restoredKelvin->value() == 6500 && restoredBrightness->value() == 100 &&
          verifyEffect(6500, 100, false));
    presetButton(restarted, "Reading")->click();
    check("Restore Defaults resets saved Reading values", restoredKelvin->value() == 4500 &&
          restoredBrightness->value() == 65 && verifyEffect(4500, 65, false));
    presetButton(restarted, "Game")->click();
    check("Restore Defaults resets saved Game values", restoredBrightness->value() == 90 &&
          verifyEffect(6500, 90, false));
    presetButton(restarted, "Pause")->click();
    restoredBrightness->setValue(80);
    check("Manual adjustment from Pause selects Custom",
          presetButton(restarted, "Custom")->isChecked() && verifyEffect(6500, 80, false));
    presetButton(restarted, "Pause")->click();
    return ok ? 0 : 1;
}
