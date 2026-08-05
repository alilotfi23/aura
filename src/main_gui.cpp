// main_gui.cpp
//
// Qt GUI entry point. Keeps running in the system tray when the window is
// closed (matching the reference app's behavior) instead of quitting.
//
#include <QApplication>
#include "ui/main_window.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false); // stay alive in the tray when hidden
    app.setApplicationName("Aura");
    app.setOrganizationName("Aura");

    careueyes::ui::MainWindow window;
    window.show();

    return app.exec();
}
