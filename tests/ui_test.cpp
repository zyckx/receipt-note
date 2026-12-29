#include "dialogs.h"
#include "printer.h"
#include "skinart.h"
#include "themes.h"
#include "ui.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QSignalSpy>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>
#include <QWheelEvent>
#include <QWindow>
#include <array>
#include <climits>
#include <cstdio>

#define CHECK(...)                                                                                           \
    do {                                                                                                     \
        if (!(__VA_ARGS__)) {                                                                                \
            std::fprintf(stderr, "ui_test:%d: %s\n", __LINE__, #__VA_ARGS__);                                \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)
#define WAIT(...) CHECK(QTest::qWaitFor([&] { return (__VA_ARGS__); }, 6000))

static QWidget *visibleWindow(const QString &name) {
    for (auto *w : QApplication::topLevelWidgets())
        if (w->isVisible() && w->objectName() == name)
            return w;
    return nullptr;
}

static QAbstractButton *button(QWidget *owner, const QString &name) {
    if (owner)
        for (auto *candidate : owner->findChildren<QAbstractButton *>(name))
            if (candidate->isVisible())
                return candidate;
    return nullptr;
}

static bool click(QWidget *owner, const QString &name) {
    auto *target = button(owner, name);
    if (!target || !target->isEnabled())
        return false;
    QTest::mouseClick(target, Qt::LeftButton);
    return true;
}

static int checkLocales(Model &model, const QString &file, const QDir &screens) {
    CHECK(model.apply("memo", {{"text", "Archive sample"}}));
    CHECK(model.apply("archive", {{"id", 1}}));
    Printer printer(model, file);
    printer.openPrinter();
    auto *entry = printer.findChild<QPlainTextEdit *>("entry");
    auto *tray = printer.findChild<QMenu *>("trayMenu");
    CHECK(entry && tray);
    const auto caption = [](QAction *a) { return a->text().section('\t', 0, 0).remove('&'); };
    const auto action = [](QMenu *menu, const QString &id) -> QAction * {
        for (auto *a : menu->actions())
            if (a->objectName() == id)
                return a;
        return nullptr;
    };
    // Inspect the real menu while exec() is running. Never trigger clipboard actions.
    auto context = [&](QWidget *target, bool select, auto inspect) {
        target->window()->activateWindow();
        CHECK(QTest::qWaitForWindowActive(target->window()));
        int result = 1;
        QObject scope;
        QTimer::singleShot(170, &scope, [&] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu)
                return;
            result = inspect(menu);
            if (select && !result)
                menu->setActiveAction(action(menu, "select-all"));
            QTest::keyClick(menu, select && !result ? Qt::Key_Return : Qt::Key_Escape);
        });
        const QPoint point(6, 8);
        QContextMenuEvent event(QContextMenuEvent::Mouse, point, target->mapToGlobal(point));
        QApplication::sendEvent(target, &event);
        CHECK(!QApplication::activePopupWidget());
        return result;
    };
    for (const auto &[code, copy] : std::array<std::pair<QString, QString>, 4>{
             {{"zh-CN", "复制"}, {"zh-TW", "複製"}, {"en", "Copy"}, {"ja", "コピー"}}}) {
        printer.dispatch("setting", {{"key", "language"}, {"value", code}});
        CHECK(model.settings()["language"] == code && label("复制") == copy);
        auto save = [&](QWidget *w, const QString &name) {
            return w->grab().save(screens.filePath(name + "-" + code + ".png"));
        };
        CHECK(!tray->actions().isEmpty() && caption(tray->actions().first()) == label("显示打印机"));
        CHECK(caption(tray->actions().last()) == label("退出"));
        printer.activateWindow();
        CHECK(QTest::qWaitForWindowActive(&printer));
        tray->popup(printer.mapToGlobal(QPoint(18, 18)));
        QTest::qWait(170);
        CHECK(tray->isVisible() && save(tray, "tray"));
        QTest::keyClick(tray, Qt::Key_Escape);
        WAIT(!QApplication::activePopupWidget());
        entry->setFocus();
        entry->setPlainText("Receipt");
        entry->moveCursor(QTextCursor::End);
        entry->insertPlainText(" Note");
        auto inspect = [&](QMenu *menu) {
            const bool selected = entry->textCursor().hasSelection();
            auto verify = [&](QString id, QString name, bool enabled) {
                auto *a = action(menu, id);
                return a && caption(a) == label(name) && a->isEnabled() == enabled;
            };
            CHECK(verify("edit-copy", "复制", selected) && verify("select-all", "全选", true));
            if (entry->isReadOnly()) {
                for (const auto id : {"edit-cut", "edit-delete", "edit-paste", "edit-undo", "edit-redo"}) {
                    auto *a = action(menu, id);
                    CHECK(!a || !a->isEnabled());
                }
                CHECK(save(menu, "readonly"));
            } else {
                CHECK(verify("edit-undo", "撤销", true) && verify("edit-redo", "重做", false));
                CHECK(verify("edit-cut", "剪切", selected) && verify("edit-delete", "删除", selected));
                CHECK(verify("edit-paste", "粘贴", entry->canPaste()));
                if (selected)
                    CHECK(save(menu, "editor"));
            }
            return 0;
        };
        CHECK(context(entry->viewport(), true, inspect) == 0);
        CHECK(entry->textCursor().selectedText() == "Receipt Note");
        CHECK(context(entry->viewport(), false, inspect) == 0 && entry->toPlainText() == "Receipt Note");
        printer.panel("settings");
        auto *settings = visibleWindow("settings-panel");
        CHECK(settings && settings->windowTitle() == label("设置"));
        QTest::qWait(70);
        if (settings->height() == 800) {
            auto *area = settings->findChild<QScrollArea *>("content");
            CHECK(area && area->verticalScrollBar()->maximum() == 0 && !area->verticalScrollBar()->isVisible());
            auto *last = button(area->widget(), "alwaysOnTop");
            CHECK(last && last->geometry().bottom() < area->viewport()->height());
        }
        CHECK(save(settings, "settings"));
        settings->close();
        printer.panel("archive");
        auto *archive = visibleWindow("archive-panel");
        CHECK(archive && archive->windowTitle() == label("收纳夹"));
        QLabel *text = nullptr;
        for (auto *line : archive->findChildren<QLabel *>())
            if (line->text() == "Archive sample")
                text = line;
        CHECK(text);
        text->setSelection(0, 7);
        CHECK(context(text, false, [&](QMenu *menu) {
            auto *copyAction = action(menu, "edit-copy");
            auto *all = action(menu, "select-all");
            CHECK(copyAction && caption(copyAction) == copy && copyAction->isEnabled());
            CHECK(all && caption(all) == label("全选") && save(menu, "archive-menu"));
            return 0;
        }) == 0);
        const auto question = label("是否永久删除这张小票？");
        bool checked = false;
        QTimer::singleShot(120, archive, [&] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!box)
                return;
            auto *yes = box->button(QMessageBox::Yes), *no = box->button(QMessageBox::No);
            checked = yes && no && box->text() == question && yes->text() == label("删除") &&
                      no->text() == label("取消") && box->defaultButton() == no &&
                      box->escapeButton() == no && save(box, "confirm");
            QTest::keyClick(box, Qt::Key_Escape);
        });
        CHECK(!confirmDelete(archive, model.settings()["skin"].toInt(), question) && checked);
        CHECK(model.note(1)["archived"].toBool());
        archive->close();
        if (code == "ja") {
            CHECK(click(&printer, "print") && entry->isReadOnly());
            entry->selectAll();
            CHECK(context(entry->viewport(), false, inspect) == 0);
        }
    }
    std::puts("Qt locale checks passed.");
    return 0;
}

static int checkScroll(Model &model, const QString &file, const QDir &screens) {
    Printer printer(model, file);
    printer.openPrinter();
    auto *entry = printer.findChild<QPlainTextEdit *>("entry");
    auto *fx = printer.findChild<QVariantAnimation *>("printerMotion");
    CHECK(entry && fx && !entry->verticalScrollBar()->isVisible());

    // Only spontaneous wheel events bubble from a closed combo to the enclosing scroll area.
    auto wheel = [](QWidget *w, QPoint pos, int angle, int pixels = 0, Qt::ScrollPhase phase = Qt::NoScrollPhase) {
        QWheelEvent event(pos, w->mapToGlobal(pos), {0, pixels}, {0, angle}, Qt::NoButton, Qt::NoModifier,
                          phase, false);
        QSpontaneKeyEvent::setSpontaneous(&event);
        qApp->notify(w->windowHandle(), &event);
    };

    // Dispatch through the window: Qt must hit the thumb instead of dragging or opening the slip.
    auto drag = [&](QScrollBar *bar, const QString &name) {
        CHECK(bar && bar->width() == 14 && bar->isEnabled());
        WAIT(bar->isVisible() && bar->maximum() > 0);
        auto *window = bar->window();
        const auto at = window->pos();
        const auto top = bar->mapTo(window, QPoint(7, 9));
        const auto bottom = bar->mapTo(window, QPoint(7, bar->height() - 2));
        bar->setValue(0);
        QTest::mousePress(window->windowHandle(), Qt::LeftButton, Qt::NoModifier, top);
        CHECK(bar->isSliderDown());
        QTest::mouseMove(window->windowHandle(), bottom);
        QTest::qWait(160);
        CHECK(bar->value() == bar->maximum());
        CHECK(window->grab().save(screens.filePath("scroll-" + name + ".png")));
        QTest::mouseRelease(window->windowHandle(), Qt::LeftButton, Qt::NoModifier, bottom);
        CHECK(!bar->isSliderDown() && window->pos() == at);
        QTest::mouseClick(window->windowHandle(), Qt::LeftButton, Qt::NoModifier, top);
        CHECK(bar->value() < bar->maximum());
        bar->setValue(0);
        return 0;
    };

    CHECK(click(&printer, "settings"));
    auto *panel = visibleWindow("settings-panel");
    CHECK(panel);
    panel->setFixedHeight(440);
    auto *area = panel->findChild<QScrollArea *>("content");
    CHECK(area && QTest::qWaitForWindowActive(panel));
    auto *language = area->widget()->findChild<QComboBox *>("language");
    auto *bar = area->verticalScrollBar();
    CHECK(language && bar->objectName() == "fluentScroll");
    WAIT(bar->maximum() > 0);
    area->ensureWidgetVisible(language);
    const auto settings = model.settings();
    const int initial = bar->value();
    QSignalSpy steps(bar, &QScrollBar::valueChanged);
    wheel(panel, language->mapTo(panel, language->rect().center()), -120);
    WAIT(steps.count() >= 2);
    CHECK(bar->value() > initial && model.settings() == settings);
    QTest::qWait(170);
    CHECK(drag(bar, "settings") == 0);
    // Reversing direction while a wheel step is still moving must cancel its old target.
    const QPoint middle = area->viewport()->mapTo(panel, area->viewport()->rect().center());
    wheel(panel, middle, -120);
    WAIT(bar->value() > 0);
    wheel(panel, middle, 120);
    WAIT(bar->value() == 0);
    QTest::qWait(180);
    CHECK(!bar->value() && model.settings() == settings);
    auto *sound = area->widget()->findChild<QComboBox *>("printerSound");
    CHECK(sound);
    area->ensureWidgetVisible(sound);
    sound->setMaxVisibleItems(4);
    sound->showPopup();
    WAIT(sound->view()->isVisible());
    QTest::qWait(160);
    auto *choices = sound->view()->verticalScrollBar();
    CHECK(choices->objectName() == "fluentScroll" && drag(choices, "choices") == 0);
    QTest::keyClick(sound->view(), Qt::Key_Escape);
    CHECK(model.settings() == settings);
    auto *paper = area->widget()->findChild<QComboBox *>("paper");
    CHECK(paper);
    QTest::qWait(170);
    area->ensureWidgetVisible(paper);
    paper->showPopup();
    auto *popup = paper->view()->window();
    WAIT(popup->isVisible());
    auto *view = paper->view()->viewport();
    auto swipe = [&](int pixels, Qt::ScrollPhase phase) {
        wheel(popup, view->mapTo(popup, view->rect().center()), 0, pixels, phase);
    };
    auto *first = button(popup, "paper-group-0"), *second = button(popup, "paper-group-1");
    CHECK(first && second);
    swipe(-2, Qt::ScrollBegin);
    CHECK(first->isChecked());
    swipe(-100, Qt::ScrollUpdate);
    swipe(-100, Qt::ScrollMomentum);
    swipe(-1, Qt::ScrollEnd);
    CHECK(second->isChecked());
    QTest::keyClick(paper->view(), Qt::Key_Escape);
    CHECK(model.settings() == settings);
    panel->close();

    QStringList rows;
    for (int i = 1; i <= 72; ++i)
        rows << QString("□ 任务%1").arg(i);
    const auto text = rows.join('\n');
    entry->setPlainText(text);
    CHECK(entry->verticalScrollBar()->objectName() == "fluentScroll");
    CHECK(drag(entry->verticalScrollBar(), "entry") == 0);
    CHECK(entry->toPlainText() == text && click(&printer, "print"));
    auto *pendingBar = printer.findChild<QScrollBar *>("paperScroll");
    CHECK(pendingBar && !pendingBar->isVisible());
    fx->setCurrentTime(fx->duration());
    CHECK(drag(pendingBar, "printed") == 0);
    wheel(&printer, pendingBar->geometry().center() - QPoint(40, 0), 0, -23);
    CHECK(pendingBar->value() == 23);
    printer.dispatch("collapse", {{"value", true}, {"side", "left"}});
    CHECK(!pendingBar->isVisible());
    printer.recall();
    CHECK(pendingBar->isVisible() && pendingBar->value() == 23);
    CHECK(model.pending()["text"] == text && click(&printer, "cutNow"));
    CHECK(!pendingBar->isVisible());
    fx->setCurrentTime(fx->duration());
    fx->setCurrentTime(fx->duration());
    auto *note = visibleWindow("note-1");
    CHECK(note && model.pending().isEmpty());
    WAIT(!entry->verticalScrollBar()->isVisible());
    auto *slip = note->findChild<QScrollBar *>("noteScroll");
    CHECK(drag(slip, "note") == 0);
    QTest::mouseMove(note->windowHandle(), {65, 90});
    wheel(note, {65, 90}, 0, -20);
    CHECK(slip->value() == 20);
    QTest::qWait(190);
    const auto thin = slip->grab().toImage();
    CHECK(note->grab().save(screens.filePath("scroll-thin.png")));
    QTest::mouseMove(note->windowHandle(), slip->geometry().center());
    QTest::qWait(180);
    CHECK(slip->grab().toImage() != thin && note->grab().save(screens.filePath("scroll-hover.png")));
    QTest::mouseMove(note->windowHandle(), {65, 90});
    QTest::qWait(1100);
    CHECK(slip->grab().toImage() != thin && note->grab().save(screens.filePath("scroll-idle.png")));
    QTest::keyClick(note, Qt::Key_End);
    CHECK(slip->value() == slip->maximum());
    auto ticket = model.note(1);
    ticket["skin"] = settings["skin"];
    ticket["language"] = settings["language"];
    QList<QRect> checks;
    Paper::render(ticket, 1, note->devicePixelRatioF(), &checks, slip->value(), nullptr,
                  note->height() - 30 - Paper::shadowDepth);
    CHECK(checks.size() == rows.size() && checks.last().isValid());
    QTest::mouseClick(note->windowHandle(), Qt::LeftButton, Qt::NoModifier, checks.last().center() + QPoint(10, 30));
    const auto lines = model.note(1)["lines"].toArray();
    CHECK(lines.last().toObject()["check"] == true && lines.first().toObject()["check"] == false);
    printer.dispatch("noteSetting", {{"id", 1}, {"key", "paper"}, {"value", "orbit"}});
    CHECK(model.note(1)["paper"] == "orbit" && drag(slip, "dark") == 0);

    for (int i = 2; i <= 24; ++i)
        CHECK(model.apply("memo", {{"text", QString("便签 %1").arg(i)}}));
    printer.dispatch("stackAll");
    auto *deck = visibleWindow("stack");
    CHECK(deck);
    auto *stack = deck->findChild<QScrollBar *>("stackScroll");
    CHECK(drag(stack, "stack") == 0);
    QTest::keyClick(deck, Qt::Key_PageDown);
    CHECK(stack->value() > 0);
    QTest::keyClick(deck, Qt::Key_Home);
    CHECK(stack->value() == 0);
    CHECK(model.stack().size() == 24 && !visibleWindow("pulled-1"));
    QTest::mouseClick(deck, Qt::LeftButton, Qt::NoModifier, {145, 65});
    auto *pulled = visibleWindow("pulled-1");
    CHECK(pulled);
    WAIT(pulled->findChild<QScrollBar *>("noteScroll") &&
         pulled->findChild<QScrollBar *>("noteScroll")->isVisible());
    CHECK(drag(pulled->findChild<QScrollBar *>("noteScroll"), "pulled") == 0);
    QTest::mouseClick(pulled, Qt::RightButton, Qt::NoModifier, {55, 80});
    CHECK(click(pulled, "trash"));
    WAIT(model.note(1).isEmpty() && model.stack().size() == 23);
    printer.dispatch("archiveStack");
    printer.panel("archive");
    auto *archive = visibleWindow("archive-panel");
    CHECK(archive && drag(archive->findChild<QScrollArea *>("content")->verticalScrollBar(), "archive") == 0);
    CHECK(model.desktop().isEmpty() && model.note(24)["archived"] == true);
    std::puts("Qt scroll checks passed.");
    return 0;
}

static int checkChoices(Model &model, const QString &file) {
    const QDir out(QCoreApplication::applicationDirPath() + "/../choice-release/shots");
    CHECK(out.mkpath("."));
    Printer printer(model, file);
    printer.openPrinter();
    CHECK(click(&printer, "settings"));
    auto *panel = visibleWindow("settings-panel");
    CHECK(panel);
    const QRect area = panel->screen()->availableGeometry();
    panel->move(area.center() - panel->rect().center());
    QJsonArray records;
    // populate() replaces the scroll area's contents on each commit.
    auto field = [&](QString key = "paper") {
        auto *body = panel->findChild<QScrollArea *>("content")->widget();
        return body->findChild<QComboBox *>(key);
    };
    auto open = [&](QComboBox *box) {
        CHECK(box && box->isVisible());
        box->window()->activateWindow();
        CHECK(QTest::qWaitForWindowActive(box->window()));
        box->setFocus(Qt::TabFocusReason);
        QTest::mouseClick(box, Qt::LeftButton);
        QTest::qWait(200);
        CHECK(box->view()->isVisible() && QApplication::activePopupWidget() == box->view()->window());
        CHECK(box->view()->currentIndex().row() == box->currentIndex());
        return 0;
    };
    auto pick = [&](const QString &value, const QString &key = "paper") {
        auto *box = field(key);
        CHECK(open(box) == 0);
        auto *view = box->view();
        const auto target = view->model()->index(box->findData(value), 0);
        CHECK(target.isValid());
        if (key == "paper" && view->visualRect(target).isEmpty()) {
            const int offset = box->itemData(0).toString().isEmpty() ? 1 : 0;
            const int group = (target.row() - offset) / Paper::perGroup;
            CHECK(click(view->window(), QString("paper-group-%1").arg(group)));
        }
        if (key != "paper")
            view->scrollTo(target);
        const auto rect = view->visualRect(target);
        CHECK(!rect.isEmpty() && view->viewport()->rect().contains(rect.center()));
        if (value.isEmpty() && key == "paper")
            CHECK(view->window()->grab().save(out.filePath("paper-mixed.png")));
        const auto point = rect.center();
        QMouseEvent move(QEvent::MouseMove, point, view->viewport()->mapToGlobal(point), Qt::NoButton,
                         Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(view->viewport(), &move);
        CHECK(view->currentIndex() == target);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        WAIT(!QApplication::activePopupWidget() && field(key)->currentData().toString() == value);
        return 0;
    };
    for (int skin = 0; skin < skinCount; ++skin) {
        if (skin)
            CHECK(click(panel, QString("skin-%1").arg(skin)));
        QTest::qWait(100);
        CHECK(model.settings()["skin"] == skin && field() && field()->currentData() == "white");
        CHECK(field("printerSound") && field("printerSound")->count() == skinCount + 1);
        CHECK(field("printerSound")->currentData() == "auto" && model.printerSound() == skin);
        auto save = [&](QWidget *window, QString name) {
            return window->grab().save(out.filePath(name + QString("-%1.png").arg(skin)));
        };
        CHECK(save(panel, "closed"));
        auto *box = field();
        CHECK(open(box) == 0);
        auto *popup = QApplication::activePopupWidget();
        const QPoint pos = panel->mapFromGlobal(popup->mapToGlobal(QPoint()));
        const QPoint buttonPos = box->mapTo(panel, QPoint());
        records.append(QJsonObject{{"skin", skin},
                                   {"dpr", panel->devicePixelRatioF()},
                                   {"panelW", panel->width()},
                                   {"panelH", panel->height()},
                                   {"x", pos.x()},
                                   {"y", pos.y()},
                                   {"width", popup->width()},
                                   {"height", popup->height()},
                                   {"boxX", buttonPos.x()},
                                   {"boxY", buttonPos.y()}});
        CHECK(save(panel, "panel") && save(popup, "popup"));
        const int right = panel->mapFromGlobal(area.topRight()).x() + 1;
        const int expectedX = qMin(buttonPos.x() - 8, right + 8 - popup->width());
        CHECK(qAbs(pos.x() - expectedX) <= 1);
        CHECK(qAbs(pos.y() + 6 - buttonPos.y() - box->height() - 4) <= 1 ||
              qAbs(pos.y() + popup->height() - 10 - buttonPos.y() + 4) <= 1);
        if (skin == 0) {
            CHECK(box->count() == std::size(Paper::themes));
            auto *view = box->view();
            const auto largePreview = [&] {
                return popup->grab(QRect(popup->width() - 208, 24, 180, popup->height() - 48)).toImage();
            };
            const auto originalPreview = largePreview();
            for (int group = 0; group < std::size(Paper::groups); ++group) {
                const auto name = QString("paper-group-%1").arg(group);
                CHECK(click(popup, name) && button(popup, name)->isChecked());
                CHECK(QApplication::activePopupWidget() == popup && model.settings()["paper"] == "white");
                const int start = group * Paper::perGroup;
                for (int row = start; row < start + Paper::perGroup; ++row) {
                    CHECK(box->itemData(row).toString() == Paper::themes[row].id);
                    const auto index = view->model()->index(row, 0);
                    WAIT(view->viewport()->rect().contains(view->visualRect(index)));
                }
                CHECK(popup->grab().save(out.filePath(name + ".png")));
                if (group > 0 && popup->width() > 506)
                    CHECK(largePreview() != originalPreview);
            }
            QTest::keyClick(view, Qt::Key_PageUp);
            CHECK(view->currentIndex().row() == box->findData("orbit"));
            QTest::keyClick(view, Qt::Key_PageDown);
            CHECK(view->currentIndex().row() == box->findData("terminal"));
            QTest::keyClick(view, Qt::Key_Escape);
            WAIT(!QApplication::activePopupWidget());
            CHECK(model.settings()["paper"] == "white" && open(box) == 0);
        }
        QTest::keyClick(box->view(), Qt::Key_Down);
        CHECK(box->view()->currentIndex().row() == 1);
        QTest::keyClick(box->view(), Qt::Key_Escape);
        WAIT(!QApplication::activePopupWidget());
        CHECK(model.settings()["paper"] == "white" && field()->currentText() == "白色");
        CHECK(open(field()) == 0);
        QTest::keyClick(field()->view(), Qt::Key_Down);
        QTest::keyClick(field()->view(), Qt::Key_Return);
        WAIT(!QApplication::activePopupWidget() && model.settings()["paper"] == "ivory");
        CHECK(field()->currentText() == "复古白");
        CHECK(pick("white") == 0 && model.settings()["paper"] == "white");
        if (skin == 0) {
            CHECK(pick("film") == 0 && model.settings()["paper"] == "film");
            CHECK(open(field()) == 0);
            auto *view = field()->view();
            auto *dark = button(view->window(), "paper-group-9");
            CHECK(dark && dark->isChecked());
            CHECK(view->viewport()->rect().contains(view->visualRect(view->currentIndex())));
            QTest::keyClick(view, Qt::Key_PageUp);
            QTest::keyClick(view, Qt::Key_Return);
            WAIT(!QApplication::activePopupWidget() && model.settings()["paper"] == "orbit");
            CHECK(pick("white") == 0);
            for (const auto name :
                 {"language", "hotkey", "body", "deleteEffect", "size", "font", "textSize", "decoration", "flower"}) {
                auto *combo = field(name);
                CHECK(open(combo) == 0 && save(combo->view()->window(), name));
                QTest::keyClick(combo->view(), Qt::Key_Escape);
                WAIT(!QApplication::activePopupWidget());
            }
            CHECK(field("deleteEffect")->currentData() == "shred" && !visibleWindow("deletePreview"));
            CHECK(pick("Ctrl+Alt+M", "hotkey") == 0 && model.settings()["hotkey"] == "Ctrl+Alt+M");
            CHECK(pick("", "hotkey") == 0 && model.settings()["hotkey"] == "");
            CHECK(pick("Ctrl+Alt+N", "hotkey") == 0);
            printer.dispatch("setting", {{"key", "decoration"}, {"value", "tape"}});
            CHECK(open(field("tape")) == 0 && save(field("tape")->view()->window(), "tape"));
            QTest::keyClick(field("tape")->view(), Qt::Key_Escape);
            WAIT(!QApplication::activePopupWidget());
            printer.dispatch("setting", {{"key", "decoration"}, {"value", "round-sticker"}});
        }

        bool menuSaved = false;
        auto *entry = printer.findChild<QPlainTextEdit *>("entry");
        entry->setPlainText("清单");
        QTimer::singleShot(200, &printer, [&] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (menu) {
                menu->setActiveAction(menu->actions().at(4));
                menuSaved = save(menu, "list");
                QTest::keyClick(menu, skin == 3 ? Qt::Key_Return : Qt::Key_Escape);
            }
        });
        CHECK(click(&printer, "list") && menuSaved && !QApplication::activePopupWidget());
        CHECK(entry->toPlainText() == (skin == 3 ? "★ 清单" : "清单"));
        entry->clear();
    }
    QFile geometry(out.filePath("geometry.json"));
    CHECK(geometry.open(QIODevice::WriteOnly) && geometry.write(QJsonDocument(records).toJson()) > 0);

    CHECK(click(panel, "skin-3"));
    WAIT(model.settings()["skin"] == 3);
    panel->move(panel->x(), area.bottom() + 1 - panel->height());
    auto *sticker = field("flower");
    CHECK(sticker);
    panel->findChild<QScrollArea *>("content")->ensureWidgetVisible(sticker);
    CHECK(open(sticker) == 0);
    auto *view = sticker->view();
    CHECK(view->mapToGlobal(view->rect().bottomLeft()).y() < sticker->mapToGlobal(QPoint()).y());
    CHECK(area.contains(view->mapToGlobal(QPoint())));
    QTest::keyClick(view, Qt::Key_Escape);
    WAIT(!QApplication::activePopupWidget());

    for (int i = 0; i < 2; ++i) {
        CHECK(model.apply("print", {{"text", "纸张试样"}}));
        printer.dispatch("cut");
    }
    auto *entry = printer.findChild<QPlainTextEdit *>("entry");
    entry->setPlainText("保留草稿");
    printer.dispatch("startEdit", {{"id", 2}});
    entry->setPlainText("尚未重印");
    const auto before = model.state;
    CHECK(visibleWindow("note-1") && model.pending()["sourceId"] == 2);
    // Let the pending edit finish activating the printer before switching back to settings.
    CHECK(QTest::qWaitForWindowActive(&printer));
    panel->activateWindow();
    CHECK(QTest::qWaitForWindowActive(panel));
    CHECK(!click(panel, "previewSound") && click(panel, "sound"));
    QTest::qWait(100);
    CHECK(model.settings()["sound"].toBool() && click(panel, "previewSound"));
    CHECK(panel->grab().save(out.filePath("sound-settings.png")));
    CHECK(open(field("printerSound")) == 0);
    CHECK(QApplication::activePopupWidget()->grab().save(out.filePath("printer-sounds.png")));
    QTest::keyClick(field("printerSound")->view(), Qt::Key_Escape);
    CHECK(pick("laugh", "printerSound") == 0 && model.printerSound() == Naiwa);
    CHECK(pick("typewriter", "printerSound") == 0 && model.printerSound() == Typewriter);
    CHECK(click(panel, "skin-4") && model.printerSound() == Typewriter);
    QTest::qWait(100);
    const auto fixed = model.state;
    CHECK(click(panel, "previewSound") && click(panel, "previewSound"));
    CHECK(model.state == fixed && entry->toPlainText() == "尚未重印");
    CHECK(pick("auto", "printerSound") == 0 && model.printerSound() == Radio);
    CHECK(click(panel, "sound") && !click(panel, "previewSound"));
    CHECK(click(panel, "skin-3") && model.state == before);
    QTest::qWait(100);
    QList<QImage> previews;
    for (const QString effect : {"crumple", "plane", "stardust", "nailong", "shred"}) {
        CHECK(pick(effect, "deleteEffect") == 0 && model.settings()["deleteEffect"] == effect);
        auto *preview = visibleWindow("deletePreview");
        CHECK(preview && preview->parentWidget() == panel &&
              preview->windowFlags().testFlag(Qt::WindowTransparentForInput) &&
              preview->windowFlags().testFlag(Qt::WindowDoesNotAcceptFocus));
        for (auto *w : QApplication::topLevelWidgets())
            CHECK(w == preview || !w->isVisible() || w->objectName() != "deletePreview");
        const auto initial = preview->grab().toImage();
        QPointer<QVariantAnimation> fx = preview->findChild<QVariantAnimation *>("paperMotion");
        WAIT(fx && fx->state() == QAbstractAnimation::Running);
        fx->setCurrentTime(fx->duration() / 2);
        const auto frame = preview->grab().toImage();
        CHECK(frame != initial && !previews.contains(frame) &&
              frame.save(out.filePath(effect + "-preview.png")));
        previews.append(frame);
    }
    WAIT(!visibleWindow("deletePreview"));
    CHECK(pick("shred", "deleteEffect") == 0 && visibleWindow("deletePreview"));
    panel->close();
    WAIT(!visibleWindow("deletePreview"));
    Model saved;
    CHECK(model.state == before && saved.load(file) && saved.state == before);
    CHECK(visibleWindow("note-1") && entry->toPlainText() == "尚未重印");
    printer.dispatch("void");
    CHECK(entry->toPlainText() == "保留草稿");

    auto openSettings = [&](QString windowName, QString panelName) {
        auto *source = visibleWindow(windowName);
        CHECK(source && QTest::qWaitForWindowExposed(source));
        QTest::mouseClick(source, Qt::RightButton, Qt::NoModifier, {35, 60});
        CHECK(click(source, "settings"));
        panel = visibleWindow(panelName);
        CHECK(panel && QTest::qWaitForWindowExposed(panel));
        return 0;
    };
    CHECK(openSettings("note-1", "note-settings-panel") == 0);
    CHECK(pick("sakura") == 0 && model.note(1)["paper"] == "sakura" && model.note(2)["paper"] == "white");
    CHECK(pick("mint") == 0);
    CHECK(model.note(1)["paper"] == "mint" && model.note(2)["paper"] == "white");
    panel->close();
    printer.dispatch("stackAll");
    CHECK(openSettings("stack", "stack-settings-panel") == 0);
    CHECK(field() && field()->currentText() == "混合");
    CHECK(pick("ivory") == 0 && model.note(1)["paper"] == "ivory" && model.note(2)["paper"] == "ivory");
    CHECK(pick("aurora") == 0 && model.note(1)["paper"] == "aurora" && model.note(2)["paper"] == "aurora");
    CHECK(pick(QString()) == 0 && field()->currentText() == "混合");
    CHECK(model.note(1)["paper"] == "mint" && model.note(2)["paper"] == "white");
    panel->close();
    std::puts("Qt choice checks passed.");
    return 0;
}

static int checkPaper(QJsonObject ticket, const QDir &screens) {
    CHECK(!ticket.contains("skin") && !ticket.value("date").toBool() && ticket.value("barcode").toBool());
    QList<QRect> checks;
    int range = 0;
    for (int skin = 0; skin < skinCount; ++skin) {
        ticket["skin"] = skin;
        int width = 0;
        for (const QString size : {"s", "m", "l"}) {
            ticket["size"] = size;
            const auto paper = Paper::render(ticket, 1, 1.5, &checks, 0, &range);
            const QRect bounds(QPoint(), paper.deviceIndependentSize().toSize());
            CHECK(!paper.isNull() && bounds.width() > width && range == 0);
            CHECK(checks.size() == 4 && !checks[0].isValid() && !checks[3].isValid());
            CHECK(bounds.contains(checks[1]) && bounds.contains(checks[2]));
            CHECK(checks[1].bottom() < checks[2].top());
            if (size == "s") {
                const auto image = paper.toImage();
                for (int y : {2, image.height() - 3}) {
                    int teeth = 0;
                    bool inside = false;
                    for (int x = 0; x < image.width(); ++x) {
                        const bool opaque = qAlpha(image.pixel(x, y)) >= 128;
                        teeth += opaque && !inside;
                        inside = opaque;
                    }
                    CHECK(teeth == std::array{36, 29, 30, 28}[paperSkin(skin)]);
                }
            }
            width = bounds.width();
        }
    }
    ticket["skin"] = 3;
    ticket["size"] = "s";
    auto themed = ticket;
    themed["skin"] = 0;
    QSet<size_t> renders;
    QSet<QPoint> firstChecks;
    QSet<int> heights;
    for (int i = 0; i < std::size(Paper::themes); ++i) {
        themed["paper"] = Paper::themes[i].id;
        const auto image = Paper::render(themed, 1, 1.5, &checks).toImage();
        CHECK(!image.isNull() && image.save(screens.filePath(QString("theme-%1.png").arg(i))));
        const QRect bounds(QPoint(), image.deviceIndependentSize().toSize());
        CHECK(checks.size() == 4 && !checks[0].isValid() && !checks[3].isValid());
        CHECK(bounds.contains(checks[1]) && bounds.contains(checks[2]) && checks[1].bottom() < checks[2].top());
        firstChecks.insert(checks[1].topLeft());
        heights.insert(bounds.height());
        renders.insert(qHashBits(image.constBits(), image.sizeInBytes()));
        CHECK(renders.size() == i + 1);
    }
    CHECK(firstChecks.size() >= 5 && heights.size() >= 3);
    for (const auto id : {"berry", "sorbet", "terminal"}) {
        themed["paper"] = id;
        auto items = ticket.value("lines").toArray();
        themed["lines"] = items;
        auto before = Paper::render(themed, 1, 1.5, &checks).toImage();
        const auto where = checks;
        auto second = items[2].toObject();
        second["check"] = true;
        items[2] = second;
        themed["lines"] = items;
        const auto after = Paper::render(themed, 1, 1.5, &checks).toImage();
        CHECK(where == checks && before.size() == after.size());
        const int band = before.height() / 4;
        const int y = themed["paper"] == "berry" ? before.height() - band : 0;
        CHECK(before.copy(0, y, before.width(), band) != after.copy(0, y, after.width(), band));
    }
    const auto plain = Paper::render(ticket, 1, 1);
    ticket["date"] = true;
    const auto dated = Paper::render(ticket, 1, 1);
    CHECK(dated.toImage() != plain.toImage() && dated.save(screens.filePath("ticket-dated.png")));
    ticket["barcode"] = false;
    const auto noBarcode = Paper::render(ticket, 1, 1).toImage();
    CHECK(!noBarcode.isNull() && noBarcode != dated.toImage());
    ticket["paper"] = "mint";
    CHECK(Paper::render(ticket, 1, 1).toImage() != noBarcode);
    QList<QImage> fonts;
    for (const QString font : {"mono", "type", "clean"}) {
        ticket["font"] = font;
        const auto image = Paper::render(ticket, 1, 1).toImage();
        CHECK(!image.isNull() && !fonts.contains(image));
        fonts.append(image);
    }

    QJsonArray lines;
    for (int i = 1; i <= 40; ++i)
        lines.append(
            QJsonObject{{"text", QString("清单第 %1 项").arg(i)}, {"shape", "square"}, {"check", i != 40}});
    ticket["lines"] = lines;
    ticket["paper"] = "blueprint";
    const int limit = dated.height();
    const auto top = Paper::render(ticket, 1, 1, &checks, 0, &range, limit);
    CHECK(range > 0 && checks.size() == lines.size() && top.rect().contains(checks.first()));
    CHECK(!top.rect().intersects(checks.last()));
    const auto bottom = Paper::render(ticket, 1, 1, &checks, range, nullptr, limit);
    CHECK(bottom.size() == top.size() && bottom.toImage() != top.toImage() && checks.size() == lines.size());
    CHECK(!bottom.rect().intersects(checks.first()) && bottom.rect().contains(checks.last()));
    CHECK(bottom.save(screens.filePath("ticket-bottom.png")));
    Paper::ScrollCache cache;
    QList<QRect> cached;
    Paper::render(ticket, 1, 1, &cached, 0, nullptr, limit, &cache);
    const auto key = cache.key;
    Paper::render(ticket, 1, 1, &cached, 16, nullptr, limit, &cache);
    CHECK(key && key == cache.key);
    Paper::render(ticket, 1, 1, &cached, range, nullptr, limit, &cache);
    CHECK(cached == checks);

    themed["skin"] = 1;
    themed["textSize"] = "large";
    themed["date"] = true;
    themed["barcode"] = false;
    for (int i = 2; i < std::size(Paper::themes); i += Paper::perGroup) {
        themed["paper"] = Paper::themes[i].id;
        themed["lines"] = QJsonArray{QJsonObject{{"text", "取快递"}}};
        const auto single = Paper::render(themed, 1, 1, &checks);
        CHECK(!single.isNull() && checks.size() == 1 && !checks.first().isValid());
        themed["lines"] = QJsonArray{
            QJsonObject{{"text", "整理上周拍摄的全部照片并挑选几张打印出来寄给家人"}, {"check", false}},
            QJsonObject{{"text", "买邮票"}, {"check", true}, {"shape", "circle"}}};
        const auto wrapped = Paper::render(themed, 1, 1, &checks);
        CHECK(wrapped.height() > single.height() && checks.size() == 2);
        CHECK(wrapped.rect().contains(checks[0]) && wrapped.rect().contains(checks[1]));
        CHECK(checks[1].top() - checks[0].bottom() > checks[0].height());
        CHECK(wrapped.save(screens.filePath(QString("wrapped-%1.png").arg(Paper::themes[i].id))));
        themed["lines"] = lines;
        const auto end = Paper::render(themed, 1, 1, &checks, INT_MAX, &range, limit);
        CHECK(range > 0 && checks.size() == lines.size() && end.rect().contains(checks.last()));
        CHECK(!end.rect().intersects(checks.first()));
    }
    return 0;
}

// The real event loop also includes the first layout and the window handoff.
static int timeMotion(Model &model, const QString &file, const QString &sample) {
    Printer p(model, file);
    p.openPrinter();
    QTest::qWait(100);
    QElapsedTimer clock;
    int ticks = 0;
    auto *fx = p.findChild<QVariantAnimation *>("printerMotion");
    QSignalSpy end(fx, &QAbstractAnimation::finished);
    QObject::connect(fx, &QVariantAnimation::valueChanged, &p, [&] { ++ticks; });
    QObject::connect(fx, &QVariantAnimation::stateChanged, &p, [&](QAbstractAnimation::State now) {
        if (now)
            ticks = 0;
        std::printf("  %d ms %s @ %lld (%d ticks)\n", fx->duration(), now ? "start" : "end", clock.elapsed(),
                    ticks);
    });
    std::printf("refresh %.2f Hz, DPR %.2f\n", p.screen()->refreshRate(), p.devicePixelRatioF());
    for (int skin = 0; skin < skinCount; ++skin) {
        p.dispatch("setting", {{"key", "skin"}, {"value", skin}});
        p.findChild<QPlainTextEdit *>("entry")->setPlainText(sample);
        QTest::qWait(50);
        clock.start();
        CHECK(click(&p, "print"));
        std::printf("skin %d, print dispatch %lld\n", skin, clock.elapsed());
        CHECK(end.wait(2500));
        clock.restart();
        CHECK(click(&p, "cutter") && end.wait(1500) && end.wait(1500));
        auto *note = visibleWindow("note-1");
        CHECK(note);
        std::printf("  note visible @ %lld\n", clock.elapsed());
        QTest::mouseClick(note, Qt::RightButton, Qt::NoModifier, {35, 60});
        QSignalSpy shredded(note->findChild<QVariantAnimation *>("paperMotion"),
                            &QAbstractAnimation::finished);
        clock.restart();
        CHECK(click(note, "trash") && shredded.wait(1500) && model.desktop().isEmpty());
        std::printf("  shred complete @ %lld\n", clock.elapsed());
    }
    return 0;
}

// Seek the actual window animations without racing a disk write against the next frame.
static int checkMotion(Model &model, const QString &file, const QString &sample, bool record) {
    const QDir out(QCoreApplication::applicationDirPath() + "/../motion/qt");
    auto save = [&](QWidget *window, const QString &part, int i) {
        return !record ||
               (out.mkpath(part) &&
                window->grab().save(out.filePath(part + QString("/%1.png").arg(i, 3, 10, QChar('0')))));
    };
    auto render = [&](QWidget *window, QVariantAnimation *animation, const QString &part, int ms,
                      int lead = 0) {
        CHECK(animation->duration() == ms + lead);
        if (record)
            for (int i = 0; i <= qCeil(ms * .06); ++i) {
                animation->setCurrentTime(lead + qMin(ms - 1, qRound(i * 1000. / 60)));
                CHECK(save(window, part, i));
            }
        return 0;
    };
    auto finish = [](QVariantAnimation *fx) {
        fx->resume();
        fx->setCurrentTime(fx->duration());
    };
    Printer p(model, file);
    p.openPrinter();
    QTest::qWait(50);
    auto *fx = p.findChild<QVariantAnimation *>("printerMotion");
    auto *blade = button(&p, "cutter");
    CHECK(fx && blade);
    const auto origin = blade->pos();
    const int travel = p.width() - 2 * (origin.x() + blade->width() / 2);
    const int lead = qRound(2000. / p.screen()->refreshRate());
    auto drag = [&](qreal distance) {
        const QPointF global = p.mapToGlobal(origin + blade->rect().center()) + QPointF(distance, 0);
        QMouseEvent e(QEvent::MouseMove, blade->mapFromGlobal(global), global, Qt::NoButton, Qt::LeftButton,
                      Qt::NoModifier);
        QApplication::sendEvent(blade, &e);
    };
    p.dispatch("print", {{"text", sample}});
    fx->pause();
    const QRect lip(p.width() / 2 - 4, art[0].paperTop() - 4, 8, 3);
    const auto slot = p.grab(lip).toImage();
    fx->setCurrentTime(17);
    CHECK(p.grab(lip).toImage() != slot);
    CHECK(render(&p, fx, "feed", 930) == 0);
    fx->setCurrentTime(929);
    CHECK(p.grab(lip).toImage() == slot);
    CHECK(!blade->isEnabled() && !click(&p, "cutNow"));
    finish(fx);
    CHECK(blade->isEnabled());
    QTest::mousePress(blade, Qt::LeftButton);
    for (int i = 0; i <= 12; ++i) {
        drag(100. * i / 12);
        CHECK(save(&p, "drag", i));
    }
    QTest::mouseRelease(blade, Qt::LeftButton);
    fx->pause();
    CHECK(render(&p, fx, "spring", 350) == 0);
    fx->setCurrentTime(238);
    CHECK(blade->x() == origin.x() - 3);
    fx->setCurrentTime(292);
    CHECK(blade->x() == origin.x() + 2);
    fx->setCurrentTime(340);
    CHECK(blade->pos() == origin);
    finish(fx);
    QTest::mousePress(blade, Qt::LeftButton);
    drag(.89 * travel);
    QTest::mouseRelease(blade, Qt::LeftButton);
    CHECK(fx->duration() == 350 && blade->isEnabled());
    QTest::mousePress(blade, Qt::LeftButton);
    CHECK(blade->pos() == origin);
    QEvent lost(QEvent::UngrabMouse);
    QApplication::sendEvent(blade, &lost);
    QTest::mouseRelease(blade, Qt::LeftButton);
    CHECK(fx->duration() == 350 && blade->isEnabled());
    fx->setCurrentTime(350);

    CHECK(click(&p, "cutter"));
    fx->pause();
    fx->setCurrentTime(lead);
    CHECK(!blade->isEnabled() && blade->pos() == origin);
    CHECK(render(&p, fx, "sweep", 325, lead) == 0);
    fx->setCurrentTime(lead + 300);
    CHECK(blade->x() == origin.x() + travel && model.desktop().isEmpty());
    finish(fx);
    fx->pause();
    CHECK(render(&p, fx, "drop", 520) == 0);
    fx->setCurrentTime(519);
    CHECK(model.desktop().isEmpty() && blade->pos() == origin);
    const auto landing =
        p.mapToGlobal(QPoint((p.width() - Paper::width(0, "s")) / 2, art[0].paperTop() + 44));
    finish(fx);
    auto *note = visibleWindow("note-1");
    CHECK(note && model.desktop().size() == 1 && note->mapToGlobal(QPoint(10, 30)) == landing);
    p.findChild<QPlainTextEdit *>("entry")->clearFocus();
    CHECK(!record || p.grab().save(out.filePath("after.png")));
    CHECK(!record || note->grab().save(out.filePath("note.png")));
    QTest::mouseClick(note, Qt::RightButton, Qt::NoModifier, {35, 60});
    CHECK(click(note, "trash"));
    auto *paper = note->findChild<QVariantAnimation *>("paperMotion");
    CHECK(paper && paper->state() == QAbstractAnimation::Running);
    paper->pause();
    CHECK(render(note, paper, "shred", 540) == 0);
    paper->setCurrentTime(270);
    QList<QImage> midpoints{note->grab().toImage()};
    paper->setCurrentTime(350);
    const QImage pieces = note->grab().toImage();
    int edgeAlpha = 0, middleAlpha = 0;
    for (int x = 0; x < pieces.width(); ++x) {
        edgeAlpha = qMax(edgeAlpha, qAlpha(pieces.pixel(x, pieces.height() - 1)));
        middleAlpha = qMax(middleAlpha, qAlpha(pieces.pixel(x, pieces.height() / 2)));
    }
    CHECK(edgeAlpha < 12 && middleAlpha > 80);
    paper->setCurrentTime(539);
    CHECK(!model.note(1).isEmpty());
    finish(paper);
    CHECK(model.desktop().isEmpty() && !visibleWindow("note-1"));

    int crumpleDuration = 0;
    for (const QString effect : {"crumple", "plane", "stardust", "nailong"}) {
        p.dispatch("setting", {{"key", "deleteEffect"}, {"value", effect}});
        CHECK(model.apply("print", {{"text", sample}}));
        p.dispatch("cut");
        note = visibleWindow("note-1");
        CHECK(note);
        QTest::mouseClick(note, Qt::RightButton, Qt::NoModifier, {35, 60});
        CHECK(click(note, "trash") && !note->isEnabled());
        paper = note->findChild<QVariantAnimation *>("paperMotion");
        CHECK(paper && paper->state() == QAbstractAnimation::Running);
        paper->pause();
        const int duration = paper->duration();
        if (effect == "crumple")
            crumpleDuration = duration;
        CHECK(render(note, paper, effect, duration) == 0);
        paper->setCurrentTime(duration / 2);
        const QImage frame = note->grab().toImage();
        CHECK(!frame.isNull() && !midpoints.contains(frame));
        if (effect == "nailong") {
            CHECK(duration == 2080);
            paper->setCurrentTime(510);
            const auto firstBite = note->grab().toImage();
            CHECK(firstBite != frame);
            paper->setCurrentTime(1530);
            CHECK(note->grab().toImage() != frame && !model.note(1).isEmpty());
            paper->setCurrentTime(duration / 2);
        }
        if (effect == "crumple" || effect == "nailong") {
            p.dispatch("setting", {{"key", "deleteEffect"}, {"value", "shred"}});
            CHECK(note->grab().toImage() == frame);
        }
        midpoints.append(frame);
        paper->setCurrentTime(duration - 1);
        const QImage last = note->grab().toImage();
        CHECK(last != frame && !model.note(1).isEmpty());
        for (int y = 0; y < last.height(); y += 3)
            for (int x = 0; x < last.width(); x += 3)
                CHECK(qAlpha(last.pixel(x, y)) < 12);
        finish(paper);
        CHECK(model.desktop().isEmpty() && !visibleWindow("note-1"));
    }

    p.dispatch("setting", {{"key", "deleteEffect"}, {"value", "shred"}});
    for (int distance : {qCeil(.9 * travel), travel - 3}) {
        p.dispatch("print", {{"text", sample}});
        fx->setCurrentTime(930);
        QTest::mousePress(blade, Qt::LeftButton);
        drag(distance);
        CHECK(blade->isEnabled() == (distance < travel - 3));
        QTest::mouseRelease(blade, Qt::LeftButton);
        CHECK(!blade->isEnabled() && fx->duration() == lead + 65 + 25);
        fx->setCurrentTime(fx->duration());
        fx->setCurrentTime(520);
    }
    auto deleteStack = [&](int duration, int frame, const QString &suffix) {
        CHECK(model.desktop().size() == 2 && click(&p, "stack"));
        auto *stack = visibleWindow("stack");
        CHECK(stack);
        QTest::mouseClick(stack, Qt::LeftButton, Qt::NoModifier, {145, 65});
        const int id = model.stack().first().toObject()["id"].toInt();
        auto *pulled = visibleWindow(QString("pulled-%1").arg(id));
        CHECK(pulled);
        QTest::mouseClick(stack, Qt::RightButton, Qt::NoModifier, {145, 65});
        QTimer::singleShot(20, [] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (box)
                box->button(QMessageBox::Yes)->click();
        });
        CHECK(click(stack, "deleteStack"));
        paper = stack->findChild<QVariantAnimation *>("paperMotion");
        CHECK(paper && paper->duration() == duration && !pulled->isEnabled() && !stack->isEnabled());
        paper->pause();
        const QImage before = pulled->grab().toImage();
        paper->setCurrentTime(frame);
        CHECK(pulled->grab().toImage() != before && save(stack, "stack" + suffix, qRound(frame * .06)) &&
              save(pulled, "pulled" + suffix, qRound(frame * .06)));
        p.dispatch("unstack");
        CHECK(model.stack().size() == 2);
        finish(paper);
        CHECK(model.desktop().isEmpty() && !visibleWindow("stack") && !pulled->isVisible());
        return 0;
    };
    CHECK(deleteStack(540, 350, "") == 0);
    for (const QString effect : {"crumple", "nailong"}) {
        p.dispatch("setting", {{"key", "deleteEffect"}, {"value", effect}});
        for (int i = 0; i < 2; ++i) {
            CHECK(model.apply("print", {{"text", sample}}));
            p.dispatch("cut");
        }
        const auto duration = effect == "crumple" ? crumpleDuration : 2080;
        CHECK(deleteStack(duration, duration / 2, "-" + effect) == 0);
    }
    return 0;
}

static int checkMemos(Model model, const QString &file) {
    Printer printer(model, file);
    printer.openPrinter();
    auto *entry = printer.findChild<QPlainTextEdit *>("entry");
    CHECK(entry);
    entry->setPlainText("未打印的草稿");
    printer.dispatch("collapse", {{"value", true}});
    printer.close();
    CHECK(!printer.isVisible() && model.state["collapsed"].toBool());
    CHECK(printer.createMemo("  ")["ok"] == false && model.state["next"] == 1);
    CHECK(printer.createMemo("周末\n- [ ] 买咖啡豆\n- [x] 取快递")["id"] == 1);
    CHECK(!printer.isVisible() && visibleWindow("note-1") && model.pending().isEmpty());
    CHECK(model.note(1)["lines"].toArray().at(2).toObject()["check"] == true);
    const auto firstPos = visibleWindow("note-1")->pos();
    CHECK(!model.note(1)["pos"].toObject().isEmpty());
    printer.recall();
    CHECK(printer.isVisible() && !model.state["collapsed"].toBool() && entry->isVisible());
    CHECK(entry->toPlainText() == "未打印的草稿");
    printer.dispatch("startEdit", {{"id", 1}});
    entry->setPlainText("编辑中");
    const auto editing = model.pending();
    CHECK(printer.createMemo("临时记录")["id"] == 2);
    CHECK(model.pending() == editing && entry->toPlainText() == "编辑中");
    printer.dispatch("void");
    CHECK(entry->toPlainText() == "未打印的草稿");
    CHECK(visibleWindow("note-1")->pos() == firstPos);
    CHECK(click(&printer, "print"));
    const auto pending = model.pending();
    CHECK(click(&printer, "settings"));
    auto *settings = visibleWindow("settings-panel");
    CHECK(settings && QTest::qWaitForWindowActive(settings));
    auto *picker = settings->findChild<QComboBox *>("paper");
    CHECK(picker);
    QTest::mouseClick(picker, Qt::LeftButton);
    QTest::qWait(160);
    QPointer<QWidget> popup = QApplication::activePopupWidget();
    CHECK(popup);
    CHECK(printer.createMemo("再记一条")["id"] == 3);
    QTest::qWait(30);
    CHECK(popup && popup->isVisible());
    picker->hidePopup();
    settings->close();
    CHECK(model.pending() == pending && pending["text"] == entry->toPlainText());
    Model saved;
    CHECK(saved.load(file) && saved.pending() == pending && saved.desktop().size() == 3);
    CHECK(saved.state["next"] == 4 && saved.note(3) == model.note(3));
    return 0;
}

static int checkDragStack(Model model, const QString &file) {
    const auto origin = QGuiApplication::primaryScreen()->availableGeometry().topLeft();
    for (const auto &at : {QPoint(15, 60), QPoint(285, 60), QPoint(15, 315)}) {
        CHECK(model.apply("print", {{"text", "备忘"}}));
        const auto pos = origin + at;
        CHECK(model.apply("cut", {{"pos", QJsonObject{{"x", pos.x()}, {"y", pos.y()}}}}));
    }
    Printer printer(model, file);
    printer.openPrinter();
    auto *one = visibleWindow("note-1"), *two = visibleWindow("note-2"), *three = visibleWindow("note-3");
    CHECK(one && two && three);
    const QPoint grab(45, 54);
    auto drag = [&](QWidget *source, QPoint over, QPoint release) {
        auto *handle = source->windowHandle();
        QTest::mousePress(handle, Qt::LeftButton, Qt::NoModifier, grab);
        QTest::mouseMove(handle, source->mapFromGlobal(over));
        QTest::mouseMove(handle, source->mapFromGlobal(release));
        QTest::mouseRelease(handle, Qt::LeftButton, Qt::NoModifier, source->mapFromGlobal(release));
    };
    const auto face = two->mapToGlobal(grab);
    const auto edge = two->mapToGlobal(QPoint(7, 54));
    drag(one, face, edge);
    CHECK(model.stack().isEmpty());
    const auto nudge = edge + QPoint(5, 0);
    drag(one, nudge, nudge);
    CHECK(model.stack().isEmpty());
    const auto before = model.state["notes"].toArray();
    drag(one, face, face);
    auto *deck = visibleWindow("stack");
    CHECK(deck && !visibleWindow("note-1") && !visibleWindow("note-2") && three->isVisible());
    CHECK(model.state["stackIds"].toArray() == QJsonArray{2, 1});
    CHECK(model.state["stackPos"] == model.note(2)["pos"] && model.state["notes"].toArray() == before);
    const auto grip = deck->mapToGlobal(QPoint(150, 12));
    drag(three, grip, grip);
    CHECK(model.stack().size() == 2 && three->isVisible());
    const auto layer = deck->mapToGlobal(QPoint(145, 65));
    drag(three, layer, layer);
    CHECK(model.state["stackIds"].toArray() == QJsonArray{2, 1, 3} && !visibleWindow("note-3"));
    CHECK(click(&printer, "stack") && model.stack().isEmpty());
    CHECK(visibleWindow("note-1") && visibleWindow("note-2") && visibleWindow("note-3"));
    auto receiveDuringDrag = [&](QWidget *window, QPoint grip, QPoint to) {
        auto *handle = window->windowHandle();
        QTest::mousePress(handle, Qt::LeftButton, Qt::NoModifier, grip);
        QTest::mouseMove(handle, window->mapFromGlobal(to + grip));
        CHECK(window->pos() == to);
        CHECK(printer.createMemo("拖动时收到的备忘录")["ok"] == true);
        CHECK(window->pos() == to);
        QTest::mouseRelease(handle, Qt::LeftButton, Qt::NoModifier, grip);
        CHECK(window->pos() == to);
        return 0;
    };
    CHECK(receiveDuringDrag(visibleWindow("note-1"), grab, origin + QPoint(562, 90)) == 0);
    CHECK(click(&printer, "stack"));
    CHECK(receiveDuringDrag(visibleWindow("stack"), {145, 12}, origin + QPoint(120, 65)) == 0);
    return 0;
}

static int checkSkinActions(Model model, const QString &file, const QString &sample, const QDir &screens) {
    Printer printer(model, file);
    printer.openPrinter();
    auto *entry = printer.findChild<QPlainTextEdit *>("entry");
    auto *fx = printer.findChild<QVariantAnimation *>("printerMotion");
    auto *laugh = printer.findChild<QVariantAnimation *>("laughMotion");
    CHECK(entry && fx && laugh);
    auto finish = [&] { fx->setCurrentTime(fx->duration()); };
    for (int skin = Radio; skin < skinCount; ++skin) {
        printer.dispatch("setting", {{"key", "skin"}, {"value", skin}});
        const int id = model.state["next"].toInt();
        entry->setPlainText(sample);
        const QRect actor(printer.width() - 123, 10, 121, 209);
        const auto still = printer.grab(actor).toImage();
        if (skin == Naiwa) {
            for (int i = 0; i < 30; ++i) {
                const auto strip = nailongStrip(i);
                CHECK(strip.size() == QSize(1440, 720) && strip.hasAlphaChannel());
            }
            auto *belly = button(&printer, "laughAgain");
            CHECK(belly && !belly->geometry().intersects(entry->geometry()));
            CHECK(click(&printer, "laughAgain") && laugh->duration() == laughAgainMs);
            laugh->setCurrentTime(1820);
            CHECK(printer.grab(actor).toImage() != still);
            CHECK(printer.grab().save(screens.filePath("naiwa-again.png")));
            CHECK(model.pending().isEmpty() && entry->toPlainText() == sample);
        }
        CHECK(click(&printer, "print") && model.pending()["text"] == sample);
        finish();
        if (skin == Naiwa) {
            CHECK(laugh->duration() == laughPrintMs && laugh->state() == QAbstractAnimation::Running);
            CHECK(button(&printer, "cutter")->isEnabled());
            laugh->setCurrentTime(1400);
            CHECK(printer.grab(actor).toImage() != still);
            CHECK(printer.grab().save(screens.filePath("naiwa-laugh.png")));
        }
        CHECK(click(&printer, "cutNow"));
        finish(); // Sweep
        finish(); // Drop
        if (skin == Naiwa) {
            CHECK(laugh->duration() == laughCutMs);
            laugh->setCurrentTime(2180);
            CHECK(printer.grab(actor).toImage() != still);
            CHECK(printer.grab().save(screens.filePath("naiwa-fall.png")));
            laugh->setCurrentTime(laugh->duration());
            CHECK(printer.grab(actor).toImage() == still);
        }
        const auto note = model.note(id);
        CHECK(model.pending().isEmpty() && model.state["next"] == id + 1 && note["id"] == id);
        auto *window = visibleWindow(QString("note-%1").arg(id));
        CHECK(window && Model::toText(note["lines"].toArray()) == sample);

        QTest::mouseClick(window, Qt::RightButton);
        CHECK(click(window, "edit"));
        WAIT(model.pending()["sourceId"] == id && entry->toPlainText() == sample);
        const auto *cancel = button(&printer, "void");
        const auto *print = button(&printer, "print");
        CHECK(cancel && print && !cancel->geometry().intersects(print->geometry()));
        CHECK(printer.grab().save(screens.filePath(QString("editing-%1.png").arg(skin + 1))));
        entry->setPlainText("取消修改");
        CHECK(click(&printer, "void") && model.pending().isEmpty() && model.note(id) == note);
        CHECK(entry->toPlainText().isEmpty() && model.state["next"] == id + 1);
    }
    // Send through the window so Qt resolves the track hit and keeps the drag after the pointer leaves it.
    auto *blade = button(&printer, "cutter");
    auto *handle = printer.windowHandle();
    CHECK(blade && handle);
    for (int skin = 0; skin < skinCount; ++skin) {
        printer.dispatch("setting", {{"key", "skin"}, {"value", skin}});
        printer.dispatch("setting", {{"key", "size"}, {"value", QStringList{"s", "m", "l"}[skin % 3]}});
        const int id = model.state["next"].toInt();
        printer.dispatch("print", {{"text", sample}});
        const auto left = blade->geometry().center();
        const QPoint middle(printer.width() / 2, left.y());
        const QPoint outside = middle + QPoint(30, 28);
        QTest::mouseClick(handle, Qt::LeftButton, Qt::NoModifier, middle);
        CHECK(!blade->isEnabled() && fx->duration() == 930);
        finish();
        QTest::mousePress(handle, Qt::LeftButton, Qt::NoModifier, middle);
        CHECK(blade->isDown() && qAbs(blade->geometry().center().x() - middle.x()) <= 1);
        QTest::mouseMove(handle, outside);
        CHECK(qAbs(blade->geometry().center().x() - outside.x()) <= 1);
        QTest::mouseRelease(handle, Qt::LeftButton, Qt::NoModifier, {printer.width() - left.x() - 6, outside.y()});
        CHECK(!blade->isEnabled());
        finish();
        finish();
        CHECK(model.pending().isEmpty() && model.state["next"] == id + 1 && model.note(id)["id"] == id);
    }
    return 0;
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setEffectEnabled(Qt::UI_AnimateCombo, false);
    app.setStyle("Fusion");
    app.setQuitOnLastWindowClosed(false);
    app.setWindowIcon(QIcon(":/receipt.ico"));
    const auto icon = app.windowIcon();
    for (int size : {16, 20, 24, 32, 40, 48, 64, 128, 256}) {
        CHECK(icon.availableSizes().contains(QSize(size, size)));
        const auto image = icon.pixmap(QSize(size, size), 1.).toImage();
        CHECK(image.size() == QSize(size, size) && qAlpha(image.pixel(0, 0)) == 0);
    }
    QTemporaryDir temp;
    CHECK(temp.isValid());
    const auto file = temp.filePath("data/receipts.json");
    const QDir screens(QCoreApplication::applicationDirPath() + "/screens");
    CHECK(screens.mkpath("."));
    const QString sample = "周六清单\n☑ 整理照片\n○ 买咖啡豆\n16:30 取快递";
    Model model;
    CHECK(model.load(file) && model.settings().value("skin").toInt(-1) == 0);
    CHECK(model.apply("setting", {{"key", "sound"}, {"value", false}}));
    if (app.arguments().contains("--scroll"))
        return checkScroll(model, file, screens);
    const bool locales = app.arguments().contains("--locales");
    if (locales || app.arguments().contains("--choices")) {
        const int result = locales ? checkLocales(model, file, screens) : checkChoices(model, file);
        stopCues();
        return result;
    }
    if (app.arguments().contains("--timing"))
        return timeMotion(model, file, sample);
    Model demo = model;
    CHECK(checkMotion(demo, temp.filePath("motion.json"), sample, app.arguments().contains("--motion")) == 0);
    if (app.arguments().contains("--motion"))
        return 0;
    CHECK(checkDragStack(model, temp.filePath("drag-stack.json")) == 0);
    CHECK(checkMemos(model, temp.filePath("memos.json")) == 0);
    CHECK(checkSkinActions(model, temp.filePath("skins.json"), sample, screens) == 0);
    {
        Printer printer(model, file);
        printer.openPrinter();
        QTest::qWait(100);
        auto *entry = printer.findChild<QPlainTextEdit *>("entry");
        auto *cutter = printer.findChild<QAbstractButton *>("cutter");
        CHECK(printer.isVisible() && entry && cutter && !cutter->isEnabled());
        CHECK(entry->toPlainText().isEmpty() && printer.grab().save(screens.filePath("default.png")));
        entry->setPlainText(sample);
        entry->clearFocus();
        QList<QImage> versions;
        int widths[skinCount]{};
        QList<int> order;
        for (int i = 1; i <= skinCount; ++i)
            order.append(i % skinCount);
        QList<QList<QPoint>> layouts;
        auto checkLayout = [&](int skin) {
            QList<QRect> occupied{entry->geometry()};
            CHECK(printer.rect().contains(entry->geometry()));
            QList<QPoint> positions;
            for (const auto *name :
                 {"settings", "list", "archive", "stack", "print", "minus", "power", "cutter"}) {
                const auto *key = button(&printer, name);
                CHECK(key && !key->size().isEmpty() && printer.rect().contains(key->geometry()));
                for (const auto &other : occupied)
                    CHECK(!other.intersects(key->geometry()));
                occupied.append(key->geometry());
                if (positions.size() < 5)
                    positions.append(key->geometry().center() - entry->geometry().center());
            }
            if (skin >= Radio) {
                CHECK(!layouts.contains(positions));
                layouts.append(positions);
            }
            return 0;
        };
        for (const int skin : order) {
            CHECK(click(&printer, "settings"));
            WAIT(visibleWindow("settings-panel") != nullptr);
            auto *settings = visibleWindow("settings-panel");
            CHECK(settings->parentWidget() == &printer);
            QTest::qWait(60);
            if (skin == 1)
                CHECK(settings->grab().save(screens.filePath("settings.png")));
            CHECK(click(settings, QString("skin-%1").arg(skin)));
            WAIT(model.settings().value("skin").toInt(-1) == skin);
            QTest::qWait(60);
            if (auto *open = visibleWindow("settings-panel"))
                open->close();
            QTest::qWait(40);
            CHECK(entry->toPlainText() == sample && checkLayout(skin) == 0);
            Model saved;
            CHECK(saved.load(file) && saved.settings().value("skin").toInt(-1) == skin);
            auto image = printer.grab().toImage();
            CHECK(!image.isNull() && !versions.contains(image));
            auto last = entry->textCursor();
            last.movePosition(QTextCursor::End);
            CHECK(entry->viewport()->rect().contains(entry->cursorRect(last).center()));
            CHECK(image.save(screens.filePath(QString("skin-%1.png").arg(skin + 1))));
            versions.append(image);
            widths[skin] = printer.width();

            auto *print = button(&printer, "print");
            CHECK(print && print->isEnabled());
            const auto resting = print->grab().toImage();
            QTest::mousePress(print, Qt::LeftButton);
            QTest::qWait(60);
            CHECK(print->isDown() && print->grab().toImage() != resting);
            CHECK(printer.grab().save(screens.filePath(QString("pressed-%1.png").arg(skin + 1))));
            const QPoint outside(-1, print->rect().center().y());
            QTest::mouseMove(print, outside);
            QTest::mouseRelease(print, Qt::LeftButton, Qt::NoModifier, outside);
            CHECK(!print->isDown() && model.pending().isEmpty() && entry->toPlainText() == sample);
        }

        const auto smallSize = printer.size();
        for (const QString size : {"m", "l"}) {
            printer.dispatch("setting", {{"key", "size"}, {"value", size}});
            layouts.clear();
            for (const int skin : order) {
                printer.dispatch("setting", {{"key", "skin"}, {"value", skin}});
                CHECK(model.settings().value("size") == size && model.settings().value("skin") == skin);
                CHECK(printer.width() > widths[skin] && entry->toPlainText() == sample);
                widths[skin] = printer.width();
                CHECK(checkLayout(skin) == 0);
                if (size == "m") {
                    auto clean = printer.grab().toImage();
                    printer.dispatch("setting", {{"key", "body"}, {"value", "mint"}});
                    auto mint = printer.grab().toImage();
                    CHECK(mint != clean && mint.save(screens.filePath(QString("mint-%1.png").arg(skin + 1))));
                    printer.dispatch("setting", {{"key", "body"}, {"value", "original"}});
                } else
                    CHECK(printer.grab().save(screens.filePath(QString("wide-%1.png").arg(skin + 1))));
            }
        }
        printer.dispatch("setting", {{"key", "size"}, {"value", "s"}});
        CHECK(printer.size() == smallSize && model.settings().value("skin") == 0 &&
              model.pending().isEmpty());

        entry->setFocus();
        QTest::keyClick(entry, Qt::Key_Return, Qt::ControlModifier);
        CHECK(entry->isReadOnly() && !cutter->isEnabled());
        CHECK(model.pending().value("text") == sample && model.desktop().isEmpty());
        WAIT(cutter->isEnabled());
        CHECK(printer.grab().save(screens.filePath("printed.png")));
        const auto pending = model.pending();
        CHECK(click(&printer, "settings"));
        WAIT(visibleWindow("settings-panel") != nullptr);
        QTest::qWait(60);
        auto *panel = visibleWindow("settings-panel");
        for (const int skin : order) {
            const auto key = QString("skin-%1").arg(skin);
            CHECK(click(panel, key));
            WAIT(model.settings().value("skin") == skin);
            QTest::qWait(60);
            CHECK(visibleWindow("settings-panel") == panel);
            CHECK(button(panel, key) && button(panel, key)->isChecked());
            CHECK(entry->isReadOnly() && entry->toPlainText() == sample);
            CHECK(model.pending() == pending && model.state.value("next") == 1);
            Model saved;
            CHECK(saved.load(file) && saved.settings()["skin"] == skin && saved.pending() == pending);
            CHECK(cutter->isVisible() && cutter->isEnabled());
            CHECK(printer.grab().save(screens.filePath(QString("paper-%1.png").arg(skin + 1))));
            if (skin == 3)
                CHECK(panel->grab().save(screens.filePath("settings-dark.png")));
        }
        panel->close();
        QTest::qWait(40);
        const QPoint initial = cutter->pos();
        const auto grip = cutter->geometry().center();
        QTest::mousePress(printer.windowHandle(), Qt::LeftButton, Qt::NoModifier, grip);
        QTest::mouseMove(printer.windowHandle(), grip + QPoint(40, 0));
        CHECK(cutter->x() > initial.x() + 30);
        CHECK(printer.grab().save(screens.filePath("sliding.png")));
        QTest::mouseRelease(printer.windowHandle(), Qt::LeftButton, Qt::NoModifier, grip + QPoint(40, 0));
        QTest::qWait(400);
        WAIT(cutter->pos() == initial);
        CHECK(!model.pending().isEmpty() && model.state.value("next") == 1);
        CHECK(click(&printer, "cutter"));
        WAIT(visibleWindow("note-1") != nullptr);
        CHECK(model.pending().isEmpty() && model.state.value("next") == 2 && entry->toPlainText().isEmpty());
        const auto first = model.note(1);
        auto *note = visibleWindow("note-1");
        CHECK(note->grab().save(screens.filePath("note.png")));
        auto ticket = first;
        ticket["language"] = model.settings().value("language");
        CHECK(checkPaper(ticket, screens) == 0);
        ticket["skin"] = model.settings().value("skin");
        QList<QRect> checks;
        Paper::render(ticket, 1, note->devicePixelRatioF(), &checks);
        CHECK(checks.size() == 4);
        for (int line : {1, 2}) {
            const QPoint hit = QPoint(10, 30) + checks.at(line).center();
            CHECK(checks.at(line).isValid() && note->rect().contains(hit));
            const auto checked = [&] {
                return model.note(1).value("lines").toArray().at(line).toObject().value("check");
            };
            const auto original = checked();
            QTest::mouseClick(note, Qt::LeftButton, Qt::NoModifier, hit);
            CHECK(checked() == !original.toBool());
            QTest::mouseClick(note, Qt::LeftButton, Qt::NoModifier, hit);
            CHECK(model.note(1) == first);
        }
        entry->setPlainText("未打印草稿");
        QTest::mouseClick(note, Qt::RightButton);
        CHECK(click(note, "edit"));
        WAIT(model.pending().value("editing").toBool());
        CHECK(!visibleWindow("note-1") && entry->toPlainText() == sample);
        CHECK(printer.grab().save(screens.filePath("editing.png")));
        entry->setPlainText("取消这条修改");
        CHECK(click(&printer, "void"));
        WAIT(visibleWindow("note-1") != nullptr);
        CHECK(model.note(1) == first && entry->toPlainText() == "未打印草稿");
        printer.dispatch("archive", {{"id", 1}});
        WAIT(!visibleWindow("note-1"));
        CHECK(model.desktop().isEmpty() && model.note(1).value("archived").toBool());
        CHECK(click(&printer, "archive"));
        WAIT(visibleWindow("archive-panel") != nullptr);
        auto *archive = visibleWindow("archive-panel");
        QTest::qWait(60);
        CHECK(archive->grab().save(screens.filePath("archive.png")));
        archive->close();
        printer.dispatch("restore", {{"id", 1}});
        WAIT(visibleWindow("note-1") != nullptr);
        entry->setPlainText("第二张票");
        CHECK(click(&printer, "print"));
        WAIT(cutter->isEnabled());
        CHECK(click(&printer, "cutter"));
        WAIT(visibleWindow("note-2") != nullptr);
        CHECK(click(&printer, "stack"));
        WAIT(visibleWindow("stack") != nullptr);
        CHECK(model.stack().size() == 2 && !visibleWindow("note-1") && !visibleWindow("note-2"));
        CHECK(visibleWindow("stack")->grab().save(screens.filePath("stack.png")));
        CHECK(click(&printer, "stack"));
        WAIT(visibleWindow("note-1") && visibleWindow("note-2"));
        CHECK(model.stack().isEmpty() && !visibleWindow("stack"));
        CHECK(click(&printer, "minus"));
        CHECK(model.state.value("collapsed").toBool() && printer.size() == QSize(48, 160));
        CHECK(click(&printer, "dock"));
        CHECK(!model.state.value("collapsed").toBool() && entry->isVisible());
        printer.dispatch("setting", {{"key", "skin"}, {"value", 3}});
        CHECK(click(&printer, "power"));
        CHECK(!printer.isVisible() && visibleWindow("note-1") && visibleWindow("note-2"));
    }

    Model reopened;
    CHECK(reopened.load(file));
    CHECK(reopened.settings().value("skin") == 3 && !reopened.settings().value("sound").toBool());
    CHECK(reopened.desktop().size() == 2 && reopened.state.value("next") == 3);
    CHECK(Model::toText(reopened.note(1).value("lines").toArray()) == sample);
    {
        Printer printer(reopened, file);
        printer.openPrinter();
        QTest::qWait(100);
        CHECK(click(&printer, "settings"));
        WAIT(visibleWindow("settings-panel") != nullptr);
        QTest::qWait(60);
        auto *panel = visibleWindow("settings-panel");
        CHECK(button(panel, "skin-3") && button(panel, "skin-3")->isChecked());
        auto *scroll = panel->findChild<QScrollArea *>("content");
        CHECK(scroll);
        // Settings changes are silent. Open and close the panel only while muted.
        for (bool enabled : {true, false}) {
            auto *sound = button(panel, "sound");
            CHECK(sound && sound->isChecked() != enabled);
            scroll->ensureWidgetVisible(sound);
            CHECK(click(panel, "sound"));
            WAIT(reopened.settings().value("sound") == enabled);
            QTest::qWait(60);
            CHECK(button(panel, "sound") && button(panel, "sound")->isChecked() == enabled);
        }
        panel->close();
        Model saved;
        CHECK(saved.load(file) && saved.settings().value("sound") == false);
    }
    std::puts("Qt UI checks passed.");
    return 0;
}
