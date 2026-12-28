#include "printer.h"
#include "choice.h"
#include "ui.h"
#include "skinart.h"
#include <QAbstractButton>
#include <QApplication>
#include <QCloseEvent>
#include <QGraphicsDropShadowEffect>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QScreen>
#include <QShortcut>
#include <QSyntaxHighlighter>
#include <QTextBlock>
#include <QScrollBar>
#include <QWindow>
#include <QEasingCurve>
#include <QPainterPath>
#include <cmath>

class Key : public QAbstractButton {
  public:
    int theme = 0;
    QString iconName;
    int slot = 0;
    qreal offset = 0;
    QRectF faceRect;
    bool compact = false;
    explicit Key(QWidget *parent) : QAbstractButton(parent) {
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        const auto &s = skinAt(theme);
        const QColor ink = compact && theme == Typewriter ? s.accentText : s.ink;
        if (!isEnabled() && objectName() != "cutter")
            p.setOpacity(.76);
        if (objectName() == "cutter") {
            p.translate(offset, 0);
            drawCutter(p, rect(), theme, isDown());
        } else if (compact) {
            if (underMouse())
                p.fillRect(rect(), QColor(128, 128, 128, 40));
            if (iconName == "dock" && property("right").toBool()) {
                p.translate(width(), 0);
                p.scale(-1, 1);
            }
            symbol(iconName, ink).paint(&p, rect().adjusted(6, 6, -6, -6));
        } else if (objectName() != "laughAgain") {
            drawKey(p, faceRect, theme, slot, iconName, text(), isDown(), underMouse());
        }
        if (hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange)) {
            p.setPen(QPen(ink, 1, Qt::DotLine));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(rect().adjusted(2, 2, -3, -3), 4, 4);
        }
    }
    void enterEvent(QEnterEvent *e) override {
        QAbstractButton::enterEvent(e);
        update();
    }
    void leaveEvent(QEvent *e) override {
        QAbstractButton::leaveEvent(e);
        update();
    }
};

class ReceiptEntry final : public QPlainTextEdit {
    // Keep each list mark as one editable character. The glyph and the
    // corresponding paper checkbox are drawn with the same stroke geometry.
    struct Marks : QSyntaxHighlighter {
        using QSyntaxHighlighter::QSyntaxHighlighter;
        int skin = 0;
        static bool startsList(const QString &s) {
            return !s.isEmpty() && QStringLiteral("□☐☑○◉").contains(s.front());
        }
        void highlightBlock(const QString &text) override {
            if (skin == 3 || skin == Handheld)
                return;
            QTextCharFormat ink;
            ink.setTextOutline(
                QPen(skinAt(skin).text, skin == 2 ? .28 : .38, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            setFormat(0, int(text.size()), ink);
            if (!startsList(text))
                return;
            QTextCharFormat mark;
            mark.setFontFamilies({"Segoe UI Symbol"});
            mark.setForeground(Qt::transparent);
            mark.setFontLetterSpacingType(QFont::AbsoluteSpacing);
            mark.setFontLetterSpacing(std::array{4.8, 4., 5.5}[paperSkin(skin)]);
            setFormat(0, 1, mark);
        }
    };
    Marks *marks;
    QString displayLanguage;

  public:
    explicit ReceiptEntry(QWidget *parent) : QPlainTextEdit(parent), marks(new Marks(document())) {}
    void setDisplay(int skin, const QString &language) {
        if (marks->skin == skin && displayLanguage == language)
            return;
        marks->skin = skin;
        displayLanguage = language;
        setFont(Paper::typeface(skin, skin >= Radio ? 15 : std::array{16, 14, 16, 15}[skin], language, true));
        if (skin == 3) {
            auto *glow = new QGraphicsDropShadowEffect;
            glow->setOffset(0, 0);
            glow->setBlurRadius(3.5 * devicePixelRatioF());
            glow->setColor(QColor(255, 145, 1, 160));
            setGraphicsEffect(glow);
        } else
            setGraphicsEffect(nullptr);
        marks->rehighlight();
    }
    void paintEvent(QPaintEvent *e) override {
        QPlainTextEdit::paintEvent(e);
        if (marks->skin == Handheld)
            return;
        QPainter p(viewport());
        if (marks->skin == 3) {
            // Only the lit pixels should contribute to the amber glow.
            p.setCompositionMode(QPainter::CompositionMode_SourceAtop);
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(QColor(15, 9, 3, 86), .46));
            for (int x = 1; x < viewport()->width(); x += 2)
                p.drawLine(x, 0, x, viewport()->height());
            for (int y = 1; y < viewport()->height(); y += 2)
                p.drawLine(0, y, viewport()->width(), y);
            return;
        }
        const auto selection = textCursor();
        for (auto block = firstVisibleBlock(); block.isValid(); block = block.next()) {
            const QRect caret = cursorRect(QTextCursor(block));
            if (caret.top() >= viewport()->height())
                break;
            const auto text = block.text();
            if (!Marks::startsList(text) || (selection.selectionStart() <= block.position() &&
                                             block.position() < selection.selectionEnd()))
                continue;
            const auto c = text.front();
            const qreal box = marks->skin == 1 ? 11. : 13.;
            Paper::mark(p, {caret.x() + .9, caret.y() + (caret.height() - box) * .5, box, box},
                        palette().color(QPalette::Text), c == u'○' || c == u'◉', c == u'☑' || c == u'◉');
        }
    }
};
namespace {
class FormatMenu final : public QMenu {
    const ChoiceStyle theme;

  public:
    FormatMenu(QWidget *parent, int skin) : QMenu(parent), theme(skin) {
        setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setFont(face(13));
        setContentsMargins(ChoiceStyle::margins());
        setMinimumWidth(180);
        setStyleSheet("QMenu{background:transparent;border:none;padding:0;}"
                      "QMenu::item{min-height:31px;padding:0 12px 0 31px;}");
    }
    void openAt(QWidget *button) {
        PopupMotion motion;
        motion.open(this, button, sizeHint());
        exec(pos());
    }

  private:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        theme.drawPopup(p, rect());
        for (auto *action : actions()) {
            const QRectF row = actionGeometry(action);
            const bool active = action == activeAction();
            if (active) {
                QColor tint = theme.accent;
                tint.setAlpha(theme.dark ? 46 : 27);
                p.setPen(Qt::NoPen);
                p.setBrush(tint);
                p.drawRoundedRect(row.adjusted(0, .75, 0, -.75), theme.radius - 1, theme.radius - 1);
            }
            p.setPen(active ? theme.accent : theme.s.ink);
            p.drawText(QRectF(row.x() + 6, row.y(), 18, row.height()), Qt::AlignCenter,
                       action->data().toString());
            p.setPen(theme.s.ink);
            p.drawText(row.adjusted(31, 0, -8, 0), Qt::AlignVCenter | Qt::AlignLeft, action->text());
        }
    }
};

double ease(double t, double x1, double y1, double x2, double y2) {
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({x1, y1}, {x2, y2}, {1, 1});
    return curve.valueForProgress(qBound(0., t, 1.));
}
QJsonObject point(QPoint pos) {
    return {{"x", pos.x()}, {"y", pos.y()}};
}
} // namespace

Printer::Printer(Model &state, QString file)
    : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint), model(state),
      path(std::move(file)), notes(&state), entry(new ReceiptEntry(this)) {
    setWindowTitle("Receipt Note");
    setObjectName("printer");
    setAttribute(Qt::WA_TranslucentBackground);
    setLanguage(model.settings().value("language").toString());
    entry->setObjectName("entry");
    entry->setFrameStyle(QFrame::NoFrame);
    entry->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    entry->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    entry->setTabChangesFocus(true);
    entry->document()->setDocumentMargin(0);
    entry->setStyleSheet("QPlainTextEdit{background:transparent;border:none;padding:0;}");
    entry->viewport()->setAutoFillBackground(false);
    entry->installEventFilter(this);
    auto key = [this](QString name, auto fn) {
        auto *b = new Key(this);
        keys[name] = b;
        b->setObjectName(name);
        connect(b, &QAbstractButton::clicked, this, fn);
    };
    key("settings", [this] { panel("settings"); });
    key("list", [this] { showList(); });
    key("archive", [this] { panel("archive"); });
    key("collect", [this] { dispatch("collect"); });
    key("stack", [this] { dispatch(model.stack().isEmpty() ? "stackAll" : "unstack"); });
    key("power", [this] { close(); });
    key("minus", [this] { dispatch("collapse", {{"value", true}, {"side", "left"}}); });
    key("dock", [this] { dispatch("collapse", {{"value", false}}); });
    key("print", [this] { print(); });
    key("cutNow", [this] { cut(); });
    key("edit", [this] {
        cue("tear");
        start(RetractEdit, 240);
    });
    key("void", [this] {
        if (printed()) {
            cue("tear");
            start(RetractVoid, 240);
        } else
            dispatch("void");
    });
    key("cutter", [this] { cut(); });
    key("laughAgain", [this] { printerCue("laughAgain"); });
    keys["cutter"]->installEventFilter(this);
    keys["cutter"]->setCursor(Qt::OpenHandCursor);
    rail->installEventFilter(this);
    rail->setCursor(Qt::OpenHandCursor);
    connect(entry, &QPlainTextEdit::textChanged, this, [this] {
        if (!entry->isReadOnly()) {
            auto text = entry->toPlainText();
            const int limit =
                model.pending().isEmpty()
                    ? 600
                    : qMax(600, int(Model::toText(model.pending().value("lines").toArray()).size()));
            if (text.size() > limit) {
                QTextCursor remaining(entry->document());
                remaining.setPosition(text.at(limit - 1).isHighSurrogate() ? limit - 1 : limit);
                remaining.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
                remaining.removeSelectedText();
            }
            keys["print"]->setEnabled(!entry->toPlainText().trimmed().isEmpty());
        }
    });
    auto *hideKey = new QShortcut(QKeySequence("Ctrl+Q"), this);
    hideKey->setContext(Qt::ApplicationShortcut);
    connect(hideKey, &QShortcut::activated, this, [this] { close(); });
    connect(&notes, &Notes::action, this, &Printer::dispatch);
    connect(&notes, &Notes::sound, this, &Printer::cue);
    connect(&notes, &Notes::appearance, this,
            [this](int id) { panel(id ? "note-settings" : "stack-settings", id); });
    saveTimer.setSingleShot(true);
    saveTimer.setInterval(160);
    connect(&saveTimer, &QTimer::timeout, this, &Printer::save);
    dockTimer.setInterval(300);
    dockTimer.setSingleShot(true);
    connect(&dockTimer, &QTimer::timeout, this, [this] {
        if (collapsed() || !isVisible() || motion != Idle)
            return;
        QRect a = screen()->availableGeometry();
        bool left = x() <= a.left() + 12;
        if (left || geometry().right() >= a.right() - 12)
            dispatch("collapse", {{"value", true}, {"side", left ? "left" : "right"}});
    });
    // The default Qt animation tick is 16 ms, even on high-refresh displays.
    pulse.setTimerType(Qt::PreciseTimer);
    connect(&driver, &QAnimationDriver::started, this,
            [this] { pulse.start(qRound(1000. / screen()->refreshRate())); });
    connect(&driver, &QAnimationDriver::stopped, &pulse, &QTimer::stop);
    connect(&pulse, &QTimer::timeout, &driver, &QAnimationDriver::advance);
    driver.install();
    laugh.setObjectName("laughMotion");
    auto repaintPose = [this] { update(width() - 155, 0, 155, 230); };
    connect(&laugh, &QVariantAnimation::valueChanged, this, repaintPose);
    connect(&laugh, &QVariantAnimation::finished, this, repaintPose);
    frame.setObjectName("printerMotion");
    frame.setStartValue(0.);
    frame.setEndValue(1.);
    connect(&frame, &QVariantAnimation::valueChanged, this, [this] {
        const int ms = frame.currentTime();
        if (motion == Sweep) {
            const double t = (ms - sweepDelay) / double(frame.duration() - sweepDelay - 25);
            cutterAt(from + (travel - from) * ease(t, .2, .65, .3, 1));
        } else if (motion == Return || motion == Drop) {
            const double t = ms / 340.;
            auto step = [](double a, double b, double v) { return a + (b - a) * ease(v, .25, .1, .25, 1); };
            cutterAt(t < .70   ? step(from, -3, t / .70)
                     : t < .86 ? step(-3, 2, (t - .70) / .16)
                               : step(2, 0, (t - .86) / .14));
        }
        if (motion != Sweep && motion != Return)
            update(0, paperStart.y() - 12, width(), height() - paperStart.y() + 12);
    });
    connect(&frame, &QVariantAnimation::finished, this, &Printer::finishMotion);
    auto saved = model.state.value("printerPos").toObject();
    QRect a = qApp->primaryScreen()->availableGeometry();
    move(saved.isEmpty()
             ? QPoint(a.right() - Model::paperWidth(model.settings()["size"].toString()) - 191, a.top() + 50)
             : QPoint(saved["x"].toInt(), saved["y"].toInt()));
    layoutMachine();
    place();
    notes.setPrinter(this);
    notes.sync();
    auto adjustScreen = [this] {
        layoutMachine();
        place();
    };
    winId();
    connect(windowHandle(), &QWindow::screenChanged, this, adjustScreen, Qt::QueuedConnection);
    auto watch = [this, adjustScreen](QScreen *display) {
        connect(
            display, &QScreen::availableGeometryChanged, this,
            [this, display, adjustScreen] {
                if (screen() == display)
                    adjustScreen();
            },
            Qt::QueuedConnection);
    };
    for (auto *display : qApp->screens())
        watch(display);
    connect(qApp, &QGuiApplication::screenAdded, this, watch);
}
void Printer::cue(const QString &name) {
    if (model.settings().value("sound").toBool())
        audio.play(name);
}
void Printer::printerCue(const QString &name) {
    if (skin == Naiwa && (name == "print" || name == "cutter" || name == "laughAgain")) {
        // The three source clips are consecutive in the atlas. Paper motion has its own clock.
        const int ms = name == "print" ? laughPrintMs : name == "laughAgain" ? laughAgainMs : laughCutMs;
        laugh.stop();
        if (name == "cutter") {
            // Spring back through the fall during the silent tail.
            laugh.setKeyValues({{0., 228}, {.90, 295}, {1., 255}});
        } else {
            const int first = name == "print" ? 0 : 120;
            laugh.setKeyValues({{0., first}, {1., first + ms * 30 / 1000}});
        }
        laugh.setDuration(ms);
        laugh.start();
    }
    const int profile = model.printerSound();
    if (model.settings().value("sound").toBool() && (name != "laughAgain" || profile == Naiwa) &&
        (name != "tear" || profile != Naiwa))
        audio.play(name, profile);
}
void Printer::installTray() {
    tray.setIcon(QApplication::windowIcon());
    tray.setToolTip("Receipt Note");
    tray.setContextMenu(&menu);
    connect(&tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason why) {
        if (why == QSystemTrayIcon::Trigger || why == QSystemTrayIcon::DoubleClick)
            openPrinter();
    });
    updateMenu();
    tray.show();
}
void Printer::updateMenu() {
    menu.clear();
    menu.addAction(label("显示打印机"), this, &Printer::openPrinter);
    menu.addAction(label("设置"), this, [this] { panel("settings"); });
    menu.addAction(label("收纳夹"), this, [this] { panel("archive"); });
    menu.addAction(label("一键收纳"), this, [this] { dispatch("collect"); });
    menu.addSeparator();
    menu.addAction(label("关闭打印机"), this, [this] { close(); });
    // Closing an individual note archives it. Exit the loop without sending close events to notes.
    menu.addAction(label("退出"), qApp, [] { QCoreApplication::exit(0); });
}
void Printer::save() {
    saveTimer.stop();
    QString why;
    if (!model.save(path, &why))
        QMessageBox::critical(this, "Receipt Note", path + "\n" + why);
}
void Printer::openPrinter() {
    show();
    raise();
    activateWindow();
    if (!collapsed() && !printed())
        entry->setFocus();
}
void Printer::recall() {
    if (collapsed())
        dispatch("collapse", {{"value", false}});
    if (isMinimized())
        showNormal();
    openPrinter();
}
QJsonObject Printer::createMemo(const QString &text) {
    Model updated = model;
    const int id = updated.state.value("next").toInt();
    const auto at = point(pos() + Notes::looseOffset(id));
    if (!updated.apply("memo", {{"text", text}, {"pos", at}}))
        return {{"ok", false}, {"error", "备忘录内容不能为空"}};
    QString why;
    if (!updated.save(path, &why))
        return {{"ok", false}, {"error", why}};
    model = std::move(updated);
    notes.sync();
    if (motion != Sweep && motion != Drop)
        layoutMachine();
    for (const auto name : {"archive", "stack-settings"})
        if (auto *panel = panels.value(name).data())
            populate(panel);
    return {{"ok", true}, {"id", id}};
}
void Printer::closeEvent(QCloseEvent *e) {
    e->ignore();
    hide();
    for (const QString &name : {"settings", "archive"})
        if (panels.value(name))
            panels[name]->close();
    save();
}
void Printer::dispatch(QString type, QJsonObject args) {
    if (notes.deletingStack() && (type == "stackAll" || type == "stackDrop" || type == "unstack" ||
                                  type == "archiveStack" || type == "collect" || type == "stackSetting"))
        return;
    const bool dock = collapsed();
    const bool editing = model.pending().value("editing").toBool();
    if (type == "startEdit" && model.pending().isEmpty())
        draft = entry->toPlainText();
    if (!model.apply(type, args))
        return;
    if (type.endsWith("osition")) {
        saveTimer.start();
        return;
    }
    if (type == "setting") {
        if (args["key"] == "language") {
            setLanguage(model.settings().value("language").toString());
            updateMenu();
        }
        if (args["key"] == "sound" && !args["value"].toBool())
            stopCues();
        if (args["key"] == "skin") {
            laugh.stop();
            stopSoundPreview();
        }
    }
    if (type == "cut" || type == "void") {
        entry->setReadOnly(false);
        entry->setPlainText(draft);
        draft.clear();
    }
    if (type == "print" && !editing)
        draft.clear();
    if (type == "collapse")
        cue(collapsed() ? "collapse" : "expand");
    if (type == "archive" || type == "archiveStack")
        cue("archive");
    if (type == "collect")
        cue("collect");
    if (type == "stackAll" || type == "stackDrop")
        cue("stack");
    if (type == "unstack")
        cue("unstack");
    if (type == "restore" || type == "restoreAll")
        cue("restore");
    if (type == "deleteArchived" || (type == "delete" && args["archived"].toBool()))
        cue("tear");
    if (type == "print") {
        scroll = 0;
        printerCue("print");
    }
    // Show the new window at the last falling frame before shrinking the printer.
    if (type == "cut")
        notes.sync();
    if (motion != Sweep && motion != Drop)
        layoutMachine();
    if (dock != collapsed())
        place(true);
    if (type == "startEdit")
        openPrinter();
    if (type == "edit" || type == "cut" || type == "void")
        entry->setFocus();
    if (type != "cut")
        notes.sync();
    refreshPanels();
    save();
}

void Printer::print() {
    if (!printed() && !composing && motion == Idle && !entry->toPlainText().trimmed().isEmpty())
        dispatch("print", {{"text", entry->toPlainText()}});
}
void Printer::showList() {
    const QTextCursor cursor = entry->textCursor();
    FormatMenu list(this, skin);
    const QStringList formats = {"square", "circle", "bullet", "dash", "star", "diamond", "number", "none"};
    const QStringList names = {"方框", "圆圈", "圆点", "横线", "星形", "菱形", "数字列表", "清除格式"};
    const QStringList marks = {"□", "○", "•", "—", "★", "◆", "1.", "×"};
    for (int i = 0; i < formats.size(); i++) {
        auto *action = list.addAction(label(names[i]), this, [this, cursor, kind = formats[i]] {
            auto before = entry->toPlainText();
            auto result =
                Model::formatSelection(before, cursor.selectionStart(), cursor.selectionEnd(), kind);
            auto text = result["text"].toString();
            if (text.length() > qMax<qsizetype>(600, before.length()))
                return;
            auto c = entry->textCursor();
            c.select(QTextCursor::Document);
            c.insertText(text);
            c.setPosition(result["start"].toInt());
            c.setPosition(result["end"].toInt(), QTextCursor::KeepAnchor);
            entry->setTextCursor(c);
        });
        action->setData(marks[i]);
    }
    list.openAt(keys["list"]);
    entry->setFocus();
}

void Printer::layoutMachine() {
    const auto settings = model.settings(), p = model.pending();
    const bool editing = p.value("editing").toBool(), hasPaper = printed();
    const bool busy = motion == Sweep || motion == Drop || motion == RetractEdit || motion == RetractVoid;
    const int next = p.value("sourceId").toInt(model.state.value("next").toInt());
    const int width = Model::paperWidth((p.isEmpty() ? settings : p).value("size").toString()) + 132;
    const int theme = settings.value("skin").toInt();
    if (w != width || skin != theme || cachedNumber != next || cachedBody != settings["body"].toString() ||
        housing.devicePixelRatio() != devicePixelRatioF()) {
        w = width;
        skin = theme;
        cachedNumber = next;
        cachedBody = settings["body"].toString();
        housing = machine(skin, w, next, devicePixelRatioF(), cachedBody);
    }
    auto &s = skinAt(skin);
    if (editing && !wasEditing)
        entry->setPlainText(p["text"].toString());
    if (hasPaper && !wasPrinted) {
        if (entry->toPlainText() != p["text"].toString())
            entry->setPlainText(p["text"].toString());
        start(Feed, 930);
    }
    entry->setReadOnly(hasPaper);
    wasEditing = editing;
    wasPrinted = hasPaper;
    entry->setPlaceholderText(label("请输入…"));
    entry->setAccessibleName(label("请输入…"));
    const auto &a = art[skin];
    entry->setDisplay(skin, settings.value("language").toString());
    auto pal = entry->palette();
    pal.setColor(QPalette::Text, s.text);
    QColor placeholder = s.text;
    placeholder.setAlpha(144);
    pal.setColor(QPalette::PlaceholderText, placeholder);
    entry->setPalette(pal);
    entry->setGeometry(a.entry(w));
    entry->setVisible(!collapsed());
    auto button = [&](QString name, QString hint, QRect r, QString icon, QString text = {}, int slot = -1,
                      QRectF keyFace = {}) {
        auto b = keys[name];
        b->setProperty("used", true);
        b->theme = skin;
        b->compact = collapsed();
        b->setGeometry(r);
        b->setText(text);
        b->iconName = icon;
        b->slot = slot;
        b->faceRect = keyFace.translated(-r.topLeft());
        b->setToolTip(label(hint) + (name == "print" ? "  Ctrl+Enter" : ""));
        b->setAccessibleName(label(hint));
        b->setEnabled(true);
        b->show();
        b->update();
    };
    for (auto b : keys)
        b->setProperty("used", false);
    bool stacked = !model.stack().isEmpty();
    QString stackIcon = stacked ? "unstack" : "stack", stackName = stacked ? "取消叠放" : "一键叠放";
    rail->setVisible(!collapsed() && hasPaper);
    if (collapsed()) {
        setFixedSize(48, 160);
        button("dock", "展开主机", {8, 8, 32, 32}, "dock");
        keys["dock"]->setProperty("right", model.state.value("dockSide") == "right");
        button("collect", "一键收纳", {8, 45, 32, 32}, "collect");
        button("archive", "收纳夹", {8, 81, 32, 32}, "archive");
        button("stack", stackName, {8, 117, 32, 32}, stackIcon);
    } else {
        auto cap = [&](int slot, QString name, QString hint, QString icon, QString text = {},
                       QRectF target = {}) {
            const QRectF face = target.isEmpty() ? a.cap(slot, w) : target;
            const int mx = slot >= 5 ? 4 : slot == 4 ? 0 : 2;
            const int my = slot >= 5 ? 4 : 2;
            button(name, hint, face.toAlignedRect().adjusted(-mx, -my, mx, my), icon, text, slot, face);
        };
        cap(6, "power", "关闭打印机", "power");
        cap(5, "minus", "收起主机", "minus");
        cap(0, "settings", "设置", "settings");
        if (skin == Naiwa)
            button("laughAgain", "捧腹大笑", {w - 99, 52, 110, 160}, {});
        if (hasPaper) {
            cap(1, "archive", "收纳夹", "archive");
            cap(2, "edit", "编辑", "edit");
            cap(3, "void", "作废", "trash");
            cap(4, "cutNow", "点击或向右滑动切纸", "cut", label("切纸"));
            keys["cutNow"]->setEnabled(motion == Idle || motion == Return);
            keys["edit"]->setEnabled(!busy);
            keys["void"]->setEnabled(!busy);
        } else {
            cap(1, "list", "列表格式", "list");
            cap(2, "archive", "收纳夹", "archive");
            cap(3, "stack", stackName, stackIcon);
            if (editing) {
                auto r = a.cap(4, w);
                const auto mid = r.center().x();
                r.setRight(mid - 1);
                cap(4, "void", "取消", {}, label("取消"), r);
                r.moveLeft(mid + 1);
                cap(4, "print", "打印", "print", {}, r);
            } else {
                cap(4, "print", "打印", "print", skin == 1 ? QString() : skin == 0 ? "PRINT" : label("打印"));
            }
            keys["print"]->setEnabled(!entry->toPlainText().trimmed().isEmpty());
        }
        auto blade = a.map(a.blade).center().toPoint();
        travel = w - 2 * (blade.x() - 12);
        button("cutter", "点击或向右滑动切纸", {blade.x() - 21 + qRound(cutX), blade.y() - 15, 42, 30}, {});
        rail->setGeometry(blade.x() - 21, blade.y() - 12, travel + 42, 24);
        rail->setToolTip(keys["cutter"]->toolTip());
        keys["cutter"]->setEnabled(hasPaper && (motion == Idle || motion == Return));
        keys["minus"]->setEnabled(!busy);
        keys["power"]->setEnabled(!busy);
        refreshPaper();
    }
    keys["stack"]->setEnabled(!model.desktop().isEmpty());
    for (auto b : keys)
        if (!b->property("used").toBool())
            b->hide();
    update();
}

void Printer::refreshPaper() {
    if (collapsed())
        return;
    const int limit = qMax(80, qMin(680, screen()->availableGeometry().height() - 300));
    if (printed()) {
        auto n = model.pending();
        n["language"] = model.settings().value("language");
        n["skin"] = skin;
        paper = Paper::render(n, model.state.value("next").toInt(), devicePixelRatioF(), nullptr, scroll,
                              &maxScroll, limit);
        scroll = qBound(0, scroll, maxScroll);
        paperStart = {12 + (w - qRound(paper.deviceIndependentSize().width())) / 2, art[skin].paperTop()};
        // Rasterize the diffuse shadow once, not 29 translucent paths on every rotating frame.
        const auto size = paper.deviceIndependentSize();
        const auto dpr = paper.devicePixelRatio();
        paperShadow = QPixmap(paper.size() + QSize(qCeil(36 * dpr), qCeil(Paper::shadowDepth * dpr)));
        paperShadow.setDevicePixelRatio(dpr);
        paperShadow.fill(Qt::transparent);
        QPainter shade(&paperShadow);
        shade.setRenderHint(QPainter::Antialiasing);
        shade.translate(12, 0);
        Paper::shadow(shade, size, skin);
    } else {
        paper = QPixmap();
        paperShadow = QPixmap();
    }
    const int height = paper.isNull() ? SkinArt::canvasHeight
                                      : paperStart.y() + qCeil(paper.deviceIndependentSize().height()) + 44 +
                                            Paper::shadowDepth;
    if (size() != QSize(w + 24, height)) {
        setFixedSize(w + 24, height);
        place();
    }
    update();
}
void Printer::place(bool dockChanged) {
    positioning = true;
    dockTimer.stop();
    auto *target = QGuiApplication::screenAt(pos());
    auto a = (target ? target : screen())->availableGeometry();
    bool right = model.state.value("dockSide") == "right";
    int px = x();
    if (collapsed() || dockChanged) {
        int margin = collapsed() ? 0 : 14;
        px = right ? a.right() + 1 - width() - margin : a.left() + margin;
    }
    move(qBound(a.left(), px, qMax(a.left(), a.right() + 1 - width())),
         qBound(a.top(), y(), qMax(a.top(), a.bottom() + 1 - height())));
    if (!collapsed())
        model.apply("printerPosition", {{"pos", point(pos())}});
    positioning = false;
}
void Printer::moveEvent(QMoveEvent *event) {
    QWidget::moveEvent(event);
    if (!isVisible() || positioning || collapsed())
        return;
    dispatch("printerPosition", {{"pos", point(event->pos())}});
    dockTimer.start();
}
void Printer::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::ActivationChange && !isActiveWindow() && dragging)
        releaseCutter(true);
    if (event->type() == QEvent::DevicePixelRatioChange && !housing.isNull())
        layoutMachine();
}
void Printer::mousePressEvent(QMouseEvent *e) {
    if (!collapsed() && e->button() == Qt::LeftButton && e->position().y() < 51 && windowHandle())
        windowHandle()->startSystemMove();
}
void Printer::wheelEvent(QWheelEvent *e) {
    if (printed() && motion != Sweep && motion != Drop && e->position().y() >= paperStart.y() &&
        maxScroll > 0) {
        scroll = qBound(0, scroll - e->angleDelta().y() / 3, maxScroll);
        refreshPaper();
        e->accept();
    } else
        QWidget::wheelEvent(e);
}
bool Printer::eventFilter(QObject *o, QEvent *e) {
    if (o == entry) {
        if (e->type() == QEvent::InputMethod)
            composing = !static_cast<QInputMethodEvent *>(e)->preeditString().isEmpty();
        if (e->type() == QEvent::KeyPress) {
            auto *k = static_cast<QKeyEvent *>(e);
            if (!composing && (k->key() == Qt::Key_Enter || k->key() == Qt::Key_Return) &&
                k->modifiers().testFlag(Qt::ControlModifier)) {
                print();
                return true;
            }
        }
    } else if (o == keys.value("cutter") || o == rail) {
        if (o != rail && e->type() == QEvent::EnabledChange)
            rail->setEnabled(keys["cutter"]->isEnabled());
        if (e->type() == QEvent::MouseButtonPress &&
            static_cast<QMouseEvent *>(e)->button() == Qt::LeftButton && printed() &&
            (motion == Idle || motion == Return)) {
            const auto *mouse = static_cast<QMouseEvent *>(e);
            startX = mouse->globalPosition().x();
            dragging = true;
            moved = false;
            frame.stop();
            motion = Idle;
            from = o == rail ? qBound(0., mouse->position().x() - 21, qreal(travel)) : 0.;
            cutterAt(from);
            keys["cutter"]->setCursor(Qt::ClosedHandCursor);
            rail->setCursor(Qt::ClosedHandCursor);
            keys["cutter"]->setDown(true);
            return true;
        }
        const bool release = e->type() == QEvent::MouseButtonRelease &&
                             static_cast<QMouseEvent *>(e)->button() == Qt::LeftButton;
        if (dragging && (e->type() == QEvent::MouseMove || release)) {
            const qreal delta = static_cast<QMouseEvent *>(e)->globalPosition().x() - startX;
            if (qAbs(delta) > 5)
                moved = true;
            cutterAt(qBound(0., from + delta, qreal(travel)));
            if (release || (moved && cutX >= travel - 3))
                releaseCutter(false);
            return true;
        }
        if (dragging && (e->type() == QEvent::UngrabMouse || e->type() == QEvent::Hide))
            releaseCutter(true);
    }
    return QWidget::eventFilter(o, e);
}
void Printer::releaseCutter(bool cancel) {
    dragging = false;
    keys["cutter"]->setDown(false);
    keys["cutter"]->setCursor(Qt::OpenHandCursor);
    rail->setCursor(Qt::OpenHandCursor);
    if (cancel || (moved && cutX < .9 * travel))
        start(Return, 350);
    else
        cut();
}
void Printer::cut() {
    if (!printed() || (motion != Idle && motion != Return))
        return;
    for (const auto key : {"cutter", "cutNow", "edit", "void", "minus", "power"})
        keys[key]->setEnabled(false);
    printerCue("cutter");
    // Two animation frames between the latch sound and the blade's first movement.
    sweepDelay = qRound(2000. / screen()->refreshRate());
    start(Sweep, sweepDelay + qMax(65, qRound(300. * (1. - cutX / travel))) + 25);
}
void Printer::cutterAt(qreal x) {
    if (cutX == x)
        return;
    auto b = keys["cutter"];
    b->offset = x - qRound(x);
    b->move(b->x() + qRound(x) - qRound(cutX), b->y());
    b->update();
    cutX = x;
}
void Printer::start(Motion m, int ms) {
    frame.stop();
    motion = m;
    from = cutX;
    frame.setDuration(ms);
    frame.start();
    if (m == RetractEdit || m == RetractVoid)
        layoutMachine();
}
void Printer::finishMotion() {
    const Motion end = motion;
    motion = Idle;
    if (end == Sweep) {
        printerCue("tear");
        start(Drop, 520);
    } else if (end == Drop) {
        cutterAt(0);
        dispatch("cut", {{"pos", point(mapToGlobal(paperStart + QPoint(-10, 14)))}});
    } else if (end == RetractEdit || end == RetractVoid) {
        cutterAt(0);
        dispatch(end == RetractEdit ? "edit" : "void");
    } else {
        keys["cutter"]->setEnabled(printed());
        keys["cutNow"]->setEnabled(printed());
    }
}
void Printer::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    if (collapsed()) {
        auto &s = skinAt(skin);
        QLinearGradient g(0, 0, 48, 160);
        g.setColorAt(0, s.top);
        g.setColorAt(1, s.bottom);
        bool right = model.state.value("dockSide") == "right";
        p.setPen(QPen(s.bottom.darker(125), 1));
        p.setBrush(g);
        p.drawRoundedRect(QRectF(right ? 3 : -12, 3, 57, 154), 13, 13);
        p.drawLine(11, 42, 37, 42);
        return;
    }
    if (skin == Naiwa && laugh.state() == QAbstractAnimation::Running) {
        p.save();
        p.translate(12, 10);
        drawDevice(p, skin, w, bodyColor(cachedBody, skinAt(skin).top),
                   QString("No.%1").arg(cachedNumber, 3, 10, QLatin1Char('0')), laugh.currentValue().toInt());
        p.restore();
    } else
        p.drawPixmap(0, 0, housing);

    if (paper.isNull())
        return;
    double h = paper.deviceIndependentSize().height(), pw = paper.deviceIndependentSize().width();
    const int ms = frame.currentTime();
    p.translate(paperStart);
    const int lip = skin >= Radio ? 5 : std::array{5, 7, 4, 10}[skin];
    qreal lift = 0;
    if (motion == Feed || motion == RetractEdit || motion == RetractVoid) {
        const bool feeding = motion == Feed;
        const double u = feeding ? ease(ms / 920., .2, .7, .15, 1) : ease(ms / 240., .42, 0, 1, 1);
        // Each lip covers a different part of the original 12 px travel.
        p.setClipRect(QRectF(-12, -lip, pw + 36, h + Paper::shadowDepth + lip));
        lift = feeding ? 12 * (1 - u) : 25 * u;
        p.translate(0, -lift);
        if (feeding) {
            const double edge = (h + 8 + 12) * u;
            const double shadow = qMax(0., edge - h) * (Paper::shadowDepth - 20) / 20.;
            p.setClipRect(QRectF(-12 * u, 0, pw + 36 * u, edge + shadow), Qt::IntersectClip);
        } else {
            p.setOpacity(1 - u);
            p.setClipRect(QRectF(-12, 0, pw + 36, (h + Paper::shadowDepth) * (1 - u)), Qt::IntersectClip);
        }
    } else if (motion == Drop) {
        struct Pose {
            int ms;
            double y, angle;
        };
        constexpr Pose poses[] = {{0, 0, 0}, {125, 5, .7}, {390, 39, -.6}, {500, 44, 0}};
        const auto *a = poses + (ms < 125 ? 0 : ms < 390 ? 1 : 2);
        const auto &b = a[1];
        const double t = ease(double(ms - a->ms) / (b.ms - a->ms), .38, .04, .52, 1);
        p.translate(pw * .5, a->y + (b.y - a->y) * t);
        p.rotate(a->angle + (b.angle - a->angle) * t);
        p.translate(-pw * .5, 0);
    }
    p.drawPixmap(-12, 0, paperShadow);
    if (motion == Drop)
        p.setClipPath(Paper::tornTop(skin, {pw, h}), Qt::IntersectClip);
    p.drawPixmap(0, 0, paper);
    if (lift > 0) {
        // The rail's shadow stays at the slot as the stock moves through it.
        QLinearGradient shade(0, lift - lip, 0, lift);
        shade.setColorAt(0, QColor(24, 20, 16, 92));
        shade.setColorAt(1, Qt::transparent);
        p.fillRect(QRectF(0, qMax(0., lift - lip), pw, qMin(lift, qreal(lip))), shade);
    }
}
