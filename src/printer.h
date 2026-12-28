#pragma once
#include "model.h"
#include "paper.h"
#include "sound.h"
#include <QWidget>
#include <QPointer>
#include <QTimer>
#include <QVariantAnimation>
#include "flyout.h"
#include <QSystemTrayIcon>

class ReceiptEntry;
class Key;
class FluentScrollBar;

class Printer : public QWidget {
  public:
    Printer(Model &state, QString file);
    void openPrinter();
    void recall();
    QJsonObject createMemo(const QString &text);
    void installTray();
    void dispatch(QString type, QJsonObject args = {});
    void panel(QString mode, int id = 0);
    void save();

  protected:
    void paintEvent(QPaintEvent *) override;
    void moveEvent(QMoveEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void closeEvent(QCloseEvent *) override;
    bool eventFilter(QObject *, QEvent *) override;
    void changeEvent(QEvent *) override;

  private:
    Model &model;
    QString path;
    Notes notes;
    CueContext audio;
    ReceiptEntry *entry;
    FluentScrollBar *paperScroll;
    Paper::ScrollCache paperCache;
    QWidget *rail = new QWidget(this);
    QHash<QString, Key *> keys;
    QHash<QString, QPointer<QWidget>> panels;
    QSystemTrayIcon tray;
    Flyout menu{this};
    QTimer saveTimer, dockTimer, pulse;
    QAnimationDriver driver;
    enum Motion { Idle, Feed, Sweep, Drop, Return, RetractEdit, RetractVoid };
    Motion motion = Idle;
    QVariantAnimation frame{this}, laugh{this};
    int skin = -1, w = 334, travel = 0, sweepDelay = 0;
    qreal from = 0, cutX = 0, startX = 0;
    int cachedNumber = 0;
    QString cachedBody, draft;
    bool dragging = false, moved = false, positioning = true, composing = false, wasEditing = false,
         wasPrinted = false;
    QPixmap housing, paper, paperShadow;
    QPoint paperStart;
    bool collapsed() const { return model.state.value("collapsed").toBool(); }
    bool printed() const { return !model.pending().isEmpty() && !model.pending().value("editing").toBool(); }
    void layoutMachine();
    void showList();
    void refreshPaper(bool scrolling = false);
    void start(Motion m, int ms);
    void finishMotion();
    void releaseCutter(bool cancel);
    void cutterAt(qreal x);
    void cut();
    void print();
    void cue(const QString &name);
    void printerCue(const QString &name);
    void place(bool dockChanged = false);
    void updateMenu();
    void populate(QWidget *window);
    void refreshPanels();
};
