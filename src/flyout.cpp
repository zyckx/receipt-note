#include "flyout.h"
#include "choice.h"
#include <QApplication>
#include <QClipboard>
#include <QLabel>
#include <QScrollBar>
#include <QStyle>
#include <QStyleOptionSlider>

Flyout::Flyout(QWidget *parent, int skin) : QMenu(parent), skin(skin) {
    setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setFont(face(13));
    setContentsMargins(ChoiceStyle::margins());
    setMinimumWidth(212);
    setStyleSheet("QMenu{background:transparent;border:none;padding:0;}"
                  "QMenu::item{height:32px;padding:0 16px 0 36px;}"
                  "QMenu::separator{height:9px;}");
}

void Flyout::openAt(QWidget *button) {
    PopupMotion motion;
    motion.open(this, button, sizeHint());
    exec(pos());
}

void Flyout::paintEvent(QPaintEvent *) {
    QPainter p(this);
    const ChoiceStyle look(skin);
    look.drawPopup(p, rect());
    for (auto *a : actions()) {
        const auto row = actionGeometry(a);
        if (row.isEmpty())
            continue;
        if (a->isSeparator()) {
            p.fillRect(row.x() + 6, row.center().y(), row.width() - 12, 1, look.line);
            continue;
        }
        p.save();
        const bool hot = a == activeAction() && a->isEnabled();
        if (hot) {
            auto tint = look.s.ink;
            tint.setAlpha(look.dark ? 30 : 16);
            p.setPen(Qt::NoPen);
            p.setBrush(tint);
            p.drawRoundedRect(row.adjusted(0, 1, 0, -1), 5, 5);
            p.setBrush(look.accent);
            p.drawRoundedRect(QRectF(row.left(), row.center().y() - 7, 3, 15), 1.5, 1.5);
        }
        if (!a->isEnabled())
            p.setOpacity(.46);
        const QRect icon(row.left() + 9, row.center().y() - 8, 17, 17);
        p.setPen(hot ? look.accent : look.s.ink);
        if (!a->icon().isNull())
            a->icon().paint(&p, icon);
        else
            p.drawText(icon, Qt::AlignCenter, a->data().toString());
        const auto text = a->text();
        p.setPen(look.s.ink);
        p.drawText(row.adjusted(35, 0, -10, 0), Qt::AlignVCenter | Qt::TextHideMnemonic, text.section('\t', 0, 0));
        if (text.contains('\t')) {
            p.setOpacity(p.opacity() * .7);
            p.setFont(face(12));
            p.drawText(row.adjusted(0, 0, -12, 0), Qt::AlignVCenter | Qt::AlignRight, text.section('\t', 1));
        }
        p.restore();
    }
}

void Flyout::editMenu(QMenu *standard, QPoint point) {
    // Keep Qt's selection, undo, clipboard and read-only rules on the original actions.
    standard->setParent(this, Qt::Popup);
    const auto ink = skinAt(skin).ink;
    static const QHash<QString, QString> names{
        {"edit-undo", "撤销"}, {"edit-redo", "重做"}, {"edit-cut", "剪切"}, {"edit-copy", "复制"},
        {"edit-paste", "粘贴"}, {"edit-delete", "删除"}, {"select-all", "全选"}};
    for (auto *a : standard->actions()) {
        const auto id = a->objectName();
        if (names.contains(id)) {
            const auto suffix = a->text().indexOf('\t');
            a->setText(label(names.value(id)) + (suffix < 0 ? QString() : a->text().mid(suffix)));
            a->setIcon(symbol(id == "edit-delete" ? "trash" : id == "select-all" ? id : id.sliced(5), ink));
        }
        addAction(a);
    }
    exec(point);
}

void styleTextMenu(QLabel *text, int skin) {
    text->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(text, &QLabel::customContextMenuRequested, text, [text, skin](QPoint pos) {
        Flyout menu(text, skin);
        auto *copy = menu.addAction(symbol("copy", skinAt(skin).ink), label("复制") + "\tCtrl+C", text,
                                    [text] { QApplication::clipboard()->setText(text->selectedText()); });
        copy->setObjectName("edit-copy");
        copy->setEnabled(text->hasSelectedText());
        menu.addAction(symbol("select-all", skinAt(skin).ink), label("全选") + "\tCtrl+A", text,
                       [text] { text->setSelection(0, text->text().size()); })->setObjectName("select-all");
        menu.exec(text->mapToGlobal(pos));
    });
}

void styleScrollMenu(QScrollBar *bar) {
    bar->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(bar, &QScrollBar::customContextMenuRequested, bar, [bar](QPoint pos) {
        Flyout menu(bar, bar->window()->property("skin").toInt());
        menu.addAction(label("滚动到此处"), bar, [bar, pos] {
            QStyleOptionSlider opt;
            opt.initFrom(bar);
            opt.orientation = Qt::Vertical;
            opt.minimum = bar->minimum();
            opt.maximum = bar->maximum();
            opt.pageStep = bar->pageStep();
            auto part = [&](QStyle::SubControl sub) {
                return bar->style()->subControlRect(QStyle::CC_ScrollBar, &opt, sub, bar);
            };
            const auto track = part(QStyle::SC_ScrollBarGroove);
            const int thumb = part(QStyle::SC_ScrollBarSlider).height();
            bar->setValue(QStyle::sliderValueFromPosition(opt.minimum, opt.maximum,
                          pos.y() - track.top() - thumb / 2, track.height() - thumb));
        });
        auto pair = [&](QString up, QString down, QAbstractSlider::SliderAction prev,
                        QAbstractSlider::SliderAction next) {
            menu.addSeparator();
            menu.addAction(label(up), bar, [bar, prev] { bar->triggerAction(prev); });
            menu.addAction(label(down), bar, [bar, next] { bar->triggerAction(next); });
        };
        pair("顶部", "底部", QAbstractSlider::SliderToMinimum, QAbstractSlider::SliderToMaximum);
        pair("上一页", "下一页", QAbstractSlider::SliderPageStepSub, QAbstractSlider::SliderPageStepAdd);
        pair("向上滚动", "向下滚动", QAbstractSlider::SliderSingleStepSub, QAbstractSlider::SliderSingleStepAdd);
        menu.exec(bar->mapToGlobal(pos));
    });
}
