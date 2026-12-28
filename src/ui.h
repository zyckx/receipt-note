#pragma once
#include <QIcon>
#include <QColor>
#include <QJsonObject>
#include <QPainter>

QString label(const QString &zh);
void setLanguage(const QString &language);
QIcon symbol(const QString &name, QColor color);

struct Skin {
    QColor top, bottom, ink, display, text, accent, accentText, panel;
    QString name;
};
const Skin &skinAt(int index);
QColor bodyColor(const QString &body, QColor original = {});
QPair<QColor, QColor> decorationColors(const QString &name);
QFont face(int px, QFont::Weight weight = QFont::Normal, const QString &family = {});
QPixmap machine(int skin, int width, int serial, qreal dpr, const QString &body = "original");
void drawDevice(QPainter &p, int skin, int width, const QColor &body, const QString &serial, int pose = 0);
void drawNailongPose(QPainter &p, QRectF bounds, int pose);
QPixmap nailongStrip(int index);
void drawKey(QPainter &p, QRectF r, int skin, int slot, const QString &icon, const QString &text, bool down,
             bool hover);
void drawCutter(QPainter &p, QRectF r, int skin, bool down);
