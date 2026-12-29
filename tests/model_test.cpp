#include "model.h"
#include "skinart.h"
#include "themes.h"

#include <QFile>
#include <QJsonDocument>
#include <QSet>
#include <QTemporaryDir>
#include <cstdio>

#define CHECK(...)                                                                                           \
    do {                                                                                                     \
        if (!(__VA_ARGS__)) {                                                                                \
            std::fprintf(stderr, "model_test:%d: %s\n", __LINE__, #__VA_ARGS__);                             \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)

int main() {
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.filePath("data/receipts.json");
    Model m;
    CHECK(m.load(path));
    CHECK(m.settings().value("skin") == 0 && m.settings().value("language") == "zh-CN");
    CHECK(m.settings().value("deleteEffect") == "shred");
    CHECK(m.settings().value("printerSound") == "auto" && m.printerSound() == 0);
    CHECK(m.settings()["hotkey"] == "Ctrl+Alt+N");
    CHECK(Model::printerSounds.size() == skinCount);
    CHECK(m.state.value("pending").isNull() && m.note(999).isEmpty());
    CHECK(Model::paperWidth("s") == 202 && Model::paperWidth("m") == 242 && Model::paperWidth("l") == 290);
    auto set = [&](const QString &key, const QJsonValue &value) {
        return m.apply("setting", {{"key", key}, {"value", value}});
    };
    auto print = [&](const QString &text) { return m.apply("print", {{"text", text}}); };
    CHECK(!set("hotkey", "N") && !set("hotkey", false));
    CHECK(set("hotkey", "Ctrl+Alt+M") && m.save(path) && m.load(path) && m.settings()["hotkey"] == "Ctrl+Alt+M");
    CHECK(set("hotkey", "") && set("hotkey", "Ctrl+Alt+N"));
    auto cut = [&] { return m.apply("cut", {{"pos", QJsonObject{{"x", 120}, {"y", 240}}}}); };
    CHECK(!print("  ") && print(QString(601, u'票')));
    CHECK(m.pending().value("text").toString().size() == 600);
    CHECK(!print("again") && m.pending().value("id").isNull() && m.apply("void"));
    const QString boundary(599, u'票');
    CHECK(print(boundary + "🧾") && m.pending()["text"] == boundary && m.apply("void"));
    CHECK(m.state.value("next") == 1);
    CHECK(print("- [x] 一\n( ) 二\n三\n\n* [X] 四\n✓ 五"));
    CHECK(Model::toText(m.pending().value("lines").toArray()) == "☑ 一\n○ 二\n三\n\n☑ 四\n☑ 五");
    CHECK(m.apply("edit") && !cut() && print("[x] 一\n( ) 二\n三"));
    const auto formatted = Model::formatSelection("☑ 一\n○ 二\n三", 0, 8, "circle");
    CHECK(formatted == QJsonObject{{"text", "◉ 一\n○ 二\n三"}, {"start", 0}, {"end", 7}});
    CHECK(Model::formatSelection("甲\n乙", 0, 0, "number") ==
          QJsonObject{{"text", "1. 甲\n乙"}, {"start", 4}, {"end", 4}});
    const QString tasks = "- [x] 整理\n* [ ] 取件\n3.14 元\n4. 核对";
    CHECK(Model::formatSelection(tasks, 0, tasks.size(), "circle")["text"] ==
          "◉ 整理\n○ 取件\n○ 3.14 元\n○ 核对");
    CHECK(Model::formatSelection(tasks, 0, tasks.size(), "none")["text"] ==
          "整理\n取件\n3.14 元\n核对");
    CHECK(cut() && !cut() && m.state.value("next") == 2);
    CHECK(!m.apply("toggle", {{"id", 1}, {"index", 2}}));
    CHECK(m.apply("toggle", {{"id", 1}, {"index", 1}}));
    CHECK(Model::toText(m.note(1).value("lines").toArray()) == "☑ 一\n◉ 二\n三");
    CHECK(m.apply("position", {{"id", 1}, {"pos", QJsonObject{{"x", -42.5}, {"y", 91.9}}}}));
    const auto original = m.note(1);
    CHECK(original.value("pos") == QJsonObject{{"x", -42}, {"y", 92}});
    CHECK(m.apply("startEdit", {{"id", 1}}) && m.desktop().isEmpty());
    CHECK(!m.apply("delete", {{"id", 1}}) && !print(QString(601, u'x')));
    CHECK(m.apply("void") && m.note(1) == original);
    CHECK(m.apply("startEdit", {{"id", 1}}) && print("改稿") && cut());
    CHECK(m.note(1).value("created") == original.value("created") &&
          m.note(1).value("pos") == original.value("pos"));
    CHECK(m.state.value("next") == 2 && Model::toText(m.note(1).value("lines").toArray()) == "改稿");

    CHECK(print("新票") && set("size", "l") && !set("size", "xl"));
    CHECK(set("date", true) && m.pending().value("date").toBool() && !m.note(1).value("date").toBool());
    CHECK(m.pending().value("size") == "l" && m.note(1).value("size") == "s");
    for (const auto effect : {"shred", "plane", "stardust", "crumple", "nailong"})
        CHECK(set("deleteEffect", effect) && m.settings().value("deleteEffect") == effect);
    CHECK(!set("deleteEffect", "unknown") && m.settings().value("deleteEffect") == "nailong");
    CHECK(!m.pending().contains("deleteEffect") && !m.note(1).contains("deleteEffect"));
    CHECK(!set("skin", -1) && !set("skin", skinCount) && !set("skin", "1"));
    const auto pending = m.pending(), first = m.note(1);
    CHECK(!set("printerSound", "unknown") && !set("printerSound", 0));
    for (int i = skinCount - 1; i >= 0; --i) {
        CHECK(set("skin", i) && m.printerSound() == i);
        const int manual = (i + 1) % skinCount;
        CHECK(set("printerSound", Model::printerSounds[manual]) && m.save(path));
        Model reopened;
        CHECK(reopened.load(path));
        CHECK(reopened.state == m.state && reopened.settings().value("skin").toInt(-1) == i);
        CHECK(reopened.printerSound() == manual && set("printerSound", "auto"));
        CHECK(reopened.pending() == pending && reopened.note(1) == first);
        CHECK(!reopened.pending().contains("skin") && !reopened.note(1).contains("skin"));
    }
    CHECK(cut() && m.apply("noteSetting", {{"id", 2}, {"key", "paper"}, {"value", "mint"}}));
    CHECK(m.apply("stackAll") && m.state.value("stackPos") == original.value("pos"));
    CHECK(print("第三张") && cut() && m.stack().size() == 3);
    CHECK(m.apply("stackSetting", {{"key", "paper"}, {"value", "blue-red"}}));
    CHECK(m.note(1).value("paper") == "blue-red" && m.note(2).value("paper") == "blue-red");
    CHECK(m.save(path) && m.load(path));
    CHECK(m.apply("stackSetting", {{"key", "paper"}, {"restoreOriginal", true}}));
    CHECK(m.note(1).value("paper") == "white" && m.note(2).value("paper") == "mint");
    CHECK(m.apply("archiveStack") && m.stack().isEmpty() && m.apply("restoreAll") && m.stack().size() == 3);
    CHECK(m.apply("archiveStack") && print("堆外") && cut() && m.stack().isEmpty());
    CHECK(m.apply("collect") && m.apply("restoreAll") && m.stack().isEmpty() && m.desktop().size() == 4);
    {
        Model group = m;
        auto drop = [&](int id, int target) {
            return group.apply("stackDrop", {{"id", id}, {"target", target}});
        };
        CHECK(!drop(1, 1) && !drop(1, 99) && !drop(99, 2));
        CHECK(drop(2, 1) && group.state["stackIds"].toArray() == QJsonArray{1, 2});
        CHECK(!drop(2, 3) && drop(3, 1) && group.stack().size() == 3);
        CHECK(group.state["notes"] == m.state["notes"] && group.note(4) == m.note(4));
        CHECK(group.apply("print", {{"text", "新入堆"}}) && group.apply("cut"));
        CHECK(group.state["stackIds"].toArray() == QJsonArray{1, 2, 3, 5});
        CHECK(group.save(path) && group.load(path) && group.stack().size() == 4);
        CHECK(group.apply("archiveStack") && group.desktop().size() == 1 && !drop(4, 1));
        CHECK(group.apply("restoreAll") && group.stack().size() == 4 && group.apply("unstack"));
        CHECK(group.desktop().size() == 5 && group.state["stackIds"].toArray().isEmpty());
    }
    CHECK(m.apply("stackAll") && m.apply("deleteStack", {{"ids", QJsonArray{1, 3}}}));
    CHECK(m.state.value("stackIds") == QJsonArray{2, 4} && m.apply("unstack"));
    CHECK(m.state.value("stackOriginal").toObject().isEmpty());
    CHECK(m.apply("archive", {{"id", 4}}) && m.apply("deleteArchived") && m.state.value("next") == 5);
    CHECK(m.desktop().size() == 1 && m.apply("delete", {{"id", 2}}) && m.state.value("next") == 1);

    QSet<QString> ids, names;
    for (const auto &theme : Paper::themes) {
        const QString id = theme.id, name = theme.name;
        CHECK(!id.isEmpty() && !ids.contains(id) && !name.isEmpty() && !names.contains(name));
        ids.insert(id);
        names.insert(name);
        CHECK(set("paper", id) && m.settings()["paper"] == id && print(name) && cut());
        CHECK(m.note(int(ids.size()))["paper"] == id);
    }
    CHECK(!set("paper", "unknown"));
    CHECK(!m.apply("noteSetting", {{"id", 1}, {"key", "paper"}, {"value", "unknown"}}));
    Model restored;
    CHECK(m.save(path) && restored.load(path));
    CHECK(restored.settings()["paper"] == std::rbegin(Paper::themes)->id);
    for (int i = 0; i < std::size(Paper::themes); ++i)
        CHECK(restored.note(i + 1)["paper"] == Paper::themes[i].id);

    QFile f(path);
    auto replace = [&](const QByteArray &data) {
        CHECK(f.open(QIODevice::WriteOnly));
        CHECK(f.write(data) == data.size());
        f.close();
        return 0;
    };
    CHECK(!replace(R"({"version":2,"settingsDefaults":1,"settings":{"language":"ja"},"notes":[]})"));
    CHECK(m.load(path) && m.settings()["language"] == "ja" && m.settings()["deleteEffect"] == "shred");
    CHECK(m.settings()["printerSound"] == "auto");
    const QByteArray old = R"({"version":1,"settings":{"language":"ja","paper":"grey","decoration":"clip"},
        "notes":[{"id":6,"lines":[{"text":"a","check":null}]}],"stackIds":[6,6,7]})";
    CHECK(!replace(old) && m.load(path));
    CHECK(QFile::exists(path + ".v1-backup"));
    CHECK(m.settings() == Model().settings() && m.state.value("next") == 7);
    CHECK(m.note(6).value("size") == "m" && m.note(6).value("decoration") == "tape");
    CHECK(m.note(6).value("paper") == "white" && m.state.value("stackIds") == QJsonArray{6});
    const auto before = m.state;
    QString error;
    for (const auto &bad : {QByteArray("{"), QByteArray(R"({"notes":[{"id":1}]})"), QByteArray("[]")}) {
        CHECK(!replace(bad) && !m.load(path, &error) && !error.isEmpty() && m.state == before);
        CHECK(f.open(QIODevice::ReadOnly) && f.readAll() == bad);
        f.close();
    }
    CHECK(!m.save(dir.path(), &error) && !error.isEmpty());
    std::puts("Model checks passed.");
    return 0;
}
