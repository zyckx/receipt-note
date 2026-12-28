#pragma once

#include <QScrollBar>
#include <QTimer>
#include <QVariantAnimation>

class QAbstractScrollArea;

class FluentScrollBar final : public QScrollBar {
  public:
    explicit FluentScrollBar(QWidget *host);
    static FluentScrollBar *install(QAbstractScrollArea *area, QColor ink);
    void setInk(QColor color);
    void setPaper(const QRect &page, int maximum, int position, const QString &theme);
    using QScrollBar::keyPressEvent;
    void wheelEvent(QWheelEvent *event) override;

  private:
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *) override;
    void leaveEvent(QEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void hideEvent(QHideEvent *) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void reveal();

    QColor ink;
    QTimer idle;
    QVariantAnimation opacity, expansion, scroll;
    qreal remainder = 0;
    bool lineUnits = false;
};
