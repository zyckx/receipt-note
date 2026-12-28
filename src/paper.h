#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPixmap>
#include <QPointer>

class Model;
class NoteWindow;
class QWidget;

namespace Paper {
QFont typeface(int skin, int px, const QString &language, bool display);
int width(int skin, const QString &size);
QJsonArray exampleLines();
void sample(QPainter &p, QRectF box, const QString &id, int skin);
constexpr int shadowDepth = 28;
void shadow(QPainter &p, QSizeF size, int skin);
void mark(QPainter &p, QRectF box, QColor ink, bool circle, bool done);
QPainterPath tornTop(int skin, QSizeF size);
struct ScrollCache {
    qint64 key = 0;
};
QPixmap render(const QJsonObject &note, int next, qreal dpr, QList<QRect> *checks = nullptr, int scroll = 0,
               int *maxScroll = nullptr, int maxHeight = 680, ScrollCache *cache = nullptr);
} // namespace Paper

class Notes : public QObject {
    Q_OBJECT
  public:
    explicit Notes(Model *model, QObject *parent = nullptr);
    ~Notes() override;
    void sync();
    void previewDeletion(QWidget *panel);
    bool deletingStack() const;
    void setPrinter(QWidget *printer);
    static QPoint looseOffset(int id) { return {-240 - id % 3 * 20, 80 + id % 4 * 35}; }
    QWidget *windowFor(int id) const;

  signals:
    void action(QString type, QJsonObject args);
    void appearance(int id);
    void sound(QString name);

  private:
    friend class NoteWindow;
    void pull(int id);
    void positionPulled();
    void inspect(NoteWindow *window);
    void restoreOrder();
    Model *model;
    QPointer<QWidget> printer;
    QHash<int, NoteWindow *> loose;
    QList<int> order;
    NoteWindow *deck = nullptr;
    NoteWindow *pulled = nullptr;
    QPointer<NoteWindow> preview;
    NoteWindow *inspected = nullptr;
    NoteWindow *openTools = nullptr;
};
