#pragma once
#ifndef _WIN32
#include <graphics.h>
#if defined(__APPLE__)
#include <CoreGraphics/CoreGraphics.h>
#elif defined(__linux__)
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#else
#error "Native desktop support requires macOS or Linux with X11."
#endif

namespace native_desktop {
#if defined(__linux__)
inline Display* display() {
    struct Connection {
        Display* value = XOpenDisplay(nullptr);
        ~Connection() { if (value) XCloseDisplay(value); }
    };
    static Connection connection;
    return connection.value;
}
#endif

inline bool screen_size(int& width, int& height) {
#if defined(__APPLE__)
    const CGDirectDisplayID displayId = CGMainDisplayID();
    if (!CGDisplayIsActive(displayId)) return false;
    // Logical desktop coordinates, not backing pixel dimensions.
    const CGRect bounds = CGDisplayBounds(displayId);
    width = static_cast<int>(bounds.size.width);
    height = static_cast<int>(bounds.size.height);
    return width > 0 && height > 0;
#elif defined(__linux__)
    if (Display* d = display()) {
        // Match the default X11 screen used by EGE to create its window.
        width = DisplayWidth(d, DefaultScreen(d));
        height = DisplayHeight(d, DefaultScreen(d));
        return width > 0 && height > 0;
    }
#endif
    return false;
}

inline bool caps_lock() {
#if defined(__APPLE__)
    return (CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState) & kCGEventFlagMaskAlphaShift) != 0;
#elif defined(__linux__)
    XkbStateRec state{};
    Display* d = display();
    return d && XkbGetState(d, XkbUseCoreKbd, &state) == Success && (state.locked_mods & LockMask) != 0;
#endif
}
} // namespace native_desktop
#endif // !_WIN32
