#pragma once

#include <QStringList>

class Printer;
class QLocalServer;

int sendMemo(const QString &instance, const QStringList &args);
bool requestPrinter(const QString &instance);
void acceptCommands(QLocalServer &server, Printer &printer);
