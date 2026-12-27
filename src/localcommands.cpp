#include "localcommands.h"
#include "printer.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QThread>
#include <cstdio>
#include <windows.h>

namespace {
QByteArray encode(const QJsonObject &object) {
    return QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
}

QJsonObject failure(const QString &reason) {
    return {{"ok", false}, {"error", reason}};
}

QJsonObject request(const QString &instance, const QJsonObject &message) {
    QLocalSocket peer;
    for (int attempt = 0; attempt < 60; ++attempt) {
        peer.connectToServer(instance);
        if (peer.waitForConnected(100))
            break;
        if (!attempt && message["action"] == "memo") {
            QProcess host;
            host.setProgram(QCoreApplication::applicationFilePath());
            host.setArguments({"--background"});
            // The tray process must not keep the calling AI client's stdout pipe open.
            host.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
                args->inheritHandles = false;
                args->startupInfo->dwFlags &= ~STARTF_USESTDHANDLES;
            });
            if (!host.startDetached())
                return failure(host.errorString());
        }
        QThread::msleep(50);
    }
    if (peer.state() != QLocalSocket::ConnectedState)
        return failure("无法连接小票程序");
    // Retry only connection setup. Resending a command could create a duplicate memo.
    peer.write(encode(message));
    peer.flush();
    while (!peer.canReadLine() && peer.waitForReadyRead(5000)) {}
    if (!peer.canReadLine())
        return failure("未收到小票程序的确认，请检查桌面小票");
    return QJsonDocument::fromJson(peer.readLine()).object();
}
} // namespace

int sendMemo(const QString &instance, const QStringList &args) {
    QString text;
    if (args.value(1) == "--memo-stdin") {
        QFile input;
        if (input.open(stdin, QIODevice::ReadOnly))
            text = QString::fromUtf8(input.readAll());
    } else
        text = args.mid(2).join(' ');
    text.replace("\r\n", "\n");
    const auto reply = text.trimmed().isEmpty() ? failure("备忘录内容不能为空")
                                               : request(instance, {{"action", "memo"}, {"text", text}});
    QFile output;
    if (output.open(stdout, QIODevice::WriteOnly))
        output.write(encode(reply));
    return reply.value("ok").toBool() ? 0 : 1;
}

bool requestPrinter(const QString &instance) {
    return request(instance, {{"action", "open"}}).value("ok").toBool();
}

void acceptCommands(QLocalServer &server, Printer &printer) {
    QObject::connect(&server, &QLocalServer::newConnection, &printer, [&] {
        while (server.hasPendingConnections()) {
            auto *peer = server.nextPendingConnection();
            QObject::connect(peer, &QLocalSocket::disconnected, peer, &QObject::deleteLater);
            auto receive = [peer, &printer] {
                if (!peer->canReadLine())
                    return;
                const auto message = QJsonDocument::fromJson(peer->readLine()).object();
                QJsonObject reply;
                if (message["action"] == "memo")
                    reply = printer.createMemo(message["text"].toString());
                else if (message["action"] == "open") {
                    printer.recall();
                    reply = {{"ok", true}};
                } else
                    reply = failure("无法识别小票命令");
                peer->write(encode(reply));
                peer->disconnectFromServer();
            };
            QObject::connect(peer, &QLocalSocket::readyRead, &printer, receive);
            receive();
        }
    });
}
