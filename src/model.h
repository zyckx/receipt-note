#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

class Model {
  public:
    QJsonObject state;
    Model();
    bool load(const QString &path, QString *error = nullptr);
    bool save(const QString &path, QString *error = nullptr) const;
    bool apply(const QString &type, const QJsonObject &args = {});

    QJsonObject note(int id) const;
    QJsonArray desktop() const;
    QJsonArray stack() const;
    QJsonObject settings() const { return state.value("settings").toObject(); }
    static const QStringList printerSounds;
    int printerSound() const;
    QJsonObject pending() const { return state.value("pending").toObject(); }

    static int paperWidth(const QString &size);
    static QString toText(const QJsonArray &lines);
    static QJsonObject formatSelection(const QString &text, int start, int end, const QString &kind);
};
