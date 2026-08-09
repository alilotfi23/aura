// Only meaningful on Linux, where autostart_linux.cpp provides the real
// implementation - on other platforms this is an empty translation unit,
// consistent with how the autostart_*.cpp files themselves are guarded.
#if defined(__linux__)

#include "thirdparty/catch.hpp"
#include "autostart.h"

#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace {

// Redirects HOME to a throwaway directory for the duration of one test,
// so these tests never touch the real user's actual autostart config -
// restores the original HOME on destruction (including if a REQUIRE
// fails and unwinds early, since destructors still run).
class ScopedTempHome {
public:
    ScopedTempHome() {
        const char* existing = std::getenv("HOME");
        if (existing) original_ = existing;
        hadOriginal_ = (existing != nullptr);

        path_ = "/tmp/aura_test_home_XXXXXX";
        // mkdtemp requires a mutable buffer.
        std::string templatePath = path_;
        char buf[256];
        std::snprintf(buf, sizeof(buf), "%s", templatePath.c_str());
        char* result = mkdtemp(buf);
        path_ = result ? result : "";
        setenv("HOME", path_.c_str(), 1);
        setenv("XDG_CONFIG_HOME", "", 1); // force fallback to $HOME/.config path
        unsetenv("XDG_CONFIG_HOME");
    }

    ~ScopedTempHome() {
        if (hadOriginal_) setenv("HOME", original_.c_str(), 1);
        else unsetenv("HOME");
        // Best-effort cleanup; leaving a stray /tmp dir on failure isn't
        // worth adding a recursive-delete dependency for.
        std::string cmd = "rm -rf '" + path_ + "'";
        if (!path_.empty()) {
            int rc = std::system(cmd.c_str());
            (void)rc; // best-effort cleanup; a failure here isn't test-relevant
        }
    }

    const std::string& path() const { return path_; }

private:
    std::string original_;
    bool hadOriginal_ = false;
    std::string path_;
};

bool fileExists(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

} // namespace

TEST_CASE("autostart is reported as supported on Linux", "[autostart]") {
    REQUIRE(careueyes::isAutostartSupported());
}

TEST_CASE("enabling autostart creates a .desktop file with the expected content", "[autostart]") {
    ScopedTempHome home;
    REQUIRE_FALSE(home.path().empty());

    REQUIRE_FALSE(careueyes::isAutostartEnabled()); // nothing written yet

    bool ok = careueyes::setAutostartEnabled(true);
    REQUIRE(ok);
    REQUIRE(careueyes::isAutostartEnabled());

    std::string expectedPath = home.path() + "/.config/autostart/aura.desktop";
    REQUIRE(fileExists(expectedPath));

    std::ifstream in(expectedPath);
    std::stringstream contents;
    contents << in.rdbuf();
    std::string text = contents.str();

    REQUIRE(text.find("[Desktop Entry]") != std::string::npos);
    REQUIRE(text.find("Type=Application") != std::string::npos);
    REQUIRE(text.find("Name=Aura") != std::string::npos);
    REQUIRE(text.find("Exec=") != std::string::npos);
}

TEST_CASE("disabling autostart removes the .desktop file", "[autostart]") {
    ScopedTempHome home;
    REQUIRE_FALSE(home.path().empty());

    REQUIRE(careueyes::setAutostartEnabled(true));
    REQUIRE(careueyes::isAutostartEnabled());

    REQUIRE(careueyes::setAutostartEnabled(false));
    REQUIRE_FALSE(careueyes::isAutostartEnabled());

    std::string expectedPath = home.path() + "/.config/autostart/aura.desktop";
    REQUIRE_FALSE(fileExists(expectedPath));
}

TEST_CASE("disabling autostart when it was never enabled is a harmless no-op", "[autostart]") {
    ScopedTempHome home;
    REQUIRE_FALSE(home.path().empty());

    REQUIRE_FALSE(careueyes::isAutostartEnabled());
    REQUIRE(careueyes::setAutostartEnabled(false)); // should succeed, not error
    REQUIRE_FALSE(careueyes::isAutostartEnabled());
}

#endif // __linux__
