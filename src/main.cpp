#include "printer.h"
#include "hotkey.h"
#include "localcommands.h"
#include "sound.h"
#include <QApplication>
#include <QLocalServer>
#include <QLockFile>
#include <QMessageBox>
#include <QDir>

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
    if (!QDir().mkpath(root + "/data")) {
        QMessageBox::critical(nullptr, "Receipt Note", "无法创建存档目录\n" + root + "/data");
        return 1;
    }
    // A named pipe on Windows can have several listeners. Only the lock owner writes the file.
    QLockFile lock(path + ".lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        if (lock.error() != QLockFile::LockFailedError) {
            QMessageBox::critical(nullptr, "Receipt Note", "无法锁定存档\n" + path);
            return 1;
        }
        return background || requestPrinter(instance) ? 0 : 1;
    }
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server.listen(instance)) {
        QMessageBox::critical(nullptr, "Receipt Note", server.errorString());
        return 1;
    }
    Model state;
    QString error;
    if (!state.load(path, &error)) {
        QMessageBox::critical(nullptr, "Receipt Note", path + "\n" + error);
        return 1;
    }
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
