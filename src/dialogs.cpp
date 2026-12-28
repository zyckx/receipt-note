#include "dialogs.h"
#include "choice.h"
#include "flyout.h"
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>

namespace {
class Message final : public QMessageBox {
  public:
    Message(QWidget *parent, int skin, const QString &message, bool deleting)
        : QMessageBox(parent), look(skin) {
        setOption(Option::DontUseNativeDialog);
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setWindowTitle("Receipt Note");
        setTextFormat(Qt::PlainText);
        setText(message);
        setFont(face(14, QFont::DemiBold));
        const QColor danger(look.dark ? "#ffada1" : "#b62632");
        QPixmap icon(72, 72);
        icon.setDevicePixelRatio(2);
        icon.fill(Qt::transparent);
        QPainter p(&icon);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(danger.red(), danger.green(), danger.blue(), 28));
        p.drawEllipse(QRectF(0, 0, 36, 36));
        if (deleting) {
            symbol("trash", danger).paint(&p, QRect(7, 7, 22, 22));
        } else {
            p.setPen(QPen(danger, 2.3, Qt::SolidLine, Qt::RoundCap));
            p.drawEllipse(QRectF(8, 8, 20, 20));
            p.drawLine(18, 13, 18, 19);
            p.drawPoint(18, 23);
        }
        p.end();
        setIconPixmap(icon);
        setStandardButtons(deleting ? StandardButtons(Yes | No) : StandardButtons(Ok));
        buttons = findChild<QDialogButtonBox *>();
        buttons->setMinimumWidth(272);
        buttons->layout()->setSpacing(8);
        layout()->setContentsMargins(28, 27, 28, 26);
        auto *grid = qobject_cast<QGridLayout *>(layout());
        grid->setHorizontalSpacing(3);
        grid->setVerticalSpacing(22);
        for (auto *b : buttons->buttons()) {
            b->setFont(face(13, QFont::Medium));
            b->setCursor(Qt::PointingHandCursor);
            b->setFixedSize(132, 32);
        }
        const auto cancel = deleting ? No : Ok;
        button(cancel)->setText(label(deleting ? "取消" : "关闭"));
        if (deleting) {
            button(Yes)->setObjectName("delete");
            button(Yes)->setText(label("删除"));
        }
        setStyleSheet(QStringLiteral(
            "QLabel{color:%1;background:transparent;min-height:36px;}"
            "QPushButton{color:%1;background:%2;border:1px solid %3;border-radius:5px;padding:0;}"
            "QPushButton:hover{background:%4;}"
            "QPushButton:pressed{background:%3;}"
            "QPushButton:focus{border:2px solid %5;}"
            "QPushButton#delete{background:%6;color:%7;border:none;}"
            "QPushButton#delete:hover{background:%8;}"
            "QPushButton#delete:pressed{background:%9;}"
            "QPushButton#delete:focus{border:2px solid %1;}")
            .arg(look.s.ink.name(), look.base.name(), look.line.name(), look.bottom.name(),
                 look.accent.name(), danger.name(), look.dark ? "#471117" : "#ffffff",
                 danger.lighter(108).name(), danger.darker(116).name()));
        setTextInteractionFlags(deleting ? Qt::NoTextInteraction : Qt::TextSelectableByMouse);
        if (!deleting)
            for (auto *text : findChildren<QLabel *>())
                if (!text->text().isEmpty())
                    styleTextMenu(text, skin);
        setDefaultButton(cancel);
        setEscapeButton(cancel);
    }

  private:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        look.drawPopup(p, rect());
        const auto divider = buttons->y() - 14;
        p.setClipRect(0, divider, width(), height() - divider);
        p.setBrush(look.bottom);
        p.setPen(QPen(look.line, 1));
        p.drawRoundedRect(QRectF(rect()).adjusted(look.side + .5, look.head + .5, -look.side - .5,
                                                 -look.foot - .5),
                          look.radius + 2, look.radius + 2);
        p.drawLine(look.side, divider, width() - look.side - 1, divider);
    }

    const ChoiceStyle look;
    QDialogButtonBox *buttons;
};
} // namespace

bool confirmDelete(QWidget *parent, int skin, const QString &question) {
    return Message(parent, skin, question, true).exec() == QMessageBox::Yes;
}

void showError(QWidget *parent, int skin, const QString &message) {
    Message(parent, skin, message, false).exec();
}
