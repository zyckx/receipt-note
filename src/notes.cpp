#include "paper.h"
#include "choice.h"
#include "dialogs.h"
#include "disposal.h"
#include "model.h"
#include "sound.h"
#include "scrollbar.h"
#include "ui.h"

#include <QApplication>
#include <QDateTime>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QMouseEvent>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QScreen>
#include <QSet>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

QPair<QColor, QColor> decorationColors(const QString &name) {
    static const QHash<QString, QPair<QColor, QColor>> colors{
        {"original", {0xd6d6cf, 0xa5a7a2}}, {"yellow", {0xe9ca80, 0xa67832}},
        {"grey", {0xa5a7a2, 0x777b76}},     {"black", {0x454541, 0x20201e}},
        {"red", {0xb84945, 0xa03735}},      {"sage", {0x9caf98, 0x607d61}},
        {"pink", {0xd9a0b1, 0xa96179}},     {"blue", {0x9ab9cf, 0x5c829e}},
        {"lavender", {0xc2b0dd, 0x876cae}}};
    return colors.value(name);
}

namespace {
QPoint position(const QJsonValue &value, QPoint fallback) {
    const auto p = value.toObject();
    return p.isEmpty() ? fallback : QPoint(p.value("x").toInt(), p.value("y").toInt());
}

QPoint bounded(QPoint point, QSize size, QRect area) {
    return {qBound(area.x(), point.x(), qMax(area.x(), area.right() + 1 - size.width())),
            qBound(area.y(), point.y(), qMax(area.y(), area.bottom() + 1 - size.height()))};
}

QRect workArea(QPoint point) {
    QScreen *screen = QGuiApplication::screenAt(point);
    return (screen ? screen : QGuiApplication::primaryScreen())->availableGeometry();
}

// Prefer a full-height placement in right/left/bottom/top order, then the tallest partial fit.
QRect pulledBounds(QWidget *deck, QWidget *printer, QSize wanted) {
    const auto d = deck->geometry().adjusted(-16, -16, 16, 16);
    const auto avoid =
        printer && printer->isVisible() ? printer->geometry().adjusted(-16, -16, 16, 16) : QRect();
    auto screens = QGuiApplication::screens();
    screens.removeOne(deck->screen());
    screens.prepend(deck->screen());
    QRect best;
    for (auto *screen : screens) {
        const auto a = screen->availableGeometry();
        const QList<QPair<QRect, QPoint>> sides{
            {QRect({d.right() + 1, a.top()}, a.bottomRight()), {d.right() + 1, d.y() + 16}},
            {QRect(a.topLeft(), QPoint(d.left() - 1, a.bottom())), {d.left() - wanted.width(), d.y() + 16}},
            {QRect({a.left(), d.bottom() + 1}, a.bottomRight()), {d.x() + 16, d.bottom() + 1}},
            {QRect(a.topLeft(), QPoint(a.right(), d.top() - 1)), {d.x() + 16, d.top() - wanted.height()}}};
        for (auto [side, anchor] : sides) {
            if (!side.isValid())
                continue;
            side &= a;
            QList<QRect> regions{side};
            if (side.intersects(avoid)) {
                regions = {QRect(side.topLeft(), QPoint(side.right(), avoid.top() - 1)),
                           QRect({side.left(), avoid.bottom() + 1}, side.bottomRight()),
                           QRect(side.topLeft(), QPoint(avoid.left() - 1, side.bottom())),
                           QRect({avoid.right() + 1, side.top()}, side.bottomRight())};
            }
            QRect candidate;
            for (auto space : regions) {
                if (space.width() < wanted.width() || space.height() < 100)
                    continue;
                const QSize size(wanted.width(), qMin(wanted.height(), space.height()));
                const QPoint point = bounded(anchor, size, space);
                if (size.height() > candidate.height() ||
                    (size.height() == candidate.height() &&
                     (point - anchor).manhattanLength() < (candidate.topLeft() - anchor).manhattanLength()))
                    candidate = QRect(point, size);
            }
            if (candidate.height() == wanted.height())
                return candidate;
            if (candidate.height() > best.height())
                best = candidate;
        }
    }
    return best;
}

struct Slip {
    QJsonObject note;
    QPixmap face, pieces;
    QList<QRect> checks;
    QRect rect;
    int scroll = 0;
    int range = 0;
    int limit = 680;
    int id() const { return note.value("id").toInt(); }

    void render(qreal dpr, Paper::ScrollCache *cache) {
        face = Paper::render(note, id(), dpr, &checks, scroll, &range, limit, cache);
        scroll = qMin(scroll, range);
        rect.setSize(face.deviceIndependentSize().toSize());
    }

    void cutStrips() {
        // Clip the shadow and paper together once. All five strips share this one image.
        pieces = face;
        QPainter p(&pieces);
        const QSizeF size = pieces.deviceIndependentSize();
        const auto w = size.width(), h = size.height();
        p.setRenderHint(QPainter::Antialiasing);
        p.setCompositionMode(QPainter::CompositionMode_DestinationOver);
        Paper::shadow(p, size, note.value("skin").toInt());
        p.setCompositionMode(QPainter::CompositionMode_Clear);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::black);
        for (int i = 0; i <= 5; ++i) {
            const qreal x = i * w / 5;
            p.drawPolygon(QPolygonF{{x, 0}, {x + .01 * w, h * .45}, {x, h}, {x - .01 * w, h * .45}});
        }
    }
};

void decorate(QPainter &p, const Slip &slip) {
    const auto kind = slip.note.value("decoration").toString();
    if (kind == "none")
        return;
    const bool tape = kind == "tape";
    const auto [base, accent] = decorationColors(slip.note.value(tape ? "tape" : "flower").toString());
    p.save();
    p.translate(slip.rect.width() / 2., kind == "flower" ? 0. : 4.);
    p.setOpacity(p.opacity() * .84);
    p.rotate(tape ? -5 : -11);
    p.setPen(QPen(QColor(255, 253, 228, 95), .8));
    if (tape) {
        const qreal x = slip.rect.width() * .15;
        QLinearGradient g(-x, -12, x, 12);
        g.setColorAt(0, base.darker(108));
        g.setColorAt(.5, base);
        g.setColorAt(1, base.lighter(108));
        p.setBrush(g);
        p.drawPolygon(QPolygonF{{-x, -12},
                                {x, -12},
                                {x - 1., -6},
                                {x, 3},
                                {x - 1., 12},
                                {-x, 12},
                                {-x + 1., 5},
                                {-x, -2},
                                {-x + 1., -8}});
    } else {
        p.scale(kind == "flower" ? 38. / 56 : 34. / 56, kind == "flower" ? 38. / 56 : 34. / 56);
        p.translate(-28, -28);
        QPainterPath path;
        if (kind == "flower") {
            path.moveTo(28, 16);
            path.cubicTo(18, 1, 8, 11, 14, 23);
            path.cubicTo(-1, 23, 1, 38, 15, 39);
            path.cubicTo(10, 52, 25, 56, 30, 43);
            path.cubicTo(40, 56, 52, 45, 43, 35);
            path.cubicTo(58, 32, 54, 16, 41, 19);
            path.cubicTo(42, 5, 29, 4, 28, 16);
        } else {
            path.moveTo(28, 6);
            path.cubicTo(40, 5, 50, 15, 50, 28);
            path.cubicTo(51, 40, 41, 50, 28, 50);
            path.cubicTo(15, 51, 5, 41, 6, 28);
            path.cubicTo(5, 16, 15, 6, 28, 6);
        }
        p.fillPath(path.translated(0, 2), QColor(0, 0, 0, 28));
        p.setBrush(base);
        p.drawPath(path);
        if (kind == "flower") {
            p.setBrush(accent);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(29, 28), 7, 7);
        }
    }
    p.restore();
}

void drawSlip(QPainter &p, const Slip &slip, qreal shred) {
    p.save();
    p.translate(slip.rect.topLeft());
    const auto size = slip.face.deviceIndependentSize();
    const qreal w = size.width(), h = size.height();
    if (shred >= 0) {
        // The cached strips already include the shadow inside the serrations.
        // Release only the outside shadow as the paper first lifts away.
        if (shred < .08) {
            p.save();
            const QRectF paper(QPointF(), size);
            QPainterPath outside;
            outside.addRect(paper.adjusted(-Paper::shadowDepth, 0, Paper::shadowDepth, Paper::shadowDepth));
            outside.addRect(paper);
            p.setClipPath(outside, Qt::IntersectClip);
            p.setOpacity(1. - shred / .08);
            Paper::shadow(p, size, slip.note.value("skin").toInt());
            p.restore();
        }
        p.setOpacity(1 - shred);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const qreal slice = slip.pieces.width() / 5.;
        for (int i = -2; i <= 2; ++i) {
            p.save();
            p.translate(w / 2 + 20 * i * shred, h / 2 + 65 * shred);
            p.rotate(12 * i * shred);
            p.translate(-w / 2, -h / 2);
            p.drawPixmap(QRectF((i + 2) * w / 5, 0, w / 5, h), slip.pieces,
                         QRectF((i + 2) * slice, 0, slice, slip.pieces.height()));
            p.restore();
        }
    } else {
        Paper::shadow(p, size, slip.note.value("skin").toInt());
        p.drawPixmap(0, 0, slip.face);
        decorate(p, slip);
    }
    p.restore();
}
} // namespace

class NoteWindow final : public QWidget {
  public:
    enum Role { Loose, Stack, Pulled, Preview };
    enum Motion { Still, Collect, Discard, Slide };

    NoteWindow(Notes *owner, Role role, int id, QWidget *parent = nullptr);
    void populate(const QJsonArray &data);
    void pin(bool on);
    void showTools(bool visible);
    void animate(Motion kind);
    void setLimit(int height);
    void syncPosition(QPoint at) {
        if (!pressed)
            move(at);
    }
    void dismiss();

    Notes *owner;
    const Role role;
    const int id;
    Motion motion = Still;
    QSize natural;
    bool pinned = false;
    int gapId = 0;

  private:
    void buildTools();
    void refreshTools();
    void syncScroll();
    void toolAction(const QString &key);
    void capturePaper();
    void localCue(const QString &name);
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void leaveEvent(QEvent *) override;
    void keyPressEvent(QKeyEvent *e) override;
    void closeEvent(QCloseEvent *e) override;
    bool event(QEvent *e) override;
#ifdef Q_OS_WIN
    bool nativeEvent(const QByteArray &type, void *message, qintptr *result) override;
#endif
    int layerAt(QPoint pos) const;
    int checkAt(QPoint point) const;
    bool toolbarHit(QPoint point) const;
    bool dragHit(QPoint point) const;
    int dropTarget(QPoint global) const;

    QList<Slip> slips;
    FluentScrollBar *bar = nullptr;
    Paper::ScrollCache cache;
    CueContext audio;
    QFrame *tools = new QFrame(this);
    QToolButton *returnBtn = nullptr;
    QTimer leaveTimer;
    QGraphicsOpacityEffect *opacity = new QGraphicsOpacityEffect(tools);
    QPropertyAnimation fade{opacity, "opacity"};
    QVariantAnimation fx{this};
    QString language;
    int skin = -1;
    int offset = 0, maxOffset = 0;
    bool pressed = false, moved = false;
    QPoint down, original, localDown;
    QJsonArray doomed;
    QString deleteEffect;
    QPixmap deletePaper;
    QRect deleteRect;
};

NoteWindow::NoteWindow(Notes *o, Role r, int number, QWidget *parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint), owner(o), role(r),
      id(number) {
    setWindowTitle("Receipt Note");
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    fx.setObjectName("paperMotion");
    fx.setStartValue(0.);
    fx.setEndValue(1.);
    connect(&fx, &QVariantAnimation::valueChanged, this, [this] {
        update();
        if (role == Stack && motion == Discard && owner->pulled)
            owner->pulled->update();
    });
    if (role == Preview) {
        setObjectName("deletePreview");
        setWindowFlags(windowFlags() | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
        setEnabled(false);
        tools->hide();
        connect(&fx, &QVariantAnimation::finished, this, &NoteWindow::dismiss);
        return;
    }
    setObjectName(role == Stack ? "stack" : QString(role == Pulled ? "pulled-%1" : "note-%1").arg(id));
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    buildTools();
    leaveTimer.setSingleShot(true);
    connect(&leaveTimer, &QTimer::timeout, this, [this] {
        const auto point = mapFromGlobal(QCursor::pos());
        if (!toolbarHit(point) && (role == Stack || layerAt(point) < 0) &&
            !tools->isAncestorOf(QApplication::focusWidget()))
            showTools(false);
    });
    connect(&fx, &QVariantAnimation::finished, this, [this] {
        const Motion ending = motion;
        motion = Still;
        if (ending == Discard) {
            deletePaper = {};
            setEnabled(true);
            if (role == Stack)
                emit owner->action("deleteStack", {{"ids", doomed}});
            else
                emit owner->action("delete", {{"id", id}});
        } else if (ending == Collect) {
            owner->order.removeAll(id);
            owner->loose.remove(id);
            dismiss();
        } else if (ending == Slide) {
            syncScroll();
        }
        update();
    });
}

void NoteWindow::buildTools() {
    tools->setObjectName("noteTools");
    tools->resize(34, 124);
    tools->hide();
    tools->setGraphicsEffect(opacity);
    fade.setDuration(role == Stack ? 140 : 160);
    opacity->setOpacity(0);
    const auto button = [this](QWidget *parent, const QString &key, const QString &icon, const QString &name,
                               int index) {
        auto *b = new QToolButton(parent);
        b->setObjectName(key);
        b->setProperty("glyph", icon);
        b->setProperty("label", name);
        b->setGeometry(3, 3 + index * 30, 28, 28);
        b->setIconSize(QSize(17, 17));
        b->setCursor(Qt::PointingHandCursor);
        b->setFocusPolicy(Qt::TabFocus);
        connect(b, &QToolButton::clicked, this, [this, key] { toolAction(key); });
        return b;
    };
    if (role == Stack) {
        button(tools, "settings", "settings", "批量设置", 0);
        button(tools, "archiveStack", "collect", "批量收纳", 1);
        button(tools, "deleteStack", "trash", "批量删除", 2);
        button(tools, "unstack", "unstack", "取消叠放", 3);
    } else {
        button(tools, "edit", "edit", "编辑小票", 0);
        button(tools, "settings", "settings", "小票设置", 1);
        button(tools, "archive", "collect", "收纳便签", 2);
        button(tools, "trash", "trash", "删除小票", 3);
        if (role == Pulled)
            returnBtn = button(this, "returnStack", "returnStack", "收回", 0);
    }
}

void NoteWindow::refreshTools() {
    const ChoiceStyle look(skin);
    const QColor danger(look.dark ? "#ffada1" : "#b62632");
    setStyleSheet(QStringLiteral(
                      "QFrame#noteTools,QToolButton#returnStack{background:%1;border:1px solid %2;border-radius:9px;}"
                      "QToolButton{border:1px solid transparent;border-radius:6px;background:transparent;}"
                      "QToolButton:hover,QToolButton#returnStack:hover{background:%3;}"
                      "QToolButton[glyph=trash]:hover{background:%4;}"
                      "QToolButton:pressed,QToolButton#returnStack:pressed{background:%2;}"
                      "QToolButton:focus,QToolButton#returnStack:focus{border:2px solid %5;}")
                      .arg(look.base.name(), look.line.name(), look.dark ? "#58534e" : "rgba(60,52,40,24)",
                           look.dark ? "#713f40" : "#ffe2e0", look.accent.name()));
    for (auto *button : findChildren<QToolButton *>()) {
        const auto name = label(button->property("label").toString());
        button->setToolTip(name);
        button->setAccessibleName(name);
        const auto icon = button->property("glyph").toString();
        button->setIcon(symbol(icon, icon == "trash" ? danger : look.s.ink));
    }
}

void NoteWindow::toolAction(const QString &key) {
    if (motion == Discard || motion == Collect || (role == Stack && owner->deletingStack()))
        return;
    if (key == "returnStack") {
        owner->pull(0);
    } else if (key == "settings") {
        emit owner->appearance(id);
    } else if (key == "edit") {
        if (!owner->model->pending().isEmpty()) {
            QToolTip::showText(QCursor::pos(), label("请先处理打印机里当前的小票。"), this);
            return;
        }
        emit owner->action("startEdit", {{"id", id}});
    } else if (key == "trash" || key == "deleteStack") {
        if (role == Stack && !confirmDelete(this, skin, label("是否永久删除叠放中的小票？")))
            return;
        animate(Discard);
    } else {
        emit owner->action(key, {{"id", id}});
    }
}

void NoteWindow::localCue(const QString &name) {
    if (owner->model->settings().value("sound").toBool())
        audio.play(name, 0, role == Preview);
}

void NoteWindow::showTools(bool visible) {
    leaveTimer.stop();
    if (visible == !tools->isHidden())
        return;
    if (!visible) {
        if (owner->openTools == this)
            owner->openTools = nullptr;
        fade.stop();
        tools->hide();
        return;
    }
    if (owner->openTools)
        owner->openTools->showTools(false);
    owner->openTools = this;
    tools->show();
    fade.setStartValue(0.);
    fade.setEndValue(1.);
    fade.start();
}

void NoteWindow::capturePaper() {
    if (role != Stack) {
        deleteRect = slips.first().rect;
        deletePaper = slips.first().face;
        return;
    }
    // Fold the visible stack as one sheet. The pulled slip has its own window.
    deleteRect = {};
    const QRect view = rect().adjusted(0, 22, 0, 0).translated(0, offset);
    for (const auto &slip : std::as_const(slips))
        if (slip.id() != gapId)
            deleteRect |= slip.rect & view;
    if (deleteRect.isEmpty())
        return;
    deletePaper = QPixmap(deleteRect.size() * devicePixelRatioF());
    deletePaper.setDevicePixelRatio(devicePixelRatioF());
    deletePaper.fill(Qt::transparent);
    QPainter p(&deletePaper);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(-deleteRect.topLeft());
    for (const auto &slip : std::as_const(slips))
        if (slip.id() != gapId && deleteRect.intersects(slip.rect))
            drawSlip(p, slip, -1.);
    deleteRect.translate(0, -offset);
}

void NoteWindow::animate(Motion kind) {
    if (motion == kind)
        return;
    if (motion == Discard) {
        deletePaper = {};
        for (auto &slip : slips)
            slip.pieces = {};
        setEnabled(true);
    }
    motion = kind;
    if (bar)
        bar->hide();
    showTools(false);
    fx.stop();
    if (kind == Still)
        return;
    if (kind == Discard) {
        deleteEffect = owner->model->settings().value("deleteEffect").toString();
        if (deleteEffect != "shred")
            capturePaper();
        pressed = false;
        setEnabled(false);
        if (returnBtn)
            returnBtn->hide();
        if (role == Stack) {
            doomed = {};
            for (const auto &slip : std::as_const(slips))
                doomed.append(slip.id());
            if (owner->pulled)
                owner->pulled->animate(Discard);
        }
        // The deck drives both windows and commits the captured IDs exactly once.
        if (role == Pulled && owner->deck->motion == Discard)
            return;
        const auto cue = deleteEffect == "shred" ? QStringLiteral("tear") : deleteEffect;
        if (role == Stack)
            emit owner->sound(cue);
        else
            localCue(cue);
        if (deleteEffect != "shred") {
            fx.setDuration(deleteEffect == "nailong" ? nailongEatMs
                           : deleteEffect == "crumple" ? 1400
                           : deleteEffect == "plane"   ? 1150
                                                       : 1000);
            fx.setEasingCurve(QEasingCurve::Linear);
            fx.start();
            return;
        }
    }
    fx.setDuration(kind == Collect ? 340 : kind == Discard ? 540 : 240);
    QEasingCurve curve(QEasingCurve::BezierSpline);
    if (kind == Slide)
        curve.addCubicBezierSegment({0., 0.}, {.58, 1.}, {1., 1.});
    else
        curve.addCubicBezierSegment({.42, 0.}, {1., 1.}, {1., 1.});
    fx.setEasingCurve(curve);
    fx.start();
}

void NoteWindow::populate(const QJsonArray &data) {
    if (motion == Discard)
        return;
    const auto settings = owner->model->settings();
    if (skin != settings.value("skin").toInt() || language != settings.value("language").toString()) {
        skin = settings.value("skin").toInt();
        setProperty("skin", skin);
        language = settings.value("language").toString();
        refreshTools();
    }
    if (motion == Collect)
        animate(Still);
    bool pinAll = false;
    QHash<int, Slip> saved;
    for (const auto &slip : std::as_const(slips))
        saved.insert(slip.id(), slip);
    slips.clear();
    int right = 0, bottom = 0, y = role == Stack ? 47 : 30;
    int index = 0;
    for (const auto &value : data) {
        auto note = value.toObject();
        const int member = note.value("id").toInt();
        note.remove("pos");
        note["language"] = language;
        note["skin"] = skin;
        pinAll |= note.value("alwaysOnTop").toBool();
        auto slip = saved.take(member);
        if (slip.note != note || slip.face.devicePixelRatio() != devicePixelRatioF()) {
            slip.note = note;
            slip.limit = role == Pulled ? 660 : 680;
            slip.render(devicePixelRatioF(), role == Stack ? nullptr : &cache);
        }
        const int w = slip.rect.width();
        static constexpr int offsets[]{3, -8, 8, 1, 6};
        const int x = role == Stack ? 4 + (304 - w) / 2 + offsets[index % 5] : 10;
        slip.rect.moveTopLeft({x, y});
        bottom = qMax(bottom, y + slip.rect.height());
        right = qMax(right, x + w);
        y += index++ % 2 == 0 ? 48 : 40;
        slips.append(std::move(slip));
    }
    pinned = pinAll;
    if (role == Stack) {
        const int h = qMin(894, screen()->availableGeometry().height());
        natural = {366, qMin(h, bottom + Paper::shadowDepth)};
        maxOffset = qMax(0, bottom + Paper::shadowDepth - natural.height());
        offset = qMin(offset, maxOffset);
    } else {
        const auto &slip = slips.first();
        natural = {slip.rect.width() + 64,
                   30 + Paper::shadowDepth +
                       qMin(slip.rect.height() + slip.range, role == Pulled ? 660 : 680)};
    }
    if (role != Pulled)
        resize(natural);
    tools->move(right + 6, role == Pulled ? 46 : role == Stack ? 49 : 30);
    if (returnBtn)
        returnBtn->move(natural.width() - 42, 10);
    syncScroll();
    pin(pinned || owner->inspected == this);
    update();
}

void NoteWindow::setLimit(int height) {
    auto &slip = slips.first();
    const int limit = height - 30 - Paper::shadowDepth;
    if (limit < slip.rect.height() || (slip.range && limit != slip.limit)) {
        slip.limit = limit;
        slip.render(devicePixelRatioF(), &cache);
        syncScroll();
    }
}

void NoteWindow::syncScroll() {
    if (role == Preview || motion != Still)
        return;
    const auto &slip = slips.first();
    const int range = role == Stack ? maxOffset : slip.range;
    if (!range) {
        if (bar)
            bar->hide();
        return;
    }
    if (!bar) {
        bar = new FluentScrollBar(this);
        bar->setObjectName(role == Stack ? "stackScroll" : "noteScroll");
        connect(bar, &QScrollBar::valueChanged, this, [this](int value) {
            if (role == Stack) {
                offset = value;
            } else {
                auto &current = slips.first();
                current.scroll = value;
                current.render(devicePixelRatioF(), &cache);
            }
            update();
        });
    }
    const auto page = role == Stack ? QRect(0, 22, tools->x() - 6, natural.height() - 22 - Paper::shadowDepth)
                                    : slip.rect;
    bar->setPaper(page, range, role == Stack ? offset : slip.scroll, slip.note.value("paper").toString());
}

void NoteWindow::pin(bool on) {
    if (windowFlags().testFlag(Qt::WindowStaysOnTopHint) == on)
        return;
    const bool visible = isVisible();
    const auto point = pos();
    setWindowFlag(Qt::WindowStaysOnTopHint, on);
    if (visible) {
        move(point);
        show();
    }
}

void NoteWindow::dismiss() {
    if (owner->inspected == this)
        owner->inspected = nullptr;
    showTools(false);
    fx.stop();
    hide();
    deleteLater();
}

void NoteWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool linked = role == Pulled && motion == Discard && owner->deck->motion == Discard;
    const qreal t = (linked ? owner->deck->fx : fx).currentValue().toReal();
    if (motion == Discard && deleteEffect != "shred") {
        if (deletePaper.isNull())
            return;
        if (role != Stack && t < .08) {
            p.save();
            p.translate(deleteRect.topLeft());
            p.setOpacity(1 - t / .08);
            Paper::shadow(p, deleteRect.size(), skin);
            p.restore();
        }
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        if (deleteEffect == "crumple")
            drawCrumple(p, deletePaper, deleteRect, rect(), t);
        else if (deleteEffect == "plane")
            drawPaperPlane(p, deletePaper, deleteRect, rect(), t);
        else if (deleteEffect == "nailong")
            drawNailongEat(p, deletePaper, deleteRect, rect(), t);
        else
            drawStardust(p, deletePaper, deleteRect, t);
        if (role != Stack && t < .08) {
            p.translate(deleteRect.topLeft());
            p.setOpacity(1 - t / .08);
            decorate(p, slips.first());
        }
        return;
    }
    if (motion == Collect) {
        p.setOpacity(1 - t);
        p.translate(rect().center());
        p.scale(1 - .75 * t, 1 - .75 * t);
        p.translate(-rect().center() - QPointF(0, 20 * t));
    } else if (motion == Slide) {
        p.setOpacity(.3 + .7 * t);
        p.translate(-38 * (1 - t), 0.);
    }
    if (role == Stack) {
        p.fillRect(132, 2, 48, 25, QColor(0, 0, 0, 1));
        p.setPen(QPen(QColor(167, 183, 205, underMouse() ? 245 : 135), 1));
        p.drawLine(145, 12, 167, 12);
        p.drawLine(145, 17, 167, 17);
        p.setClipRect(QRect(0, 22, width(), height() - 22));
        p.translate(0, -offset);
    }
    for (auto &slip : slips) {
        if (slip.rect.top() - offset > height() + 24 || slip.rect.bottom() < offset - 70)
            continue;
        if (slip.id() == gapId) {
            p.setPen(QPen(QColor(162, 181, 205), 1, Qt::DashLine));
            p.setBrush(QColor(186, 205, 229, 20));
            p.drawRoundedRect(QRect(slip.rect.topLeft(), QSize(slip.rect.width(), 36)), 4, 4);
        } else {
            if (motion == Discard && slip.pieces.isNull())
                slip.cutStrips();
            drawSlip(p, slip, motion == Discard ? t : -1.);
        }
    }
    if (motion == Discard) {
        // Keep the original trajectories and the desktop window fixed. Feather
        // only the transparent margins where the moving strips leave the window.
        p.resetTransform();
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        const int w = width(), h = height();
        auto feather = [&](QRect area, QPoint from, QPoint to) {
            QLinearGradient gradient(from, to);
            gradient.setColorAt(0., QColor(0, 0, 0, qRound(255 * qMax(0., 1. - t / .08))));
            gradient.setColorAt(1., Qt::black);
            // Cover the last device pixel fully at fractional screen scales.
            p.fillRect(area.adjusted(-1, -1, 1, 1), gradient);
        };
        feather({0, 0, 10, h}, {0, 0}, {10, 0});
        feather({w - 10, 0, 10, h}, {w, 0}, {w - 10, 0});
        feather({0, h - 14, w, 14}, {0, h}, {0, h - 14});
        return;
    }
    if (!tools->isHidden() || role == Stack) {
        p.resetTransform();
        // A fully transparent strip in a layered Windows window doesn't receive hover.
        const int bridge = role == Stack ? 18 : 8;
        p.fillRect(tools->x() - bridge, tools->y(), bridge, tools->height(), QColor(0, 0, 0, 1));
    }
}

int NoteWindow::layerAt(QPoint point) const {
    point.ry() += offset;
    for (int i = int(slips.size()) - 1; i >= 0; --i) {
        const auto &slip = slips.at(i);
        QRect r = slip.rect;
        if (slip.id() == gapId)
            r.setHeight(36);
        if (r.contains(point))
            return i;
        if (slip.id() == gapId || role == Stack || slip.note.value("decoration") == "none")
            continue;
        const int grip = slip.note.value("decoration") == "tape" ? int(r.width() * .3) : 38;
        if (QRect(r.center().x() - grip / 2, r.y() - 20, grip, 40).contains(point))
            return i;
    }
    return -1;
}

int NoteWindow::checkAt(QPoint point) const {
    if (role != Stack && !slips.isEmpty()) {
        const auto &slip = slips.first();
        if (slip.rect.contains(point)) {
            point -= slip.rect.topLeft();
            for (int i = 0; i < slip.checks.size(); ++i)
                if (slip.checks.at(i).isValid() && slip.checks.at(i).adjusted(-3, -3, 3, 3).contains(point))
                    return i;
        }
    }
    return -1;
}

bool NoteWindow::dragHit(QPoint point) const {
    return role == Stack ? QRect(132, 2, 48, 25).contains(point)
                         : role == Loose && layerAt(point) >= 0 && checkAt(point) < 0;
}

int NoteWindow::dropTarget(QPoint global) const {
    auto hit = [this, global](NoteWindow *window) {
        if (window == this || !window->isVisible() || window->motion != Still)
            return 0;
        auto point = window->mapFromGlobal(global);
        if (!window->rect().contains(point) || (window->role == Stack && point.y() < 22))
            return 0;
        const int layer = window->layerAt(point);
        if (layer < 0)
            return 0;
        const auto &slip = window->slips.at(layer);
        point.ry() += window->offset;
        return slip.id() != window->gapId && slip.rect.contains(point) ? slip.id() : 0;
    };
    for (auto it = owner->order.crbegin(); it != owner->order.crend(); ++it)
        if (const int target = hit(owner->loose.value(*it)))
            return target;
    return owner->deck ? hit(owner->deck) : 0;
}

bool NoteWindow::toolbarHit(QPoint point) const {
    if (!tools->isHidden() && tools->geometry().adjusted(-8, 0, 0, 0).contains(point))
        return true;
    if (role == Stack)
        return QRect(tools->x() - 18, tools->y(), 18, tools->height()).contains(point);
    const int reach = bar && bar->isVisible() ? 18 : 11;
    return !slips.isEmpty() && slips.first().rect.contains(point) &&
           point.x() >= slips.first().rect.right() - reach;
}

#ifdef Q_OS_WIN
bool NoteWindow::nativeEvent(const QByteArray &type, void *message, qintptr *result) {
    auto *msg = static_cast<MSG *>(message);
    if (msg->message == WM_NCHITTEST && !pressed) {
        const QPoint point = mapFromGlobal(QCursor::pos());
        if (!(bar && bar->isVisible() && bar->geometry().contains(point)) &&
            layerAt(point) < 0 && !dragHit(point) && !toolbarHit(point) &&
            (!returnBtn || !returnBtn->geometry().contains(point))) {
            *result = HTTRANSPARENT;
            return true;
        }
    }
    return QWidget::nativeEvent(type, message, result);
}
#endif

bool NoteWindow::event(QEvent *e) {
    if (e->type() == QEvent::UngrabMouse)
        pressed = false;
    if (e->type() == QEvent::DevicePixelRatioChange && !slips.isEmpty() && !pressed)
        QTimer::singleShot(0, owner, &Notes::sync);
    return QWidget::event(e);
}

void NoteWindow::mousePressEvent(QMouseEvent *e) {
    if (motion == Discard || motion == Collect)
        return;
    if (e->button() == Qt::RightButton) {
        showTools(true);
        return;
    }
    if (e->button() != Qt::LeftButton)
        return;
    pressed = true;
    moved = false;
    down = e->globalPosition().toPoint();
    original = pos();
    localDown = e->position().toPoint();
}

void NoteWindow::mouseMoveEvent(QMouseEvent *e) {
    if (motion == Discard || motion == Collect)
        return;
    const QPoint point = e->position().toPoint();
    if (pressed) {
        const QPoint delta = e->globalPosition().toPoint() - down;
        if (!moved && QPoint::dotProduct(delta, delta) >= 16) {
            moved = true;
            if (dragHit(localDown)) {
                showTools(false);
                if (role == Loose) {
                    owner->order.removeAll(id);
                    owner->order.append(id);
                    owner->inspect(nullptr);
                }
            }
        }
        if (moved && dragHit(localDown)) {
            move(original + delta);
            if (role == Stack)
                owner->positionPulled();
        }
        return;
    }
    if (toolbarHit(point))
        showTools(true);
    else if (role == Stack || layerAt(point) < 0) {
        if (!tools->isHidden() && !leaveTimer.isActive())
            leaveTimer.start(260);
    } else {
        leaveTimer.stop();
    }
    const bool draggable = dragHit(point);
    if (draggable)
        setCursor(Qt::OpenHandCursor);
    else if (checkAt(point) >= 0 || (role == Stack && layerAt(point) >= 0))
        setCursor(Qt::PointingHandCursor);
    else
        unsetCursor();
}

void NoteWindow::mouseReleaseEvent(QMouseEvent *e) {
    if (!pressed || e->button() != Qt::LeftButton)
        return;
    pressed = false;
    if (moved) {
        if (dragHit(localDown)) {
            const auto release = e->globalPosition().toPoint();
            if (role == Loose && (release - down).manhattanLength() >= QApplication::startDragDistance() &&
                !owner->deletingStack()) {
                if (const int target = dropTarget(release)) {
                    emit owner->action("stackDrop", {{"id", id}, {"target", target}});
                    return;
                }
            }
            const QJsonObject at{{"x", x()}, {"y", y()}};
            emit owner->action(role == Stack ? "stackPosition" : "position", {{"id", id}, {"pos", at}});
        }
        return;
    }
    const int layer = layerAt(localDown);
    if (layer < 0)
        return;
    if (role == Stack) {
        const int target = slips.at(layer).id();
        owner->pull(target == gapId ? 0 : target);
    } else if (const int i = checkAt(localDown); i >= 0) {
        const auto line = slips.first().note.value("lines").toArray().at(i).toObject();
        localCue(line.value("check").toBool() ? "uncheck" : "check");
        emit owner->action("toggle", {{"id", id}, {"index", i}});
    } else if (role == Loose) {
        owner->inspect(this);
    }
}

void NoteWindow::wheelEvent(QWheelEvent *e) {
    if (bar && bar->isVisible())
        bar->wheelEvent(e);
    else
        e->ignore();
}

void NoteWindow::leaveEvent(QEvent *) {
    if (!tools->isHidden())
        leaveTimer.start(260);
}

void NoteWindow::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_Escape) {
        if (role == Pulled)
            owner->pull(0);
        else
            showTools(false);
    } else if (e->key() == Qt::Key_Menu || e->key() == Qt::Key_F10) {
        showTools(true);
        tools->findChildren<QToolButton *>().first()->setFocus(Qt::ShortcutFocusReason);
    } else if (bar && bar->isVisible() && (e->key() == Qt::Key_Home || e->key() == Qt::Key_End ||
               e->key() == Qt::Key_Up || e->key() == Qt::Key_Down ||
               e->key() == Qt::Key_PageUp || e->key() == Qt::Key_PageDown)) {
        bar->keyPressEvent(e);
    } else {
        QWidget::keyPressEvent(e);
    }
}

void NoteWindow::closeEvent(QCloseEvent *e) {
    if (role == Preview) {
        dismiss();
        return;
    }
    e->ignore();
    if (motion == Discard)
        return;
    if (role == Pulled)
        owner->pull(0);
    else
        toolAction(role == Stack ? "archiveStack" : "archive");
}

Notes::Notes(Model *m, QObject *parent) : QObject(parent), model(m) {}

Notes::~Notes() {
    qDeleteAll(loose);
    delete pulled;
    delete deck;
}

void Notes::setPrinter(QWidget *widget) {
    printer = widget;
}

void Notes::previewDeletion(QWidget *panel) {
    stopSoundPreview();
    delete preview.data();
    auto *window = new NoteWindow(this, NoteWindow::Preview, 0, panel);
    preview = window;
    auto sample = model->settings();
    sample["id"] = 1;
    sample["created"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    sample["lines"] = Paper::exampleLines();
    window->populate({sample});
    const QRect box = panel->geometry(), area = panel->screen()->availableGeometry();
    const int left = box.left() - area.left(), right = area.right() - box.right();
    const int needed = window->width() + 10;
    const bool onLeft = left >= needed && right >= needed
                            ? printer && printer->geometry().center().x() > box.center().x()
                            : left > right;
    const int x = onLeft ? box.left() - needed : box.right() + 10;
    window->move(bounded({x, box.center().y() - window->height() / 2}, window->size(), area));
    window->show();
    QTimer::singleShot(220, window, [window] { window->animate(NoteWindow::Discard); });
}

bool Notes::deletingStack() const {
    return deck && (deck->motion == NoteWindow::Discard || (pulled && pulled->motion == NoteWindow::Discard));
}

QWidget *Notes::windowFor(int id) const {
    if (id == 0)
        return deck;
    return pulled && id == pulled->id ? pulled : loose.value(id);
}

void Notes::inspect(NoteWindow *window) {
    if (window)
        emit sound(window == inspected ? "returnToStack" : "pull");
    inspected = inspected == window ? nullptr : window;
    restoreOrder();
}

void Notes::restoreOrder() {
    for (const int key : std::as_const(order)) {
        auto *window = loose.value(key);
        if (window != inspected) {
            window->pin(window->pinned);
            window->raise();
        }
    }
    if (inspected) {
        inspected->pin(true);
        inspected->raise();
    }
}

void Notes::positionPulled() {
    if (!pulled || pulled->motion == NoteWindow::Discard)
        return;
    const auto bounds = pulledBounds(deck, printer, pulled->natural);
    if (!bounds.isValid()) {
        pull(0);
        return;
    }
    pulled->setLimit(bounds.height());
    pulled->setGeometry(bounds);
}

void Notes::pull(int id) {
    if (deletingStack())
        return;
    if (id == 0) {
        if (pulled) {
            pulled->dismiss();
            pulled = nullptr;
            emit sound("returnToStack");
        }
    } else {
        auto *window = new NoteWindow(this, NoteWindow::Pulled, id);
        window->populate({model->note(id)});
        const QRect bounds = pulledBounds(deck, printer, window->natural);
        if (!bounds.isValid()) {
            delete window;
            QToolTip::showText(QCursor::pos(), label("票堆周围没有足够空间。"), deck);
            return;
        }
        if (pulled) {
            pulled->dismiss();
            emit sound("returnToStack");
            QTimer::singleShot(180, window, [this, window] {
                if (pulled == window && window->motion != NoteWindow::Discard)
                    emit sound("pull");
            });
        } else {
            emit sound("pull");
        }
        pulled = window;
        pulled->setLimit(bounds.height());
        pulled->setGeometry(bounds);
        pulled->animate(NoteWindow::Slide);
        pulled->show();
    }
    deck->gapId = id;
    deck->update();
}

void Notes::sync() {
    const auto stack = model->stack();
    QSet<int> stacked;
    for (const auto &v : stack)
        stacked.insert(v.toObject().value("id").toInt());
    if (pulled && !stacked.contains(pulled->id)) {
        pulled->dismiss();
        pulled = nullptr;
        deck->gapId = 0;
    }
    const auto primary = QGuiApplication::primaryScreen()->availableGeometry();
    const auto base =
        printer ? printer->geometry() : QRect(primary.topRight() - QPoint(340, -50), QSize(340, 270));
    if (stack.isEmpty()) {
        if (deck) {
            deck->dismiss();
            deck = nullptr;
        }
    } else {
        if (!deck)
            deck = new NoteWindow(this, NoteWindow::Stack, 0);
        const auto first = stack.first().toObject();
        const QPoint point = position(model->state.value("stackPos"),
                                      position(first.value("pos"), base.topLeft() + QPoint(-370, 0)));
        deck->populate(stack);
        deck->syncPosition(bounded(point, deck->size(), workArea(point)));
        if (!deck->isVisible())
            deck->show();
        if (pulled) {
            pulled->populate({model->note(pulled->id)});
            positionPulled();
        }
    }
    QSet<int> remaining;
    const auto desktop = model->desktop();
    for (const auto &v : desktop) {
        const auto note = v.toObject();
        const int id = note.value("id").toInt();
        if (stacked.contains(id))
            continue;
        remaining.insert(id);
        auto *&window = loose[id];
        if (!window) {
            window = new NoteWindow(this, NoteWindow::Loose, id);
            order.append(id);
        }
        const auto point = position(note.value("pos"), base.topLeft() + looseOffset(id));
        const auto area = workArea(point);
        window->populate({note});
        window->setLimit(qMin(area.height(), window->height()));
        if (window->height() > area.height())
            window->resize(window->width(), area.height());
        window->syncPosition(bounded(point, window->size(), area));
        if (!window->isVisible())
            window->show();
    }
    const auto existing = loose.keys();
    for (int id : existing) {
        if (remaining.contains(id))
            continue;
        auto *window = loose.value(id);
        if (model->note(id).value("archived").toBool()) {
            window->animate(NoteWindow::Collect);
        } else {
            loose.remove(id);
            order.removeAll(id);
            window->dismiss();
        }
    }
    if (inspected)
        inspected->raise();
}
