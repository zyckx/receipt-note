#include "printer.h"
#include "dialogs.h"
#include "ui.h"
#include "skinart.h"
#include "choice.h"
#include "hotkey.h"
#include "themes.h"
#include <QCheckBox>
#include <QDialog>
#include <QGridLayout>
#include <QLabel>
#include <QLayout>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QScreen>
#include <QToolButton>
#include <QWindow>
#include <QDateTime>
#include <algorithm>

namespace {
class Toggle : public QCheckBox {
  public:
    Toggle(QColor accent, QColor ink) : accent(accent), ink(ink) {
        setFixedSize(44, 26);
        setCursor(Qt::PointingHandCursor);
    }
    bool hitButton(const QPoint &pos) const override { return rect().contains(pos); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool on = isChecked();
        QColor track = on ? accent : ink;
        track.setAlpha(on ? (underMouse() ? 222 : 255) : (underMouse() ? 24 : 9));
        auto line = ink;
        line.setAlpha(166);
        p.setPen(on ? QPen(Qt::NoPen) : QPen(line, 1.2));
        p.setBrush(track);
        p.drawRoundedRect(QRectF(2, 3, 40, 20), 10, 10);
        const bool mixed = checkState() == Qt::PartiallyChecked;
        const qreal r = underMouse() || isDown() ? 7 : 6;
        const qreal x = mixed ? 22 : on ? 32 : 12;
        p.setPen(Qt::NoPen);
        p.setBrush(on ? (accent.lightness() > 150 ? QColor("#242424") : QColor(Qt::white)) : line);
        p.drawEllipse(QPointF(x, 13), r, r);
        if (mixed) {
            p.setPen(QPen(accent, 1.6));
            p.drawLine(19, 13, 25, 13);
        }
        if (hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange)) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(ink, 1.2));
            p.drawRoundedRect(QRectF(.7, 1, 42.6, 24), 12, 12);
        }
    }

  private:
    QColor accent, ink;
};

class Panel : public QDialog {
  public:
    Panel(Printer *owner, const QString &mode, int id)
        : QDialog(owner, Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint) {
        setObjectName(mode + "-panel");
        setProperty("mode", mode);
        setProperty("id", id);
        if (mode.endsWith("-settings"))
            setWindowFlag(Qt::WindowStaysOnTopHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_DeleteOnClose);
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(ChoiceStyle::side, ChoiceStyle::head, ChoiceStyle::side, ChoiceStyle::foot);
        auto *shell = new QFrame(this);
        shell->setObjectName("shell");
        layout->addWidget(shell);
        auto *inner = new QVBoxLayout(shell);
        inner->setContentsMargins(13, 10, 13, 13);
        auto *titleBar = new QHBoxLayout;
        auto *title = new QLabel;
        title->setObjectName("title");
        auto *close = new QToolButton;
        close->setObjectName("close");
        close->setFixedSize(32, 28);
        connect(close, &QToolButton::clicked, this, &QDialog::reject);
        titleBar->addWidget(title);
        titleBar->addStretch();
        titleBar->addWidget(close);
        inner->addLayout(titleBar);
        auto *scroll = new QScrollArea;
        scroll->setObjectName("content");
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        inner->addWidget(scroll);
        styleScrollMenu(scroll->verticalScrollBar());
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        ChoiceStyle(property("skin").toInt()).drawPopup(p, rect());
    }
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton && e->position().y() < 48 && windowHandle())
            windowHandle()->startSystemMove();
    }
};

QIcon thumbnail(int skin) {
    static QIcon preview[skinCount];
    if (!preview[skin].isNull())
        return preview[skin];
    QPixmap image = machine(skin, 334, 1, 1);
    QPainter p(&image);
    const auto &a = art[skin];
    const QStringList icons = {"settings", "list", "archive", "stack", "print", "minus", "power"};
    for (int i = 0; i < icons.size(); ++i)
        drawKey(p, a.cap(i, 334), skin, i, icons[i], {}, false, false);
    drawCutter(p, a.map(a.blade), skin, false);
    const auto left = a.entry(334).topLeft() + QPoint(0, 10);
    p.setPen(QPen(skinAt(skin).text, 5));
    for (int i = 0; i < 3; i++)
        p.drawLine(left + QPoint(0, 21 * i), left + QPoint(std::array{78, 148, 104}[i], 21 * i));
    p.end();
    preview[skin] = QIcon(image.scaled(150, 116, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    return preview[skin];
}
} // namespace

void Printer::panel(QString mode, int id) {
    const bool global = mode == "settings", archive = mode == "archive";
    if (auto *prev = panels.value(mode).data()) {
        if (global || archive) {
            prev->show();
            prev->raise();
            prev->activateWindow();
            return;
        }
        bool same = prev->property("id").toInt() == id;
        prev->close();
        if (same)
            return;
    }
    auto *p = new Panel(this, mode, id);
    panels[mode] = p;
    connect(p, &QDialog::finished, this, [this, p, mode] {
        if (panels.value(mode) == p)
            panels.remove(mode);
        if (mode == "settings")
            stopSoundPreview();
        cue("close");
    });
    auto *owner = global || archive ? this : notes.windowFor(id);
    QRect anchor = owner ? owner->geometry() : geometry();
    auto area = (owner ? owner : static_cast<QWidget *>(this))->screen()->availableGeometry();
    p->setFixedSize(global    ? 406
                    : archive ? 366
                              : 347,
                    qMin(area.height() - 12, global    ? 800
                                             : archive ? 510
                                                       : 430));
    populate(p);
    int px = anchor.left() - p->width() - 9;
    if (px < area.left())
        px = anchor.right() + 10;
    p->move(qBound(area.left(), px, qMax(area.left(), area.right() - p->width() + 1)),
            qBound(area.top(), anchor.top(), area.bottom() + 1 - p->height()));
    p->show();
    p->raise();
    p->activateWindow();
    cue("open");
}
void Printer::refreshPanels() {
    const auto open = panels;
    for (auto panel : open) {
        if (!panel)
            continue;
        int id = panel->property("id").toInt();
        auto mode = panel->property("mode").toString();
        if ((mode == "note-settings" && (!notes.windowFor(id) || model.note(id)["archived"].toBool())) ||
            (mode == "stack-settings" && model.stack().isEmpty()))
            panel->close();
        else
            populate(panel);
    }
}
void Printer::populate(QWidget *window) {
    const auto mode = window->property("mode").toString();
    int id = window->property("id").toInt();
    const bool global = mode == "settings", arch = mode == "archive", batch = mode == "stack-settings";
    const auto &s = skinAt(skin);
    QString title = label(global ? "设置" : arch ? "收纳夹" : batch ? "批量设置" : "小票设置");
    window->setWindowTitle(title);
    window->setProperty("skin", skin);
    auto *heading = window->findChild<QLabel *>("title");
    heading->setText(title);
    heading->setFont(face(16, QFont::DemiBold));
    auto close = window->findChild<QToolButton *>("close");
    close->setIcon(symbol("close", s.ink));
    close->setAccessibleName(label("关闭"));
    close->setToolTip(label("关闭"));
    const QString line = skin == 3 ? "#554f48" : skin == 1 ? "#d9c9af" : "#d2d0cc";
    const QString field = skin == 3 ? "#44403b" : skin == 1 ? "#fffaf1" : "#ffffff";
    const QString accent = skin == 0 ? "#d64c09" : s.accent.name();
    window->setFont(face(13));
    window->setStyleSheet(
        QString("QFrame#shell {background:transparent;border:none;}"
                "QLabel,QCheckBox,QFrame#body,QScrollArea,QScrollArea>QWidget>QWidget "
                "{background:transparent;color:%2;}"
                "QToolButton,QComboBox,QPushButton {background:%4;color:%2;border-radius:6px;border:1px "
                "solid %3;padding:4px 7px;}"
                "QToolButton#close {background:transparent;border:0;padding:3px;}"
                "QPushButton:hover,QToolButton:hover,QComboBox:hover,QPushButton:focus,QToolButton:focus "
                "{border:1px solid %5;}"
                "QPushButton:pressed,QToolButton:pressed{background:%1;}"
                "QToolButton:checked {border:2px solid %5;padding:3px 6px;}"
                "QToolButton#close:hover {background:%3;}"
                "QPushButton:disabled{color:#989793;} QFrame#card{background:%4;border-radius:7px;border:1px "
                "solid %3;}"
                "QPushButton#danger {color:%6;}"
                "QScrollBar:vertical{background:transparent;width:6px;margin:0;}QScrollBar::handle:vertical{"
                "background:%3;border-radius:3px;min-height:22px;}"
                "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}")
            .arg(s.panel.name(), s.ink.name(), line, field, accent, skin == 3 ? "#ffa078" : "#ac3326"));
    auto *scroll = window->findChild<QScrollArea *>("content");
    int offset = scroll->verticalScrollBar()->value();
    if (auto *old = scroll->takeWidget()) {
        old->hide();
        old->deleteLater();
    }
    auto *content = new QFrame;
    content->setObjectName("body");
    auto *list = new QVBoxLayout(content);
    list->setSpacing(6);
    list->setContentsMargins(2, 5, 5, 3);
    auto push = [&](QHBoxLayout *box, QString name, auto fn) {
        auto *button = new QPushButton(label(name));
        button->setAutoDefault(false);
        button->setCursor(Qt::PointingHandCursor);
        box->addWidget(button);
        connect(button, &QPushButton::clicked, this, fn);
        return button;
    };
    if (arch) {
        QList<QJsonObject> entries;
        for (const auto &v : model.state.value("notes").toArray())
            if (v.toObject()["archived"].toBool())
                entries << v.toObject();
        std::sort(entries.begin(), entries.end(),
                  [](const auto &a, const auto &b) { return a["id"].toInt() > b["id"].toInt(); });
        QHBoxLayout *bar = new QHBoxLayout;
        list->addLayout(bar);
        push(bar, "一键收纳", [this] { dispatch("collect"); })->setEnabled(!model.desktop().isEmpty());
        push(bar, "一键取出", [this] { dispatch("restoreAll"); })->setEnabled(!entries.isEmpty());
        auto *del = push(bar, "一键删除", [this, window] {
            if (confirmDelete(window, skin, label("是否永久删除收纳夹里的所有小票？")))
                dispatch("deleteArchived");
        });
        del->setObjectName("danger");
        del->setEnabled(!entries.isEmpty());
        if (entries.isEmpty()) {
            auto *empty = new QLabel(label("还没有收纳的小票。"));
            empty->setAlignment(Qt::AlignCenter);
            empty->setMinimumHeight(140);
            list->addWidget(empty);
        }
        for (const auto &n : entries) {
            int number = n.value("id").toInt();
            QFrame *card = new QFrame;
            card->setObjectName("card");
            auto *box = new QVBoxLayout(card);
            QString stamp = QDateTime::fromString(n.value("created").toString(), Qt::ISODate)
                                .toLocalTime()
                                .toString("yyyy-MM-dd HH:mm");
            auto *meta = new QLabel(QString("No.%1      %2").arg(number, 3, 10, QChar('0')).arg(stamp));
            meta->setFont(face(12, QFont::Normal, "Consolas"));
            box->addWidget(meta);
            auto *text = new QLabel(Model::toText(n["lines"].toArray()));
            text->setTextFormat(Qt::PlainText);
            text->setTextInteractionFlags(Qt::TextSelectableByMouse);
            styleTextMenu(text, skin);
            text->setWordWrap(true);
            text->setMinimumWidth(0);
            text->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Minimum);
            box->addWidget(text);
            auto *actions = new QHBoxLayout;
            box->addLayout(actions);
            actions->addStretch();
            push(actions, "取出", [this, number] { dispatch("restore", {{"id", number}}); });
            push(actions, "删除", [this, number, window] {
                if (confirmDelete(window, skin, label("是否永久删除这张小票？")))
                    dispatch("delete", {{"id", number}, {"archived", true}});
            })->setObjectName("danger");
            list->addWidget(card);
        }
    } else {
        auto settings = model.settings();
        if (global) {
            auto *grid = new QGridLayout;
            grid->setSpacing(4);
            list->addLayout(grid);
            for (int i = 0; i < skinCount; ++i) {
                auto *btn = new QToolButton;
                btn->setObjectName("skin-" + QString::number(i));
                btn->setCheckable(true);
                btn->setChecked(skin == i);
                btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
                btn->setIcon(thumbnail(i));
                btn->setIconSize({46, 34});
                btn->setText(label(skinAt(i).name));
                btn->setAccessibleName(btn->text());
                btn->setFont(face(11, QFont::Medium));
                btn->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
                btn->setFixedHeight(58);
                btn->setStyleSheet("padding:0;");
                btn->setCursor(Qt::PointingHandCursor);
                grid->addWidget(btn, i / 3, i % 3);
                connect(btn, &QToolButton::clicked, this,
                        [this, i] { dispatch("setting", {{"key", "skin"}, {"value", i}}); });
            }
        }
        auto members = model.stack();
        QJsonObject item = global ? settings : batch ? members.last().toObject() : model.note(id);
        if (global && !model.pending().isEmpty()) {
            auto p = model.pending();
            for (auto it = p.begin(); it != p.end(); ++it)
                if (item.contains(it.key()))
                    item[it.key()] = it.value();
        }
        auto option = [&](QString key, QString name, QStringList values = {}, QStringList names = {}) {
            auto *row = new QHBoxLayout;
            row->setContentsMargins(3, 0, 1, 0);
            list->addLayout(row);
            auto *desc = new QLabel(label(name));
            desc->setMinimumHeight(30);
            row->addWidget(desc);
            row->addStretch();
            bool mixed = false, originalMixed = false;
            if (batch) {
                auto originals = model.state.value("stackOriginal").toObject();
                auto original = [&](auto n) {
                    return originals.value(QString::number(n["id"].toInt())).toObject().value(key);
                };
                for (auto value : members) {
                    auto entry = value.toObject();
                    mixed |= entry[key] != item[key];
                    originalMixed |= original(item) != original(entry);
                }
            }
            auto commit = [this, window, global, batch, id, key](QJsonValue v, bool restore = false) {
                dispatch(global  ? "setting"
                         : batch ? "stackSetting"
                                 : "noteSetting",
                         {{"id", id}, {"key", key}, {"value", v}, {"restoreOriginal", restore}});
                if (key == "deleteEffect")
                    notes.previewDeletion(window);
                if (key == "printerSound")
                    printerCue("printerPreview");
            };
            if (values.isEmpty()) {
                if (originalMixed && !mixed)
                    push(row, "混合", [commit] { commit({}, true); });
                auto *flag = new Toggle(QColor(accent), s.ink);
                flag->setObjectName(key);
                flag->setAccessibleName(label(name));
                flag->setCheckState(mixed                      ? Qt::PartiallyChecked
                                    : item.value(key).toBool() ? Qt::Checked
                                                               : Qt::Unchecked);
                connect(flag, &QCheckBox::clicked, this, [commit](bool value) { commit(value); });
                row->addWidget(flag);
                desc->setBuddy(flag);
            } else {
                if (key == "printerSound") {
                    auto *play = push(row, "试听", [this] { printerCue("printerPreview"); });
                    play->setObjectName("previewSound");
                    play->setIcon(symbol("play", s.ink));
                    play->setIconSize({14, 14});
                    play->setFixedHeight(29);
                    play->setEnabled(settings.value("sound").toBool());
                }
                auto *combo = new Choice(skin);
                combo->setObjectName(key);
                combo->setAccessibleName(label(name));
                combo->setFixedWidth(global ? 174 : 158);
                if (mixed || originalMixed)
                    combo->addItem(label("混合"), QString());
                for (int i = 0; i < values.size(); ++i)
                    combo->addItem(label(names.at(i)), values.at(i));
                combo->setCurrentIndex(mixed ? 0 : combo->findData(item.value(key).toString()));
                combo->setToolTip(combo->currentText());
                if (key == "hotkey") {
                    auto *shortcut = findChild<Hotkey *>();
                    auto *notice = new QLabel;
                    notice->setObjectName("hotkeyConflict");
                    notice->setAlignment(Qt::AlignRight);
                    notice->setStyleSheet(skin == 3 ? "color:#ffa078;" : "color:#ac3326;");
                    list->addWidget(notice);
                    auto conflict = [notice](const QString &value) {
                        notice->setText(label("%1 已占用").arg(value));
                        notice->show();
                    };
                    const int saved = combo->currentIndex();
                    notice->hide();
                    if (shortcut && !shortcut->active() && !combo->currentData().toString().isEmpty())
                        conflict(combo->currentData().toString());
                    connect(combo, &QComboBox::activated, this, [=](int index) {
                        const auto value = combo->itemData(index).toString();
                        if (shortcut && !shortcut->bind(value)) {
                            combo->setCurrentIndex(saved);
                            conflict(value);
                            return;
                        }
                        commit(value);
                    });
                } else {
                    connect(combo, &QComboBox::activated, this, [commit, combo, originalMixed](int index) {
                        auto value = combo->itemData(index).toString();
                        if (!value.isEmpty() || originalMixed)
                            commit(value, value.isEmpty());
                    });
                }
                row->addWidget(combo);
                desc->setBuddy(combo);
            }
        };
        if (global) {
            option("language", "语言", {"zh-CN", "zh-TW", "en", "ja"},
                   {"简体中文", "繁體中文", "English", "日本語"});
            auto shortcuts = recallKeys;
            shortcuts.last() = "关闭";
            option("hotkey", "呼出快捷键", recallKeys, shortcuts);
            option("body", "机身颜色", {"original", "snow", "black", "mint", "pink", "lavender", "yellow"},
                   {"原色", "雪白", "黑色", "薄荷绿", "粉色", "薰衣草", "奶油黄"});
            option("sound", "声音");
            QStringList sounds{"热敏走纸", "柔和胶辊", "精密伺服", "针式点阵", "磁带走带", "像素脉冲", "重型棘轮", "机械打字", "捧腹大笑"};
            sounds.prepend(label("跟随皮肤") + " · " + label(sounds.at(skin)));
            option("printerSound", "打印与切纸", QStringList{"auto"} + Model::printerSounds, sounds);
            option("deleteEffect", "删除动画", {"shred", "crumple", "plane", "stardust", "nailong"},
                   {"碎纸机", "揉纸入桶", "纸飞机", "星尘消散", "奶龙吃票"});
        }
        auto widthName = [this](QString size) {
            return QString("%1    %2 px").arg(size.toUpper()).arg(Paper::width(skin, size));
        };
        option("size", "小票宽度", {"s", "m", "l"}, {widthName("s"), widthName("m"), widthName("l")});
        QStringList papers, paperNames;
        for (const auto &theme : Paper::themes) {
            papers << theme.id;
            paperNames << theme.name;
        }
        option("paper", "纸张", papers, paperNames);
        option("font", "字体", {"mono", "type", "clean"}, {"热敏打印体", "打字机体", "极简体"});
        option("textSize", "正文字号", {"small", "standard", "large"}, {"小", "标准", "大"});
        option("decoration", "顶部装饰", {"none", "tape", "flower", "round-sticker"},
               {"无", "胶带", "花朵", "圆贴"});
        const QStringList values{"original", "black", "red",      "sage",  "grey",
                                 "pink",     "blue",  "lavender", "yellow"};
        const QStringList names{"原色", "黑色", "红色",   "鼠尾草绿", "灰色",
                                "粉色", "蓝色", "薰衣草", "奶油黄"};
        auto has = [&](const QString &d) {
            if (!batch)
                return item.value("decoration") == d;
            for (auto v : members)
                if (v.toObject().value("decoration") == d)
                    return true;
            return false;
        };
        if (has("tape"))
            option("tape", "胶带颜色", values, names);
        if (has("flower") || has("round-sticker"))
            option("flower", "贴纸颜色", values, names);
        option("date", "显示日期时间");
        option("barcode", "显示条形码");
        option("alwaysOnTop", "始终置顶");
    }
    list->addStretch();
    scroll->setWidget(content);
    scroll->verticalScrollBar()->setValue(offset);
}
