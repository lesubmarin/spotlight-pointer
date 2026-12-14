#include "Hotkeys.h"

#include <QCoreApplication>

#include <windows.h>

Hotkeys::Hotkeys(QObject *parent)
    : QObject(parent)
{
    qApp->installNativeEventFilter(this);
}

Hotkeys::~Hotkeys()
{
    for (const Grab &grab : m_grabs)
        UnregisterHotKey(nullptr, grab.id);
}

bool Hotkeys::add(int id, char key)
{
    const SHORT scan = VkKeyScanA(key);
    if (scan == -1)
        return false;
    const UINT vk = LOBYTE(scan);
    if (!RegisterHotKey(nullptr, id, MOD_CONTROL | MOD_ALT, vk))
        return false;
    m_grabs.append({id, static_cast<int>(vk)});
    return true;
}

bool Hotkeys::nativeEventFilter(const QByteArray &, void *message, qintptr *)
{
    const MSG *msg = static_cast<MSG *>(message);
    if (msg->message != WM_HOTKEY)
        return false;
    emit activated(static_cast<int>(msg->wParam));
    return true;
}
