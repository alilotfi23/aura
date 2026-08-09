// autostart_null.cpp
//
// Fallback for any platform that's neither Windows nor Linux (there's no
// macOS backend in this project - see README). Compiled only when
// neither _WIN32 nor __linux__ is defined.
//
#if !defined(_WIN32) && !defined(__linux__)

#include "autostart.h"

namespace careueyes {

bool isAutostartSupported() { return false; }
bool isAutostartEnabled() { return false; }
bool setAutostartEnabled(bool) { return false; }

} // namespace careueyes

#endif
