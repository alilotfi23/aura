// autostart_windows.cpp
//
// Adds/removes a value under HKEY_CURRENT_USER / Software / Microsoft /
// Windows / CurrentVersion / Run pointing at the current executable. This is the
// standard, documented per-user autostart mechanism on Windows - no admin
// rights needed since it's HKCU, not HKLM.
//
// Uses the raw Win32 registry API rather than Qt's QSettings, matching
// gamma_windows.cpp's convention: careueyes_core (this file's target) is
// linked into the Qt-less CLI and test binaries too, so nothing in it can
// depend on Qt.
//
#ifdef _WIN32

#include "autostart.h"
#include <windows.h>
#include <string>

namespace careueyes {

namespace {

const wchar_t* kRunKeyPath = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t* kValueName = L"Aura";

std::wstring currentExePath() {
    wchar_t buffer[MAX_PATH];
    DWORD len = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (len == 0 || len == MAX_PATH) return L"";
    return std::wstring(buffer, len);
}

} // namespace

bool isAutostartSupported() {
    return true;
}

bool isAutostartEnabled() {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_READ, &key) != ERROR_SUCCESS) {
        return false;
    }
    LONG result = RegQueryValueExW(key, kValueName, nullptr, nullptr, nullptr, nullptr);
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

bool setAutostartEnabled(bool enabled) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) {
        return false;
    }

    bool ok;
    if (enabled) {
        std::wstring exePath = currentExePath();
        if (exePath.empty()) {
            RegCloseKey(key);
            return false;
        }
        std::wstring quoted = L"\"" + exePath + L"\"";
        LONG result = RegSetValueExW(
            key, kValueName, 0, REG_SZ,
            reinterpret_cast<const BYTE*>(quoted.c_str()),
            static_cast<DWORD>((quoted.size() + 1) * sizeof(wchar_t)));
        ok = (result == ERROR_SUCCESS);
    } else {
        LONG result = RegDeleteValueW(key, kValueName);
        ok = (result == ERROR_SUCCESS || result == ERROR_FILE_NOT_FOUND);
    }

    RegCloseKey(key);
    return ok;
}

} // namespace careueyes

#endif // _WIN32
