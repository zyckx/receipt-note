#include "hotkey.h"
#include <QCoreApplication>
#include <utility>
#include <windows.h>

Hotkey::Hotkey(QObject *parent, std::function<void()> recall) : QObject(parent), recall(std::move(recall)) {
    QCoreApplication::instance()->installNativeEventFilter(this);
}

Hotkey::~Hotkey() {
    QCoreApplication::instance()->removeNativeEventFilter(this);
    if (id)
        UnregisterHotKey(nullptr, id);
}

bool Hotkey::bind(const QString &key) {
    const auto letter = key.isEmpty() ? 0 : key.back().unicode();
    const int next = letter ? 0x5200 + letter : 0;
    if (next == id)
        return true;
    // Register first so a conflict leaves the previous shortcut working.
    if (next && !RegisterHotKey(nullptr, next, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, letter))
        return false;
    if (id)
        UnregisterHotKey(nullptr, id);
    id = next;
    return true;
}

bool Hotkey::nativeEventFilter(const QByteArray &, void *message, qintptr *) {
    const auto *msg = static_cast<MSG *>(message);
    if (msg->message != WM_HOTKEY || !id || msg->wParam != WPARAM(id))
        return false;
    recall();
    return true;
}
