#pragma once
#include <QMenu>

class QScrollBar;
class QLabel;

class Flyout final : public QMenu {
  public:
    explicit Flyout(QWidget *parent, int skin = 0);
    void openAt(QWidget *button);
    void editMenu(QMenu *standard, QPoint point);
    int skin;

  private:
    void paintEvent(QPaintEvent *) override;
};

void styleScrollMenu(QScrollBar *bar);
void styleTextMenu(QLabel *text, int skin);
