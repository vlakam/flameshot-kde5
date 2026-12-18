// SPDX-License-Identifier: GPL-3.0-or-later

#include <QWidget>
#include <X11/Xlib.h>
#include <X11/extensions/Xinerama.h>

// EWMH uses Xinerama indices, which can differ from Qt's screen order.
bool spanXWaylandScreens(QWidget* widget)
{
    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        return false;
    }

    int count = 0;
    auto* screens = XineramaQueryScreens(display, &count);
    bool sent = false;
    if (screens && count > 1) {
        int top = 0, bottom = 0, left = 0, right = 0;
        for (int i = 1; i < count; ++i) {
            const auto& s = screens[i];
            if (s.y_org < screens[top].y_org) {
                top = i;
            }
            if (s.y_org + s.height > screens[bottom].y_org + screens[bottom].height) {
                bottom = i;
            }
            if (s.x_org < screens[left].x_org) {
                left = i;
            }
            if (s.x_org + s.width > screens[right].x_org + screens[right].width) {
                right = i;
            }
        }

        XEvent event = {};
        auto& message = event.xclient;
        message.type = ClientMessage;
        message.window = widget->winId();
        message.message_type =
          XInternAtom(display, "_NET_WM_FULLSCREEN_MONITORS", False);
        message.format = 32;
        message.data.l[0] = top;
        message.data.l[1] = bottom;
        message.data.l[2] = left;
        message.data.l[3] = right;
        message.data.l[4] = 1; // Application
        sent = XSendEvent(display, DefaultRootWindow(display), False,
                          SubstructureRedirectMask | SubstructureNotifyMask,
                          &event);
    }
    XFree(screens);
    XCloseDisplay(display);
    return sent;
}
