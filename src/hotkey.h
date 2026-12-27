#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QStringList>
#include <functional>

inline const QStringList recallKeys{"Ctrl+Alt+N", "Ctrl+Alt+M", "Ctrl+Alt+R", "Ctrl+Alt+J", ""};

class Hotkey final : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT

  public:
    Hotkey(QObject *parent, std::function<void()> recall);
    ~Hotkey() override;
    bool bind(const QString &key);
    bool active() const { return id != 0; }

  private:
    bool nativeEventFilter(const QByteArray &, void *message, qintptr *) override;
    std::function<void()> recall;
    int id = 0;
};
