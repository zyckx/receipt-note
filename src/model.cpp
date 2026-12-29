#include "model.h"
#include "hotkey.h"
#include "skinart.h"
#include "themes.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <cmath>

namespace {
const QJsonArray colors{"original", "black", "red", "sage", "grey", "pink", "blue", "lavender", "yellow"};
const QJsonObject appearanceOptions{
    {"size", QJsonArray{"s", "m", "l"}},
    {"paper", [] {
         QJsonArray ids;
         for (const auto &theme : Paper::themes)
             ids.append(theme.id);
         return ids;
     }()},
    {"font", QJsonArray{"mono", "type", "clean"}},
    {"textSize", QJsonArray{"small", "standard", "large"}},
    {"decoration", QJsonArray{"none", "tape", "flower", "round-sticker"}},
    {"tape", colors},
    {"flower", colors},
    {"date", QJsonValue::Null},
    {"barcode", QJsonValue::Null},
    {"alwaysOnTop", QJsonValue::Null}};
const QJsonObject defaults{{"skin", 0},           {"language", "zh-CN"}, {"sound", true},
                           {"alwaysOnTop", true}, {"date", false},        {"barcode", true},
                           {"paper", "white"},    {"font", "mono"},      {"textSize", "standard"},
                           {"size", "s"},         {"body", "original"},  {"decoration", "round-sticker"},
                           {"tape", "original"},  {"flower", "original"}, {"deleteEffect", "shred"},
                           {"printerSound", "auto"}, {"hotkey", "Ctrl+Alt+N"}};

bool validAppearance(const QString &key, const QJsonValue &value) {
    const auto options = appearanceOptions.value(key);
    return options.isNull() ? value.isBool() : options.toArray().contains(value);
}

bool validSetting(const QString &key, const QJsonValue &value) {
    if (key == "skin")
        return value.toInt(-1) >= 0 && value.toInt(-1) < skinCount;
    if (key == "hotkey")
        return value.isString() && recallKeys.contains(value.toString());
    if (key == "language")
        return QJsonArray{"zh-CN", "zh-TW", "en", "ja"}.contains(value);
    if (key == "deleteEffect")
        return QJsonArray{"shred", "crumple", "plane", "stardust", "nailong"}.contains(value);
    if (key == "printerSound")
        return value == "auto" || Model::printerSounds.contains(value.toString());
    if (key == "body")
        return QJsonArray{"original", "snow", "black", "mint", "pink", "lavender", "yellow"}.contains(value);
    return key == "sound" ? value.isBool() : validAppearance(key, value);
}

void merge(QJsonObject &destination, const QJsonObject &source) {
    for (auto it = source.constBegin(); it != source.constEnd(); ++it)
        destination.insert(it.key(), it.value());
}

QJsonObject appearance(const QJsonObject &receipt, const QJsonObject &fallback = defaults) {
    QJsonObject result;
    for (auto it = appearanceOptions.constBegin(); it != appearanceOptions.constEnd(); ++it) {
        const auto key = it.key();
        auto value = receipt.value(key);
        if (key == "paper" && value == "grey")
            value = "white";
        if (key == "decoration" && (value == "dove" || value == "snowflake"))
            value = "none";
        result.insert(key, validAppearance(key, value) ? value : fallback.value(key));
    }
    return result;
}

QJsonObject parseLine(const QString &text) {
    static const QRegularExpression item(R"(^\s*(?:(?:[-*]\s*)?\[([ xX])\]|\(([ xX])\)|([□☐☑○◉✓]))\s*(.*)$)",
                                         QRegularExpression::UseUnicodePropertiesOption);
    const auto match = item.match(text);
    if (!match.hasMatch())
        return {{"text", text}, {"check", QJsonValue::Null}};
    const QString mark = match.captured(3);
    const bool circle = match.capturedStart(2) >= 0 || mark == "○" || mark == "◉";
    const bool checked = match.captured(1).toLower() == "x" || match.captured(2).toLower() == "x" ||
                         mark == "☑" || mark == "◉" || mark == "✓";
    return {{"text", match.captured(4)}, {"check", checked}, {"shape", circle ? "circle" : "square"}};
}

QJsonArray parseLines(const QString &text) {
    QJsonArray lines;
    for (const auto &line : text.split('\n'))
        lines.append(parseLine(line));
    return lines;
}

QString checkPrefix(bool circle, bool checked) {
    return circle ? (checked ? "◉ " : "○ ") : (checked ? "☑ " : "□ ");
}

bool onDesktop(const QJsonObject &note, int source) {
    return !note.value("archived").toBool() && note.value("id").toInt() != source;
}

bool validPos(const QJsonObject &pos) {
    return pos.value("x").isDouble() && pos.value("y").isDouble();
}

int indexOf(const QJsonArray &notes, int id) {
    for (int i = 0; i < notes.size(); ++i)
        if (notes.at(i).toObject().value("id").toInt() == id)
            return i;
    return -1;
}

QSet<int> idsOf(const QJsonArray &ids) {
    QSet<int> result;
    for (auto id : ids)
        result.insert(id.toInt());
    return result;
}

// A stack keeps an appearance snapshot per member, even while that note is archived.
void setMembers(QJsonObject &state, const QJsonArray &requested) {
    const auto previous = state.value("stackOriginal").toObject();
    const auto notes = state.value("notes").toArray();
    QHash<int, QJsonObject> byId;
    for (auto value : notes) {
        const auto n = value.toObject();
        byId.insert(n.value("id").toInt(), n);
    }
    QJsonArray ids;
    QJsonObject original;
    for (auto value : requested) {
        const int id = value.toInt();
        const auto n = byId.take(id);
        if (n.isEmpty())
            continue;
        const auto key = QString::number(id);
        original.insert(key, appearance(previous.value(key).toObject(), n));
        ids.append(id);
    }
    state["stackIds"] = ids;
    state["stackOriginal"] = original;
    if (ids.isEmpty())
        state["stackPos"] = QJsonValue::Null;
}
} // namespace

Model::Model()
    : state{{"version", 2},
            {"settingsDefaults", 1},
            {"next", 1},
            {"notes", QJsonArray{}},
            {"pending", QJsonValue::Null},
            {"collapsed", false},
            {"dockSide", "left"},
            {"printerPos", QJsonValue::Null},
            {"stackIds", QJsonArray{}},
            {"stackOriginal", QJsonObject{}},
            {"stackPos", QJsonValue::Null},
            {"settings", defaults}} {}

const QStringList Model::printerSounds{"thermal", "roller", "servo", "matrix", "cassette", "pixel", "ratchet",
                                       "typewriter", "laugh"};

int Model::printerSound() const {
    const auto config = settings();
    const auto mode = config.value("printerSound").toString();
    return mode == "auto" ? config.value("skin").toInt() : printerSounds.indexOf(mode);
}

int Model::paperWidth(const QString &size) {
    return size == "s" ? 202 : size == "l" ? 290 : 242;
}

QString Model::toText(const QJsonArray &lines) {
    QStringList result;
    for (auto value : lines) {
        const auto line = value.toObject();
        const auto check = line.value("check");
        const auto prefix =
            check.isBool() ? checkPrefix(line.value("shape") == "circle", check.toBool()) : QString();
        result.append(prefix + line.value("text").toString());
    }
    return result.join('\n');
}

QJsonObject Model::formatSelection(const QString &text, int start, int end, const QString &kind) {
    static const QRegularExpression prefix(R"(^\s*(?:[•—★◆]|[0-9]+\.(?![0-9]))\s*)",
                                           QRegularExpression::UseUnicodePropertiesOption);
    static const QHash<QString, QString> symbols{
        {"bullet", "• "}, {"dash", "— "}, {"star", "★ "}, {"diamond", "◆ "}};
    start = qBound(0, start, int(text.size()));
    end = qBound(start, end, int(text.size()));
    const int first = start ? int(text.lastIndexOf('\n', start - 1)) + 1 : 0;
    int stop = int(text.indexOf('\n', end > start && text[end - 1] == '\n' ? end - 1 : end));
    if (stop < 0)
        stop = int(text.size());
    auto lines = text.mid(first, stop - first).split('\n');
    for (int i = 0; i < lines.size(); ++i) {
        const auto item = parseLine(lines[i]);
        const auto check = item.value("check");
        auto marker = symbols.value(kind);
        if (kind == "square" || kind == "circle")
            marker = checkPrefix(kind == "circle", check.toBool());
        else if (kind == "number")
            marker = QString::number(i + 1) + ". ";
        if (check.isBool())
            lines[i] = item.value("text").toString();
        else
            lines[i].remove(prefix);
        lines[i].prepend(marker);
    }
    const auto out = lines.join('\n');
    const int after = first + int(out.size());
    return {{"text", text.left(first) + out + text.mid(stop)},
            {"start", start == end ? after : first},
            {"end", after}};
}

QJsonObject Model::note(int id) const {
    const auto notes = state.value("notes").toArray();
    return notes.at(indexOf(notes, id)).toObject();
}

QJsonArray Model::desktop() const {
    const int source = pending().value("sourceId").toInt();
    const auto notes = state.value("notes").toArray();
    QJsonArray visible;
    for (auto n : notes)
        if (onDesktop(n.toObject(), source))
            visible.append(n);
    return visible;
}

QJsonArray Model::stack() const {
    const auto ids = state.value("stackIds").toArray();
    if (ids.isEmpty())
        return {};
    QHash<int, QJsonObject> visible;
    const auto notes = desktop();
    for (auto value : notes) {
        const auto n = value.toObject();
        visible.insert(n.value("id").toInt(), n);
    }
    QJsonArray result;
    for (auto id : ids)
        if (visible.contains(id.toInt()))
            result.append(visible.value(id.toInt()));
    return result;
}

bool Model::load(const QString &path, QString *error) {
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    QFile file(path);
    if (!file.exists()) {
        state = Model().state;
        return true;
    }
    if (!file.open(QIODevice::ReadOnly))
        return fail(file.errorString());
    QJsonParseError parseError;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (file.error() != QFileDevice::NoError)
        return fail(file.errorString());
    file.close();
    if (parseError.error != QJsonParseError::NoError)
        return fail(parseError.errorString());
    const auto raw = doc.object();
    if (!raw.value("notes").isArray() || raw.value("version").toInt() > 2)
        return fail("无法识别这份小票存档。");

    auto normalized = Model().state;
    merge(normalized, raw);
    const bool legacy = raw.value("settingsDefaults").toInt() != 1;
    auto config = defaults;
    if (legacy)
        merge(config, {{"alwaysOnTop", false}, {"size", "m"}, {"decoration", "tape"}, {"flower", "black"}});
    const auto stored = raw.value("settings").toObject();
    for (auto it = stored.constBegin(); it != stored.constEnd(); ++it) {
        if (validSetting(it.key(), it.value()))
            config.insert(it.key(), it.value());
    }
    if (stored.value("decoration") == "clip")
        config["decoration"] = "tape";
    if (stored.contains("size") && !validAppearance("size", stored.value("size")))
        config["size"] = "m";
    merge(config, appearance(stored, config));

    auto normalizeNote = [&config](QJsonObject &n) {
        if (!n.value("lines").isArray() && n.value("text").isString())
            n["lines"] = parseLines(n.value("text").toString());
        if (!n.value("lines").isArray())
            return false;
        const auto lines = n.value("lines").toArray();
        for (auto line : lines)
            if (!line.toObject().value("text").isString())
                return false;
        merge(n, appearance(n, config));
        return true;
    };
    int maximum = 0;
    QSet<int> seen;
    QJsonArray notes;
    const auto records = raw.value("notes").toArray();
    for (auto value : records) {
        auto n = value.toObject();
        const int id = n.value("id").toInt();
        if (id <= 0 || seen.contains(id) || !normalizeNote(n))
            return fail("小票编号或正文损坏。");
        notes.append(n);
        seen.insert(id);
        maximum = qMax(maximum, id);
    }
    normalized["notes"] = notes;
    normalized["settings"] = legacy ? defaults : config;
    normalized["settingsDefaults"] = 1;
    normalized["version"] = 2;
    if (!validPos(raw.value("stackPos").toObject()))
        normalized["stackPos"] = QJsonValue::Null;
    setMembers(normalized, raw.value("stackIds").toArray());
    const bool oldVersion = raw.value("version").toInt() != 2;
    int next = raw.value("next").toInt(1);
    if (!normalized.value("pending").isNull()) {
        auto p = raw.value("pending").toObject();
        if (!normalizeNote(p))
            return fail("打印机里的小票正文损坏。");
        p["id"] = QJsonValue::Null;
        if (!p.value("text").isString())
            p["text"] = toText(p.value("lines").toArray());
        normalized["pending"] = p;
        if (oldVersion)
            --next;
    }
    normalized["next"] = maximum ? qMax(maximum + 1, next) : 1;
    const QString backup = path + ".v1-backup";
    if (oldVersion && !QFile::exists(backup) && !file.copy(backup))
        return fail(file.errorString());
    state = normalized;
    return true;
}

bool Model::save(const QString &path, QString *error) const {
    const auto dir = QFileInfo(path).absoluteDir();
    if (!dir.mkpath(".")) {
        if (error)
            *error = "无法创建存档目录";
        return false;
    }
    QSaveFile file(path);
    const auto data = QJsonDocument(state).toJson(QJsonDocument::Compact);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

bool Model::apply(const QString &type, const QJsonObject &args) {
    auto p = pending();
    const int source = p.value("sourceId").toInt();
    const int id = args.value("id").toInt();
    const auto key = args.value("key").toString();
    const auto value = args.value("value");
    auto notes = state.value("notes").toArray();

    auto appendNote = [&](QJsonObject n) {
        const int next = state.value("next").toInt();
        const bool stacked = !stack().isEmpty();
        n["id"] = next;
        if (validPos(args.value("pos").toObject()))
            n["pos"] = args.value("pos");
        notes.append(n);
        state["next"] = next + 1;
        state["notes"] = notes;
        if (stacked) {
            auto ids = state.value("stackIds").toArray();
            ids.append(next);
            setMembers(state, ids);
        }
    };
    if (type == "print" || type == "memo") {
        const auto input = args.value("text").toString();
        auto text = input.trimmed();
        if (text.isEmpty())
            return false;
        if (type == "print" && !p.isEmpty()) {
            if (!p.value("editing").toBool() ||
                input.size() > qMax<qsizetype>(600, toText(p.value("lines").toArray()).size()))
                return false;
            p["editing"] = false;
        } else {
            if (type == "print" && text.size() > 600)
                text.truncate(text.at(599).isHighSurrogate() ? 599 : 600);
            p = appearance(settings());
            p["id"] = QJsonValue::Null;
            p["created"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
            p["archived"] = false;
            p["pos"] = QJsonValue::Null;
        }
        p["lines"] = parseLines(text);
        if (type == "memo")
            appendNote(p);
        else {
            p["text"] = text;
            state["pending"] = p;
        }
    } else if (type == "startEdit" || type == "edit") {
        if (type == "startEdit") {
            const auto n = note(id);
            if (!p.isEmpty() || n.isEmpty() || n.value("archived").toBool())
                return false;
            p = n;
            p["id"] = QJsonValue::Null;
            p["sourceId"] = id;
            state["collapsed"] = false;
        } else if (p.isEmpty()) {
            return false;
        }
        p["editing"] = true;
        p["text"] = toText(p.value("lines").toArray());
        state["pending"] = p;
    } else if (type == "void") {
        if (p.isEmpty())
            return false;
        state["pending"] = QJsonValue::Null;
    } else if (type == "cut") {
        if (p.isEmpty() || p.value("editing").toBool())
            return false;
        p.remove("text");
        p.remove("sourceId");
        p.remove("editing");
        if (source) {
            const int i = indexOf(notes, source);
            if (i < 0)
                return false;
            p["id"] = source;
            p["pos"] = notes.at(i).toObject().value("pos");
            notes.replace(i, p);
            state["notes"] = notes;
        } else
            appendNote(p);
        state["pending"] = QJsonValue::Null;
    } else if (type == "setting") {
        if (!validSetting(key, value))
            return false;
        auto config = settings();
        config[key] = value;
        state["settings"] = config;
        if (!p.isEmpty() && appearanceOptions.contains(key)) {
            p[key] = value;
            state["pending"] = p;
        }
    } else if (type == "collapse") {
        state["collapsed"] = value.toBool();
        const auto side = args.value("side");
        if (side == "left" || side == "right")
            state["dockSide"] = side;
    } else if (type == "position" || type == "printerPosition" || type == "stackPosition") {
        const auto input = args.value("pos").toObject();
        if (!validPos(input))
            return false;
        const QJsonObject pos{{"x", std::floor(input.value("x").toDouble() + .5)},
                              {"y", std::floor(input.value("y").toDouble() + .5)}};
        if (type == "position") {
            const int i = indexOf(notes, id);
            if (i < 0)
                return false;
            auto n = notes.at(i).toObject();
            n["pos"] = pos;
            notes.replace(i, n);
            state["notes"] = notes;
        } else {
            state[type == "printerPosition" ? "printerPos" : "stackPos"] = pos;
        }
    } else if (type == "stackDrop") {
        const int target = args.value("target").toInt();
        const auto visible = desktop();
        const int onto = indexOf(visible, target);
        auto ids = state.value("stackIds").toArray();
        if (id == target || onto < 0 || indexOf(visible, id) < 0 || ids.contains(id))
            return false;
        if (stack().isEmpty()) {
            ids = {};
            state["stackPos"] = visible.at(onto).toObject().value("pos");
        }
        ids.append(target);
        ids.append(id);
        setMembers(state, ids);
    } else if (type == "stackAll") {
        const auto visible = desktop();
        if (visible.isEmpty())
            return false;
        auto ids = state.value("stackIds").toArray();
        if (ids.isEmpty())
            state["stackPos"] = visible.first().toObject().value("pos").toObject().isEmpty()
                                    ? QJsonValue()
                                    : visible.first().toObject().value("pos");
        for (auto n : visible)
            ids.append(n.toObject().value("id"));
        setMembers(state, ids);
    } else if (type == "unstack") {
        setMembers(state, {});
    } else if (type == "stackSetting" || type == "collect" || type == "archiveStack" ||
               type == "restoreAll") {
        const auto ids = state.value("stackIds").toArray();
        const auto members = idsOf(ids);
        const auto original = state.value("stackOriginal").toObject();
        const bool restore = args.value("restoreOriginal").toBool();
        if (type == "stackSetting" &&
            !(restore ? appearanceOptions.contains(key) : validAppearance(key, value)))
            return false;
        QSet<int> restored;
        for (int i = 0; i < notes.size(); ++i) {
            auto n = notes.at(i).toObject();
            const int member = n.value("id").toInt();
            if (type == "restoreAll") {
                if (!n.value("archived").toBool())
                    continue;
                restored.insert(member);
                n["archived"] = false;
            } else {
                if (!onDesktop(n, source) || (type != "collect" && !members.contains(member)))
                    continue;
                if (type == "stackSetting")
                    n[key] = restore ? original.value(QString::number(member)).toObject().value(key) : value;
                else
                    n["archived"] = true;
            }
            notes.replace(i, n);
        }
        state["notes"] = notes;
        if (!members.contains(restored)) {
            QJsonArray kept;
            for (auto v : ids)
                if (!restored.contains(v.toInt()))
                    kept.append(v);
            setMembers(state, kept);
        }
    } else if (type == "delete" || type == "deleteArchived" || type == "deleteStack") {
        if (type == "delete" && (id == source || indexOf(notes, id) < 0))
            return false;
        auto ids = idsOf(args.value("ids").toArray());
        if (type == "deleteStack" && !args.value("ids").isArray()) {
            const auto visible = stack();
            for (auto n : visible)
                ids.insert(n.toObject().value("id").toInt());
        }
        for (int i = int(notes.size()) - 1; i >= 0; --i) {
            const auto n = notes.at(i).toObject();
            const int target = n.value("id").toInt();
            const bool remove = type == "delete"           ? target == id
                                : type == "deleteArchived" ? n.value("archived").toBool()
                                                           : ids.contains(target);
            if (remove)
                notes.removeAt(i);
        }
        state["notes"] = notes;
        if (notes.isEmpty())
            state["next"] = 1;
        setMembers(state, state.value("stackIds").toArray());
    } else {
        const int i = indexOf(notes, id);
        if (i < 0)
            return false;
        auto n = notes.at(i).toObject();
        if (type != "restore" && !onDesktop(n, source))
            return false;
        if (type == "toggle") {
            const int index = args.value("index").toInt(-1);
            auto lines = n.value("lines").toArray();
            auto line = lines.at(index).toObject();
            if (!line.value("check").isBool())
                return false;
            line["check"] = !line.value("check").toBool();
            lines.replace(index, line);
            n["lines"] = lines;
        } else if (type == "noteSetting" && validAppearance(key, value)) {
            n[key] = value;
        } else if (type == "archive" || type == "restore") {
            n["archived"] = type == "archive";
        } else {
            return false;
        }
        notes.replace(i, n);
        state["notes"] = notes;
    }
    return true;
}
