#include "Hotkeys.h"

#include <QGuiApplication>

#include <xcb/xcb.h>
#include <X11/Xlib.h>

#include <cstdlib>

namespace {
constexpr uint16_t baseModifiers = XCB_MOD_MASK_CONTROL | XCB_MOD_MASK_1;
constexpr uint16_t lockVariants[] = {0, XCB_MOD_MASK_LOCK, XCB_MOD_MASK_2,
                                     XCB_MOD_MASK_LOCK | XCB_MOD_MASK_2};
}

Hotkeys::Hotkeys(QObject *parent)
    : QObject(parent)
{
    qApp->installNativeEventFilter(this);
}

Hotkeys::~Hotkeys()
{
    auto *x11 = qApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11)
        return;
    const xcb_window_t root = DefaultRootWindow(x11->display());
    for (const Grab &grab : m_grabs)
        for (uint16_t lock : lockVariants)
            xcb_ungrab_key(x11->connection(), grab.code, root, baseModifiers | lock);
    xcb_flush(x11->connection());
}

bool Hotkeys::add(int id, char key)
{
    auto *x11 = qApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11)
        return false;
    const int code = XKeysymToKeycode(x11->display(), static_cast<KeySym>(key));
    if (code == 0)
        return false;
    const xcb_window_t root = DefaultRootWindow(x11->display());
    bool ok = true;
    for (uint16_t lock : lockVariants) {
        const auto cookie = xcb_grab_key_checked(x11->connection(), 1, root, baseModifiers | lock,
                                                 code, XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC);
        if (xcb_generic_error_t *error = xcb_request_check(x11->connection(), cookie)) {
            std::free(error);
            ok = false;
        }
    }
    m_grabs.append({id, code});
    return ok;
}

bool Hotkeys::nativeEventFilter(const QByteArray &type, void *message, qintptr *)
{
    if (type != "xcb_generic_event_t")
        return false;
    const auto *event = static_cast<xcb_generic_event_t *>(message);
    if ((event->response_type & ~0x80) != XCB_KEY_PRESS)
        return false;
    const auto *press = reinterpret_cast<const xcb_key_press_event_t *>(event);
    if ((press->state & baseModifiers) != baseModifiers)
        return false;
    for (const Grab &grab : m_grabs) {
        if (grab.code == press->detail) {
            emit activated(grab.id);
            return true;
        }
    }
    return false;
}
