#include "printer.h"
#include "sound.h"
#include <QApplication>
#include <QLocalSocket>
#include <QLocalServer>
#include <QLockFile>
#include <QThread>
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
    const QString path = root + "/data/receipts.json";
    if (!QDir().mkpath(root + "/data")) {
        QMessageBox::critical(nullptr, "Receipt Note", "无法创建存档目录\n" + root + "/data");
        return 1;
    }
    const QString instance = "ReceiptNote-" + QString::number(qHash(root.toLower(), 0), 16);
    // A named pipe on Windows can have several listeners. Only the lock owner writes the file.
    QLockFile lock(path + ".lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        if (lock.error() != QLockFile::LockFailedError) {
            QMessageBox::critical(nullptr, "Receipt Note", "无法锁定存档\n" + path);
            return 1;
        }
        for (int i = 0; i < 15; ++i) {
            QLocalSocket peer;
            peer.connectToServer(instance);
            if (peer.waitForConnected(100))
                return 0;
            QThread::msleep(40);
        }
        return 0;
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
    QObject::connect(&server, &QLocalServer::newConnection, &printer, [&] {
        while (server.hasPendingConnections())
            server.nextPendingConnection()->deleteLater();
        printer.openPrinter();
    });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &printer, [&] {
        printer.save();
        stopCues();
    });
    printer.installTray();
    printer.openPrinter();
    return app.exec();
}
