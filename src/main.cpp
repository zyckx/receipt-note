#include "printer.h"
#include "dialogs.h"
#include "hotkey.h"
#include "localcommands.h"
#include "sound.h"
#include "ui.h"
#include <QApplication>
#include <QDir>
#include <QLocalServer>
#include <QLocale>
#include <QLockFile>

// Startup failures occur before the saved display language is available.
static int startupError(const QString &reason, const QString &details, const QString &path = {}) {
    const auto locale = QLocale::system();
    setLanguage(locale.language() == QLocale::Japanese ? "ja"
                : locale.language() != QLocale::Chinese ? "en"
                : locale.script() == QLocale::TraditionalHanScript ? "zh-TW" : "zh-CN");
    auto message = label(reason) + "\n" + label(details);
    if (!path.isEmpty())
        message += "\n" + path;
    showError(nullptr, 0, message);
    return 1;
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("Receipt Note");
    app.setWindowIcon(QIcon(":/receipt.ico"));
    app.setStyle("Fusion");
    QApplication::setEffectEnabled(Qt::UI_AnimateCombo, false);
    app.setQuitOnLastWindowClosed(false);
    const QString root = QDir(QCoreApplication::applicationDirPath()).canonicalPath();
    const QString instance = "ReceiptNote-" + QString::number(qHash(root.toLower(), 0), 16);
    const auto args = app.arguments();
    if (args.value(1) == "--memo" || args.value(1) == "--memo-stdin")
        return sendMemo(instance, args);
    const bool background = args.value(1) == "--background";
    const QString path = root + "/data/receipts.json";
    if (!QDir().mkpath(root + "/data"))
        return startupError("无法创建存档目录", root + "/data");
    // A named pipe on Windows can have several listeners. Only the lock owner writes the file.
    QLockFile lock(path + ".lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        if (lock.error() != QLockFile::LockFailedError)
            return startupError("无法锁定存档", path);
        return background || requestPrinter(instance) ? 0 : 1;
    }
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server.listen(instance))
        return startupError("无法启动本机服务", server.errorString());
    Model state;
    QString error;
    if (!state.load(path, &error))
        return startupError("无法打开小票存档", error, path);
    Printer printer(state, path);
    Hotkey shortcut(&printer, [&printer] { printer.recall(); });
    shortcut.bind(state.settings()["hotkey"].toString());
    acceptCommands(server, printer);
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &printer, [&] {
        printer.save();
        stopCues();
    });
    printer.installTray();
    if (!background)
        printer.openPrinter();
    return app.exec();
}
