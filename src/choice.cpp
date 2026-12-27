#include "choice.h"
#include "paper.h"
#include <QListView>
#include <QPainterPath>
#include <QScreen>
#include <QStyledItemDelegate>
#include <array>

ChoiceStyle::ChoiceStyle(int skin)
    : s(skinAt(skin)), dark(skin == 3), accent(std::array{"#d64c09", "#a4563a", "#41464c", "#ffb337"}[skin]),
      line(std::array{"#c3bbae", "#cdb696", "#bfc2c6", "#71685a"}[skin]),
      base(std::array{"#fffefa", "#fffbf3", "#ffffff", "#403c38"}[skin]),
      bottom(std::array{"#f3f0e9", "#fbf0dd", "#f3f4f6", "#373431"}[skin]),
      radius(std::array{5, 8, 6, 4}[skin]) {}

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
        return {box->width() - 8, 31};
    }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &index) const override {
        const bool checked = index.row() == box->currentIndex();
        const bool pointed = o.state.testFlag(QStyle::State_Selected);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        if (pointed || checked) {
            auto tint = pointed && !checked ? box->look.s.ink : box->look.accent;
            tint.setAlpha(pointed && !checked ? 20 : box->look.dark ? 46 : 27);
            p->setBrush(tint);
            p->drawRoundedRect(QRectF(o.rect).adjusted(0, .75, 0, -.75), box->look.radius - 1,
                               box->look.radius - 1);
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

Choice::Choice(int skin) : look(skin) {
    setFixedHeight(29);
    setCursor(Qt::PointingHandCursor);
    auto *list = new QListView;
    list->setMouseTracking(true);
    list->setUniformItemSizes(true);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setView(list);
    setItemDelegate(new Rows(this));
    popup = list->window();
    popup->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    popup->setAttribute(Qt::WA_TranslucentBackground);
    popup->setStyleSheet(
        "QFrame,QListView,QWidget{background:transparent;border:none;padding:0;outline:none;}");
    popup->setContentsMargins(ChoiceStyle::margins());
    popup->installEventFilter(this);
    connect(&turn, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
}

void Choice::showPopup() {
    const auto area = screen()->availableGeometry();
    const auto top = mapToGlobal(QPoint()).y();
    const int available = qMax(top - area.top(), area.bottom() + 1 - top - height());
    popup->setMaximumHeight(available - ChoiceStyle::gap);
    popup->setFixedWidth(width() + ChoiceStyle::side * 2);
    // Esc can leave the view on a different row from the committed selection.
    view()->setCurrentIndex(model()->index(currentIndex(), modelColumn(), rootModelIndex()));
    QComboBox::showPopup();
}

bool Choice::eventFilter(QObject *o, QEvent *event) {
    if (o != popup)
        return QComboBox::eventFilter(o, event);
    if (event->type() == QEvent::Paint) {
        QPainter p(popup);
        look.drawPopup(p, popup->rect());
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
    QLinearGradient light(0, 0, 0, height());
    light.setColorAt(0, look.dark ? QColor("#4b4743") : look.base);
    light.setColorAt(1, look.bottom);
    p.setBrush(light);
    p.setPen(QPen(hot ? look.accent : look.line, expanded ? 1.5 : 1.0));
    p.drawRoundedRect(cap, look.radius, look.radius);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255, 255, 255, look.dark ? 23 : 165), 1));
    p.drawRoundedRect(cap.adjusted(1, 1, -1, -1), look.radius - 1, look.radius - 1);
    p.setPen(QPen(look.dark ? QColor("#655d52") : look.line.lighter(107), 1));
    p.drawLine(QPointF(width() - 27.5, y - 7), QPointF(width() - 27.5, y + 7));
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
        const auto [stock, ink] = Paper::colors(id, 0x524f4a);
        p.setBrush(stock.isValid() ? stock : QColor(Qt::white));
        p.setPen(QPen(look.dark ? QColor(255, 255, 255, 78) : QColor(35, 27, 15, 75), .8));
        QPainterPath sheet;
        sheet.moveTo(-7, -8.25);
        sheet.lineTo(7, -8.25);
        sheet.lineTo(7, 8.25);
        for (int i = 1; i <= 8; i++)
            sheet.lineTo(7 - i * 1.75, i % 2 ? 6.7 : 8.25);
        sheet.closeSubpath();
        p.drawPath(sheet);
        p.setPen(QPen(ink, 1.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(-3.5, -3.5), QPointF(3.5, -3.5));
        p.drawLine(QPointF(-3.5, -.5), QPointF(3.5, -.5));
        p.drawLine(QPointF(-3.5, 2.5), QPointF(.8, 2.5));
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
    p.setFont(face(13));
    p.setPen(look.s.ink);
    p.drawText(box, Qt::AlignVCenter | Qt::AlignLeft,
               p.fontMetrics().elidedText(text, Qt::ElideRight, qFloor(box.width())));
}
