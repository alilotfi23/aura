// autostart_linux.cpp
//
// Writes/removes ~/.config/autostart/aura.desktop, per the freedesktop.org
// Desktop Application Autostart Specification. Unlike the gamma-ramp
// situation (X11 vs Wayland vs per-compositor), this really is a shared
// standard that GNOME, KDE, XFCE, and most other Linux desktop
// environments all honor - no per-desktop-environment branching needed.
//
// Uses plain C++/POSIX (fstream, readlink, mkdir) rather than Qt, matching
// gamma_x11.cpp's convention: careueyes_core (this file's target) is
// linked into the Qt-less CLI and test binaries too, so nothing in it can
// depend on Qt.
//
#if defined(__linux__)

#include "autostart.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace careueyes {

namespace {

std::string configDir() {
    const char* xdgConfig = std::getenv("XDG_CONFIG_HOME");
    if (xdgConfig && *xdgConfig) return std::string(xdgConfig);
    const char* home = std::getenv("HOME");
    if (!home) return "";
    return std::string(home) + "/.config";
}

std::string desktopFilePath() {
    std::string dir = configDir();
    if (dir.empty()) return "";
    return dir + "/autostart/aura.desktop";
}

std::string currentExePath() {
    char buffer[4096];
    ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (len <= 0) return "";
    buffer[len] = '\0';
    return std::string(buffer);
}

bool fileExists(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

// Minimal "mkdir -p" - the paths involved here are short
// (~/.config/autostart), so a simple per-character scan is plenty.
void makeDirRecursive(const std::string& path) {
    std::string current;
    for (size_t i = 0; i < path.size(); ++i) {
        current += path[i];
        if (path[i] == '/' && current.size() > 1) {
            mkdir(current.c_str(), 0755); // ignores EEXIST-style failures
        }
    }
    mkdir(path.c_str(), 0755);
}

} // namespace

bool isAutostartSupported() {
    return true;
}

bool isAutostartEnabled() {
    std::string path = desktopFilePath();
    return !path.empty() && fileExists(path);
}

bool setAutostartEnabled(bool enabled) {
    std::string path = desktopFilePath();
    if (path.empty()) return false;

    if (!enabled) {
        if (!fileExists(path)) return true;
        return std::remove(path.c_str()) == 0;
    }

    size_t lastSlash = path.find_last_of('/');
    if (lastSlash != std::string::npos) {
        makeDirRecursive(path.substr(0, lastSlash));
    }

    std::string exePath = currentExePath();
    if (exePath.empty()) return false;

    std::ofstream out(path, std::ios::out | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Name=Aura\n"
        << "Comment=Eye-care color temperature utility\n"
        << "Exec=" << exePath << "\n"
        << "Icon=aura\n"
        << "Terminal=false\n"
        << "X-GNOME-Autostart-enabled=true\n";
    out.close();
    return !out.fail();
}

} // namespace careueyes

#endif // __linux__
