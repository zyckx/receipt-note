#include "choice.h"
#include "paper.h"
#include "scrollbar.h"
#include "skinart.h"
#include "themes.h"
#include <QButtonGroup>
#include <QKeyEvent>
#include <QListView>
#include <QScreen>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <array>

ChoiceStyle::ChoiceStyle(int skin)
    : s(skinAt(skin)), dark(skin == 3),
      accent(skin >= Radio ? s.accent : QColor(std::array{"#d64c09", "#a4563a", "#41464c", "#ffb337"}[skin])),
      line(std::array{"#c3bbae", "#cdb696", "#bfc2c6", "#71685a", "#accac1", "#c2b9e2", "#c9b58d", "#cbb4a4", "#d6b77e"}[skin]),
      base(std::array{"#fffefa", "#fffbf3", "#ffffff", "#403c38", "#fafffd", "#fdfbff", "#fffdf6", "#fffaf2", "#fffdf5"}[skin]),
      bottom(skin >= Radio ? s.panel : QColor(std::array{"#f3f0e9", "#fbf0dd", "#f3f4f6", "#373431"}[skin])),
      radius(std::array{5, 8, 6, 4, 9, 11, 4, 6, 12}[skin]) {}

void ChoiceStyle::drawPopup(QPainter &p, const QRect &rect) const {
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF sheet = QRectF(rect).adjusted(side + .5, head + .5, -side - .5, -foot - .5);
    p.setPen(Qt::NoPen);
    for (int i = 7; i > 0; --i) {
        p.setBrush(QColor(25, 18, 9, (dark ? 3 : 2) * (9 - i)));
        p.drawRoundedRect(sheet.adjusted(-i, 2 - i, i, i + 2), radius + 2 + i, radius + 2 + i);
    }
    p.setPen(QPen(line, 1));
    p.setBrush(base);
    p.drawRoundedRect(sheet, radius + 2, radius + 2);
}

QPoint ChoiceStyle::popupPosition(const QWidget *button, QSize size) {
    const auto area = button->screen()->availableGeometry();
    const QPoint origin = button->mapToGlobal(QPoint());
    const int x = qBound(area.left() - side, origin.x() - side, area.right() + 1 - size.width() + side);
    const int below = origin.y() + button->height() + gap - head;
    const int above = origin.y() - gap - size.height() + foot;
    const bool fits = below + size.height() - foot <= area.bottom() + 1;
    return {x, fits ? below : above};
}

PopupMotion::PopupMotion() {
    setDuration(130);
    setEasingCurve(QEasingCurve::OutCubic);
    setStartValue(0.);
    setEndValue(1.);
    connect(this, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        if (popup) {
            const auto t = v.toReal();
            popup->move(anchor - QPoint(0, qRound(offset * (1 - t))));
            popup->setWindowOpacity(.65 + .35 * t);
        }
    });
}

void PopupMotion::open(QWidget *window, const QWidget *button, QSize size) {
    popup = window;
    anchor = ChoiceStyle::popupPosition(button, size);
    offset = anchor.y() > button->mapToGlobal(QPoint()).y() ? ChoiceStyle::gap : -ChoiceStyle::gap;
    popup->move(anchor - QPoint(0, offset));
    popup->setWindowOpacity(.65);
    setDirection(Forward);
    start();
}

void PopupMotion::close() {
    popup = nullptr;
    setDirection(Backward);
    start();
}

struct Choice::Rows final : QStyledItemDelegate {
    Choice *box;
    explicit Rows(Choice *c) : QStyledItemDelegate(c), box(c) {}
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override {
        const auto grid = static_cast<QListView *>(box->view())->gridSize();
        if (grid.isValid())
            return grid;
        // QListView expands a row to the viewport but won't shrink it past its size hint.
        return {1, 31};
    }
    void paper(QPainter &p, const QRectF &cell, int row, bool checked) const {
        const auto &look = box->look;
        const auto id = box->itemData(row).toString();
        QRectF slip(0, 0, cell.width() - 18., cell.height() - 37.);
        slip.moveCenter({cell.center().x(), cell.center().y() - 11.});
        if (id.isEmpty()) {
            slip = slip.adjusted(7, 4, -7, -4);
            Paper::sample(p, slip.translated(-10, -3), "mint", box->skin);
            Paper::sample(p, slip.translated(10, 0), "pink-blue", box->skin);
            Paper::sample(p, slip.translated(0, 4), "ivory", box->skin);
        } else
            Paper::sample(p, slip, id, box->skin);

        const auto text = box->itemText(row);
        p.setFont(face(12, checked ? QFont::DemiBold : QFont::Normal));
        p.setPen(checked ? look.accent : look.s.ink);
        p.drawText(QRectF(cell.x(), cell.bottom() - 26, cell.width(), 21), Qt::AlignCenter,
                   p.fontMetrics().elidedText(text, Qt::ElideRight, qFloor(cell.width()) - 5));
        if (checked) {
            p.translate(cell.right() - 13., cell.top() + 13.);
            p.setPen(QPen(look.base, 1.5));
            p.setBrush(look.accent);
            p.drawEllipse(QPointF(), 8.5, 8.5);
            p.setPen(QPen(look.base, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolyline(QPolygonF{{-3.5, 0.}, {-1., 2.5}, {3.5, -2.5}});
        }
    }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &index) const override {
        const bool checked = index.row() == box->currentIndex();
        const bool pointed = o.state.testFlag(QStyle::State_Selected);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        if (pointed || checked) {
            auto tint = pointed && !checked ? box->look.s.ink : box->look.accent;
            tint.setAlpha(pointed && !checked ? 18 : box->look.dark ? 42 : 20);
            p->setBrush(tint);
            const qreal inset = box->groups ? 2.5 : 0.;
            if (box->groups && checked)
                p->setPen(QPen(box->look.accent, 1.25));
            p->drawRoundedRect(QRectF(o.rect).adjusted(inset, inset + .75, -inset, -inset - .75),
                               box->look.radius - 1, box->look.radius - 1);
        }
        if (box->groups) {
            paper(*p, o.rect, index.row(), checked);
            p->restore();
            return;
        }
        box->drawValue(*p, QRectF(o.rect).adjusted(6, 0, -23, 0), index.row());
        if (checked) {
            p->translate(o.rect.right() - 11, QRectF(o.rect).center().y());
            p->setPen(QPen(box->look.accent, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p->drawPolyline(QPolygonF{{-4., 0.}, {-1., 3.}, {4.5, -3.}});
        }
        p->restore();
    }
};

Choice::Choice(int skin) : skin(skin), look(skin) {
    setFixedHeight(29);
    setCursor(Qt::PointingHandCursor);
    // Fusion's menu mode hides the list's scroll bar and substitutes arrow buttons.
    setStyleSheet("QComboBox { combobox-popup: 0; }");
    auto *list = new QListView;
    list->setMouseTracking(true);
    list->setUniformItemSizes(true);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    FluentScrollBar::install(list, look.s.ink);
    setView(list);
    setItemDelegate(new Rows(this));
    popup = list->window();
    popup->setProperty("skin", skin);
    popup->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    popup->setAttribute(Qt::WA_TranslucentBackground);
    popup->setStyleSheet(
        "QFrame,QWidget#qt_scrollarea_viewport{background:transparent;border:none;padding:0;outline:none;}");
    popup->setContentsMargins(ChoiceStyle::margins());
    popup->installEventFilter(this);
    connect(&turn, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
}

void Choice::selectGroup(int group) {
    groups->button(group)->setChecked(true);
    auto *list = static_cast<QListView *>(view());
    const int offset = itemData(0).toString().isEmpty() ? 1 : 0;
    const int start = group * Paper::perGroup + offset;
    for (int i = offset; i < count(); ++i)
        list->setRowHidden(i, i < start || i >= start + Paper::perGroup);
    const int row = currentIndex() >= start && currentIndex() < start + Paper::perGroup ? currentIndex() : start;
    list->setCurrentIndex(model()->index(row, 0));
}

void Choice::showPapers(QSize size) {
    gesture.invalidate();
    auto *list = static_cast<QListView *>(view());
    constexpr int groupCount = std::size(Paper::groups);
    constexpr int rail = 86;
    if (!groups) {
        groups = new QButtonGroup(this);
        connect(groups, &QButtonGroup::idClicked, this, &Choice::selectGroup);
        list->setWrapping(true);
        list->setResizeMode(QListView::Adjust);
        list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        list->installEventFilter(this);
        list->viewport()->installEventFilter(this);
        connect(list->selectionModel(), &QItemSelectionModel::currentChanged, popup, qOverload<>(&QWidget::update));
        auto active = look.accent, hover = look.s.ink;
        active.setAlpha(look.dark ? 48 : 28);
        hover.setAlpha(20);
        const auto style =
            QString("QToolButton{border:0;padding:0;color:%1;border-radius:%2px;}"
                    "QToolButton:hover{background:%3;}"
                    "QToolButton:checked{background:%4;color:%5;font-weight:bold;}")
                .arg(look.s.ink.name(), QString::number(look.radius), hover.name(QColor::HexArgb),
                     active.name(QColor::HexArgb), look.accent.name());
        for (int i = 0; i < groupCount; ++i) {
            auto *tab = new QToolButton(popup);
            tab->setObjectName(QString("paper-group-%1").arg(i));
            tab->setText(label(Paper::groups[i]));
            tab->setCheckable(true);
            tab->setFocusPolicy(Qt::NoFocus);
            tab->setFont(face(12));
            tab->setStyleSheet(style);
            groups->addButton(tab, i);
        }
    }
    const int previewWidth = size.width() - 506;
    popup->setContentsMargins(ChoiceStyle::margins() + QMargins(rail + 9, 2, 2 + qMax(0, previewWidth), 2));
    popup->setFixedSize(size);
    const QRect grid = popup->contentsRect();
    for (int i = 0; i < groupCount; ++i) {
        const int top = grid.height() * i / groupCount;
        const int bottom = grid.height() * (i + 1) / groupCount;
        groups->button(i)->setGeometry(grid.left() - rail - 6, grid.y() + top + 1, rail, bottom - top - 2);
    }
    const int mixed = itemData(0).toString().isEmpty() ? 1 : 0;
    selectGroup((currentIndex() - mixed) / Paper::perGroup);
}

void Choice::showPopup() {
    const auto area = screen()->availableGeometry();
    const auto top = mapToGlobal(QPoint()).y();
    const int available = qMax(top - area.top(), area.bottom() + 1 - top - height());
    if (objectName() == "paper")
        showPapers({area.width() >= 736 ? 736 : qMin(506, area.width()), qMin(304, available - ChoiceStyle::gap)});
    else {
        popup->setMaximumHeight(available - ChoiceStyle::gap);
        popup->setFixedWidth(width() + ChoiceStyle::side * 2);
    }
    // Esc can leave the view on a different row from the committed selection.
    view()->setCurrentIndex(model()->index(currentIndex(), modelColumn(), rootModelIndex()));
    QComboBox::showPopup();
    if (groups) {
        // The combo lays out its viewport on show. An exact fit wraps the last cell to a new column.
        auto *list = static_cast<QListView *>(view());
        const auto size = list->viewport()->size();
        const bool mixed = itemData(0).toString().isEmpty();
        list->setGridSize({size.width() / (mixed ? 3 : 4), (size.height() - 1) / (mixed ? 3 : 2)});
        list->doItemsLayout();
    }
}

void Choice::wheelEvent(QWheelEvent *event) {
    // The enclosing panel owns the wheel until the popup opens.
    event->ignore();
}

bool Choice::eventFilter(QObject *o, QEvent *event) {
    if (groups && (event->type() == QEvent::KeyPress || event->type() == QEvent::Wheel)) {
        int direction = 0;
        if (event->type() == QEvent::KeyPress) {
            int key = static_cast<QKeyEvent *>(event)->key();
            direction = key == Qt::Key_PageDown ? 1 : key == Qt::Key_PageUp ? -1 : 0;
        } else {
            auto *wheel = static_cast<QWheelEvent *>(event);
            if (wheel->phase() == Qt::ScrollEnd) {
                gesture.invalidate();
                return true;
            }
            if (wheel->phase() == Qt::ScrollMomentum)
                return true;
            const bool pixels = !wheel->pixelDelta().isNull();
            const int delta = pixels ? wheel->pixelDelta().y() : wheel->angleDelta().y();
            if (!pixels && wheel->phase() == Qt::NoScrollPhase && qAbs(delta) >= 120) {
                gesture.invalidate();
                direction = -delta / 120;
            } else {
                // Precision touchpads send many updates per swipe, sometimes without phase markers.
                const int threshold = pixels ? 48 : 120;
                if (wheel->phase() == Qt::ScrollBegin || !gesture.isValid() || gesture.elapsed() > 190 ||
                    (delta && (delta < 0) != (wheelDelta < 0)))
                    wheelDelta = 0;
                gesture.start();
                if (qAbs(wheelDelta) >= threshold)
                    return true;
                wheelDelta += delta;
                if (qAbs(wheelDelta) < threshold)
                    return true;
                direction = wheelDelta < 0 ? 1 : -1;
            }
        }
        if (direction) {
            selectGroup(qBound(0, groups->checkedId() + direction, int(std::size(Paper::groups)) - 1));
            return true;
        }
    }
    if (o != popup)
        return QComboBox::eventFilter(o, event);
    if (event->type() == QEvent::Paint) {
        QPainter p(popup);
        look.drawPopup(p, popup->rect());
        if (groups) {
            const QRect grid = popup->contentsRect();
            const int x = grid.left() - 3;
            p.setPen(look.line);
            p.drawLine(x, grid.top() + 4, x, grid.bottom() - 4);
            if (popup->width() > 506) {
                const auto id = itemData(view()->currentIndex().row()).toString();
                QRectF preview(grid.right() + 6, grid.top(), 226, grid.height());
                p.setPen(Qt::NoPen);
                p.setBrush(look.bottom);
                p.drawRoundedRect(preview, look.radius, look.radius);
                if (id.isEmpty()) {
                    p.setPen(look.s.ink);
                    p.setFont(face(14));
                    p.drawText(preview, Qt::AlignCenter, label("混合"));
                } else {
                    Paper::sample(p, preview.adjusted(12, 14, -12, -14), id, skin);
                }
            }
        }
        return true;
    }
    if (event->type() == QEvent::Show)
        turn.open(popup, this, popup->size());
    if (event->type() == QEvent::Hide)
        turn.close();
    return QComboBox::eventFilter(o, event);
}

void Choice::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool expanded = popup->isVisible();
    const bool hot = expanded || underMouse() || (hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange));
    const QRectF cap = QRectF(rect()).adjusted(.75, .75, -.75, -1.25);
    const auto y = cap.center().y();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(46, 31, 8, 36));
    p.drawRoundedRect(cap.translated(0, 1), look.radius, look.radius);
    p.setBrush(look.dark ? QColor("#4c4845") : QColor("#ffffff"));
    p.setPen(QPen(hot ? look.accent : look.line, expanded ? 1.5 : 1.0));
    p.drawRoundedRect(cap, look.radius, look.radius);
    p.setBrush(Qt::NoBrush);
    drawValue(p, cap.adjusted(9, 0, -31, 0), currentIndex());
    p.translate(width() - 14., y + .5);
    p.rotate(turn.currentValue().toReal() * 180.);
    p.setPen(QPen(hot ? look.accent : look.s.ink, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(QPolygonF{{-3.6, -1.8}, {0, 1.8}, {3.6, -1.8}});
}

void Choice::drawValue(QPainter &p, QRectF box, int row) const {
    const auto id = itemData(row).toString(), kind = objectName();
    const auto text = itemText(row);
    p.save();
    p.translate(box.left() + 9, box.center().y());
    bool hasIcon = !id.isEmpty();
    if (kind == "paper" && hasIcon) {
        Paper::sample(p, {-7, -8.25, 14, 16.5}, id, skin);
    } else if (kind == "deleteEffect" && hasIcon) {
        p.setPen(QPen(look.s.ink, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(look.base);
        if (id == "shred") {
            p.drawRect(QRectF(-4.5, -8, 9, 6));
            p.drawRoundedRect(QRectF(-7.5, -3, 15, 4), 1, 1);
            p.setPen(QPen(look.accent, 2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(-4, 3, -5, 7);
            p.drawLine(0, 3, 0, 8);
            p.drawLine(4, 3, 5, 6);
        } else if (id == "crumple") {
            p.drawPolygon(QPolygonF{{-6, -2}, {6, -2}, {4.5, 8}, {-4.5, 8}});
            p.drawLine(-7, -2, 7, -2);
            p.drawLine(-2, 1, -2, 5);
            p.drawLine(2, 1, 2, 5);
            p.setPen(Qt::NoPen);
            p.setBrush(look.accent);
            p.drawPolygon(QPolygonF{{-4, -5}, {-2, -8.5}, {1, -8}, {3, -5}, {1, -3.5}, {-3, -3.5}});
        } else if (id == "plane") {
            p.drawPolygon(QPolygonF{{-8, -1}, {8, -8}, {2, 8}, {-1, 2}});
            p.setPen(QPen(look.accent, 1.5, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(-1, 2, 6, -6);
        } else if (id == "nailong") {
            const auto &dragon = skinAt(Naiwa);
            p.setPen(QPen(dragon.ink, 1., Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(dragon.top);
            p.drawEllipse(QRectF(-5, -8, 13, 15));
            p.setBrush(dragon.ink);
            p.drawEllipse(QPointF(.5, -4), 1.1, 1.1);
            p.drawPolygon(QPolygonF{{-5, -1}, {4, 0}, {-2, 5}});
            p.setBrush(dragon.display);
            p.drawPolygon(QPolygonF{{-9, 2}, {-3, 0}, {0, 2}, {-7, 7}});
            p.drawLine(-6, 3, -4, 2);
        } else {
            p.drawLine(5, -8, 5, -3);
            p.drawLine(QPointF(2.5, -5.5), QPointF(7.5, -5.5));
            p.setPen(Qt::NoPen);
            p.setBrush(look.accent);
            p.drawPolygon(QPolygonF{{-2, -7}, {0, -1}, {5.5, 1}, {0, 3}, {-2, 9}, {-4, 3}, {-9, 1}, {-4, -1}});
        }
    } else if ((kind == "flower" || kind == "tape" || kind == "body" || kind == "decoration") && hasIcon) {
        const QColor color = kind == "body" ? bodyColor(id, look.s.bottom)
                                            : decorationColors(kind == "decoration" ? "original" : id).first;
        QLinearGradient tint(-3, -7, 4, 9);
        tint.setColorAt(0, color.lighter(108));
        tint.setColorAt(1, color.darker(108));
        p.setBrush(tint);
        p.setPen(QPen(look.dark ? QColor(255, 255, 255, 74) : QColor(40, 36, 24, 63), .9));
        if (kind == "tape" || id == "tape") {
            p.rotate(-9);
            p.drawRect(QRectF(-8, -4.5, 16, 9));
        } else if (id == "flower") {
            for (int i = 0; i < 6; i++) {
                p.drawEllipse(QPointF(0, -4.5), 3.2, 3.6);
                p.rotate(60);
            }
            p.setBrush(look.accent);
            p.drawEllipse(QPointF(), 2.7, 2.7);
        } else if (id == "none") {
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(), 7, 7);
            p.drawLine(-5, 5, 5, -5);
        } else if (kind == "body")
            p.drawRoundedRect(QRectF(-8, -6, 16, 12), 3, 3);
        else
            p.drawEllipse(QPointF(), 7, 7);
    } else if ((kind == "font" || kind == "textSize") && hasIcon) {
        const auto px = id == "small" ? 11 : id == "large" ? 17 : 13;
        p.setPen(look.s.ink);
        p.setFont(face(px, id == "mono" ? QFont::Bold : QFont::Normal,
                       id == "type"   ? "Courier New"
                       : id == "mono" ? "Consolas"
                                      : "Segoe UI"));
        p.drawText(QRectF(-11, -11, 22, 22), Qt::AlignCenter, kind == "font" ? "Aa" : "A");
    } else
        hasIcon = false;
    p.restore();
    if (hasIcon)
        box.setLeft(box.left() + 25);
    auto font = face(13);
    while (font.pixelSize() > 11 && QFontMetrics(font).horizontalAdvance(text) > box.width())
        font.setPixelSize(font.pixelSize() - 1);
    p.setFont(font);
    p.setPen(look.s.ink);
    p.drawText(box, Qt::AlignVCenter | Qt::AlignLeft,
               p.fontMetrics().elidedText(text, Qt::ElideRight, qFloor(box.width())));
}
