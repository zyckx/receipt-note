#pragma once
#include "ui.h"
#include <QComboBox>
#include <QElapsedTimer>
#include <QVariantAnimation>

class QButtonGroup;

struct ChoiceStyle {
    explicit ChoiceStyle(int skin);
    const Skin &s;
    const bool dark;
    const QColor accent, line, base, bottom;
    const int radius;
    static constexpr int side = 8, head = 6, foot = 10, pad = 4, gap = 4;
    static constexpr QMargins margins() { return {side + pad, head + pad, side + pad, foot + pad}; }
    void drawPopup(QPainter &p, const QRect &rect) const;
    static QPoint popupPosition(const QWidget *button, QSize size);
};

class PopupMotion final : public QVariantAnimation {
  public:
    PopupMotion();
    void open(QWidget *window, const QWidget *button, QSize size);
    void close();

  private:
    QWidget *popup = nullptr;
    QPoint anchor;
    int offset = 0;
};

class Choice final : public QComboBox {
  public:
    explicit Choice(int skin);
    void showPopup() override;

  private:
    struct Rows;
    void showPapers(QSize size);
    void selectGroup(int group);
    void wheelEvent(QWheelEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *) override;
    void drawValue(QPainter &p, QRectF box, int row) const;
    const int skin;
    const ChoiceStyle look;
    QWidget *popup;
    QButtonGroup *groups = nullptr;
    QElapsedTimer gesture;
    int wheelDelta = 0;
    PopupMotion turn;
};
