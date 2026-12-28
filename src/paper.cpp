#include "paper.h"
#include "model.h"
#include "skinart.h"
#include "themes.h"
#include "ui.h"
#include <QCache>
#include <QPixmapCache>
#include <cmath>
#include <string_view>

#include <QDateTime>
#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QTextLayout>
#include <memory>
#include <vector>

namespace {
QString embeddedFont(const QString &file) {
    static QHash<QString, QString> names;
    if (!names.contains(file)) {
        const int id = QFontDatabase::addApplicationFont(":/fonts/" + file);
        names.insert(file, QFontDatabase::applicationFontFamilies(id).value(0, "Consolas"));
    }
    return names.value(file);
}

QFont fontAt(const QString &family, int px, qreal spacing = 0) {
    QFont font(family);
    font.setPixelSize(px);
    font.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
    font.setStyleStrategy(QFont::NoSubpixelAntialias);
    return font;
}

// Dimensions in the original artwork. The two rules frame four lines at
// standard size. Wrapped lines extend only the interval between the rules.
struct Stock {
    int width, height, titleY, top, bottom, inset, indent, checkSize, first;
    qreal leading;
    int font, barY, barW, barH, dots, teeth, depth;
    QRgb ink;
    std::string_view runs; // alternating dark and light widths
};
constexpr Stock stocks[] = {
    {594, 554, 57, 127, 389, 49, 54, 31, 174, 52, 36, 424, 389, 74, 39, 36, 9, 0x191817,
     "764368427875577673474343656633773475733733767246325437634894447585484387557"},
    {530, 536, 55, 123, 372, 37, 54, 30, 170, 50.5, 35, 405, 370, 69, 36, 29, 9, 0x392416,
     "56534546564466466332366575645622237456455546664376654744744657634485313475547"},
    {570, 552, 54, 126, 388, 47, 52, 30, 175, 52, 35, 419, 368, 68, 35, 30, 9, 0x191919,
     "4753465355446553365365435744564456544645455356445744455456435653456356436554455"},
    {564, 528, 58, 127, 376, 48, 54, 31, 174, 49.5, 36, 405, 354, 68, 37, 28, 10, 0x1c130e,
     "55654453356453446445555483235463446353654465548755445655436553547352245663645"}};

void barcode(QPainter &p, const Stock &s, int y, int w, int number, QColor ink) {
    int x = (w - s.barW) / 2;
    // Rotate complete bar/space pairs to vary each slip without moving the quiet zones.
    const int pairs = int(s.runs.size()) / 2;
    const int first = (qMax(1, number) - 1) % pairs;
    for (int i = 0; i < pairs; ++i) {
        const int j = 2 * ((i + first) % pairs);
        const int bar = s.runs[j] - '0';
        p.fillRect(x, y, bar, s.barH, ink);
        x += bar + s.runs[j + 1] - '0';
    }
    p.fillRect(x, y, s.runs.back() - '0', s.barH, ink);
}

void rule(QPainter &p, const Stock &s, int y, int w, bool square, QColor ink) {
    const int n = qRound((s.dots - 1.) * (w - 2 * s.inset) / (s.width - 2 * s.inset));
    const qreal step = (w - 2. * s.inset) / n;
    p.setPen(Qt::NoPen);
    p.setBrush(ink);
    for (int i = 0; i <= n; ++i) {
        const qreal x = s.inset + step * i;
        if (square)
            p.drawRect(QRectF(x - 2, y - 2, 4, 4));
        else
            p.drawEllipse(QPointF(x, y), 2., 2.);
    }
}

// Measurements use the same artwork coordinates as Stock. The first ten layouts follow the theme groups.
enum Layout { Classic, Notebook, Letter, Cafe, Postcard, Ticket, Washi, Focus, Night, Console,
              Airmail, Parcel, Photo, Invitation };
struct Page {
    int left, right, top, bottom, gap, titleBoost, barHeight;
};

Layout layoutFor(int index) {
    const auto group = Layout(index / Paper::perGroup);
    const int v = index % Paper::perGroup;
    if (group == Ticket) {
        if (v == 0) return Airmail;
        if (v == 5) return Parcel;
        if (v == 6) return Photo;
    }
    if (group == Console && (v == 1 || v == 4))
        return Invitation;
    return group;
}

Page pageFor(Layout mode, int variant, const Stock &s) {
    switch (mode) {
    case Classic: return {s.inset, s.inset, 0, 0, 0, 0, s.barH};
    case Notebook: return {85, 34, 64, 38, 8, 12, 35};
    case Letter: return {42, 117, 68, 50, 14, 13, 29};
    case Cafe: return {42, 42, 103, 40, 9, 12, 49};
    case Postcard: return {35, 35, 191, 33, 5, 10, 31};
    case Ticket: return {45, 145, variant == 1 || variant == 3 ? 96 : 67, 55, 9, 15, 0};
    case Washi: return {80, 75, 82, 83, 15, 9, 32};
    case Focus: return {50, 50, 68, 60, 27, 19, 23};
    case Night: return {74, 44, 69, 176, 13, 12, 31};
    case Console: return {97, variant == 2 ? 80 : 48, 120, 47, 5, 0, 42};
    case Airmail: return {37, 37, 66, 57, 9, 12, 32};
    case Parcel: return {40, 40, 129, 44, 9, 10, 62};
    case Photo: return {58, 58, 72, 126, 13, 11, 0};
    case Invitation: return {72, 72, 76, 78, 12, 15, 29};
    }
    Q_UNREACHABLE();
}

void cutouts(QPainter &p, Layout mode, int w, int h, int offset, int viewport) {
    QPainterPath cuts;
    if (mode == Notebook) {
        for (int y = 60 + qMax(0, (offset - 60) / 82) * 82; y < qMin(h - 27, offset + viewport + 20); y += 82)
            cuts.addEllipse(QPointF(27, y), 13, 13);
    } else if (mode == Ticket) {
        for (int y : {0, h})
            cuts.addEllipse(QPointF(w - 125, y), 25, 25);
    } else if (mode == Focus) {
        cuts.moveTo(w + 5, h - 76);
        cuts.lineTo(w - 76, h + 5);
        cuts.lineTo(w + 5, h + 5);
        cuts.closeSubpath();
    } else
        return;
    p.save();
    p.setClipping(false);
    p.setCompositionMode(QPainter::CompositionMode_Clear);
    p.fillPath(cuts, Qt::black);
    p.restore();
}

void codeIn(QPainter &p, const Stock &s, QRect rect, int number, QColor ink) {
    p.save();
    p.translate(rect.topLeft());
    p.scale(rect.width() / qreal(s.barW), rect.height() / qreal(s.barH));
    barcode(p, s, 0, s.barW, number, ink);
    p.restore();
}

void details(QPainter &p, Layout mode, const Paper::Theme &theme, int w, int h, int done, int tasks, bool bars) {
    const QColor ink(theme.ink), accent(theme.accent);
    const QString totals = QString("%1/%2").arg(done).arg(tasks);
    p.save();
    p.setBrush(Qt::NoBrush);
    p.setPen(ink);
    p.setFont(fontAt("Consolas", 26, 1));
    if (mode == Focus) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 160));
        p.drawPolygon(QPolygon{{w - 71, h}, {w - 71, h - 71}, {w, h - 71}});
        if (tasks) {
            const QRect dial(w - 136, 49, 92, 92);
            p.setPen(QPen(QColor(255, 255, 255, 192), 10));
            p.drawEllipse(dial);
            p.setPen(QPen(ink, 10, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(dial, 90 * 16, -5760 * done / tasks);
            p.setFont(fontAt("Consolas", tasks < 10 ? 29 : tasks < 100 ? 21 : 16));
            p.drawText(dial, Qt::AlignCenter, totals);
        }
    } else if (mode == Ticket) {
        p.setPen(QColor(theme.stock));
        const QString kind = label(theme.name);
        if (bars) {
            auto face = fontAt("Microsoft YaHei UI", 25);
            face.setPixelSize(qMin(25, qFloor(25. * 101 / QFontMetricsF(face).horizontalAdvance(kind))));
            p.setFont(face);
            p.drawText(QRect(w - 116, 30, 116, 43), Qt::AlignCenter, kind);
        } else {
            p.translate(w - 58, h / 2);
            p.rotate(90);
            p.setFont(fontAt("Microsoft YaHei UI", 34, 4));
            p.drawText(QRect(-h / 2, -37, h, 74), Qt::AlignCenter, kind);
        }
    } else if (mode == Airmail) {
        p.setPen(QPen(ink, 3));
        p.drawEllipse(w - 122, 48, 82, 82);
        p.drawEllipse(w - 114, 56, 66, 66);
        p.translate(w - 81, 90);
        p.rotate(-18);
        for (int i : {-11, 0, 11}) {
            QPainterPath wave;
            wave.moveTo(-68, i);
            wave.cubicTo(-24, i - 17, -18, i + 17, 24, i);
            p.drawPath(wave);
        }
    } else if (mode == Parcel) {
        auto f = fontAt("Consolas", 36, 3);
        f.setBold(true);
        p.setFont(f);
        p.setPen(QColor(theme.stock));
        p.drawText(QRect(41, 32, 230, 74), Qt::AlignVCenter, "EXPRESS");
    } else if (mode == Console) {
        p.setPen(Qt::NoPen);
        p.setBrush(ink);
        for (int i = 0; i < 3; ++i) {
            p.setOpacity(1 - i * .26);
            p.drawEllipse(QPointF(97 + i * 29, 63), 9, 9);
        }
        p.setOpacity(.5);
        p.fillRect(42, 96, w - 84, 2, accent);
        p.setOpacity(1.);
        if (tasks) {
            p.setPen(ink);
            p.drawText(QRect(w - 206, 42, 124, 42), Qt::AlignRight | Qt::AlignVCenter, totals);
        }
    }
    p.restore();
}

int themeIndex(const QString &id) {
    for (int i = 0; i < std::size(Paper::themes); ++i)
        if (id == QLatin1String(Paper::themes[i].id))
            return i;
    return 0;
}

void stockTexture(QPainter &p, int skin, int w, int h, unsigned int tint) {
    const QPixmap paper(QString(":/skins/paper%1.png").arg(skin));
    const int sh = stocks[skin].height, sw = stocks[skin].width;
    // The slot shadow appears only once, even on a long, scrollable receipt.
    p.drawPixmap(QRect(0, 0, w, 20), paper, QRect(0, 0, sw, 20));
    for (int y = 20; y < h; y += sh - 20)
        p.drawPixmap(QRect(0, y, w, sh - 20), paper, QRect(0, 20, sw, sh - 20));
    if (tint) {
        p.save();
        p.setCompositionMode(QPainter::CompositionMode_Multiply);
        p.fillRect(0, 0, w, h, QColor(tint));
        p.restore();
    }
}

void stamp(QPainter &p, int skin, int y, int width, QColor ink) {
    QImage title(QString(":/skins/title%1.png").arg(skin));
    QPainter print(&title);
    print.setCompositionMode(QPainter::CompositionMode_SourceIn);
    print.fillRect(title.rect(), ink);
    print.end();
    p.drawImage((width - title.width()) / 2, y, title);
}

QPainterPath edge(int skin, QSizeF size, bool top) {
    const auto &s = stocks[skin];
    const qreal w = size.width(), h = size.height();
    const int count = qRound(w * s.teeth / s.width);
    QPainterPath path;
    path.moveTo(0, top ? h : 0);
    path.lineTo(w, top ? h : 0);
    for (int i = 0; i <= 2 * count; ++i) {
        const qreal notch = i % 2 ? 0 : s.depth;
        path.lineTo(w * (1 - i / (2. * count)), top ? notch : h - notch);
    }
    path.closeSubpath();
    return path;
}
} // namespace

QFont Paper::typeface(int skin, int px, const QString &language, bool display) {
    if (display && (skin == 3 || skin == Handheld)) {
        const QString variant = language == "ja" ? "ja" : language == "zh-TW" ? "zh_tw" : "zh_hans";
        return fontAt(embeddedFont("fusion-pixel-12px-proportional-" + variant + ".otf"), px, .9);
    }
    if (display && skin == Typewriter) {
        auto font = fontAt("Courier New", px, .45);
        font.setFamilies({"Courier New", embeddedFont("receipt-typewriter-cjk.otf")});
        return font;
    }
    skin = paperSkin(skin);
    const auto spacing = display ? std::array{.05, .4, .1, 0.} : std::array{.65, .85, .7, 1.25};
    QFont font = fontAt(language == "ja"      ? "Yu Gothic UI"
                        : language == "zh-TW" ? "Microsoft JhengHei UI"
                                              : "Microsoft YaHei UI",
                        px, spacing[skin]);
    font.setHintingPreference(QFont::PreferNoHinting);
    return font;
}

int Paper::width(int skin, const QString &size) {
    skin = paperSkin(skin);
    return qRound(stocks[skin].width * art[skin].scale()) + Model::paperWidth(size) - Model::paperWidth("s");
}

QPainterPath Paper::tornTop(int skin, QSizeF size) {
    skin = paperSkin(skin);
    const qreal k = art[skin].scale();
    return QTransform::fromScale(k, k).map(edge(skin, size / k, true));
}

void Paper::shadow(QPainter &p, QSizeF size, int skin) {
    skin = paperSkin(skin);
    p.save();
    p.setPen(Qt::NoPen);
    const qreal w = size.width(), h = size.height();
    // Light falls from upper left. The right edge is much softer than the left.
    const double strength = std::array{15., 13., 11., 15.}[skin];
    for (int i = shadowDepth; i >= 0; --i) {
        const qreal radius = 3. + i * .65;
        p.setBrush(QColor(32, 27, 23, qRound(strength * std::exp(-i / 9.))));
        p.drawRoundedRect(QRectF(6. - i * .55, 1., w - 8. + i * 1.4, h - .5 + i), radius, radius);
    }
    p.restore();
}

void Paper::mark(QPainter &p, QRectF box, QColor ink, bool circle, bool done) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(box.topLeft());
    p.scale(box.width() / 32., box.height() / 32.);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ink, 2.8, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    if (circle) {
        p.drawEllipse(QRectF(1.5, 1.5, 29, 29));
        if (done) {
            p.setBrush(ink);
            p.drawEllipse(QPointF(16, 16), 5, 5);
        }
    } else {
        p.drawRect(QRectF(1.5, 1.5, 29, 29));
        if (done) {
            p.setPen(QPen(ink, 3.1, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
            p.drawPolyline(QPolygonF{{7, 15}, {13, 21.5}, {26, 8}});
        }
    }
    p.restore();
}

QJsonArray Paper::exampleLines() {
    return {QJsonObject{{"text", label("示例小票")}},
            QJsonObject{{"text", label("整理照片")}, {"check", true}},
            QJsonObject{{"text", label("买咖啡豆")}, {"check", false}},
            QJsonObject{{"text", label("取快递")}, {"check", false}}};
}

void Paper::sample(QPainter &p, QRectF box, const QString &id, int skin) {
    const auto key = QString("paper-%1-%2-%3").arg(skin).arg(id, label("示例小票"));
    QPixmap slip;
    if (!QPixmapCache::find(key, &slip)) {
        const QJsonObject note{{"id", 1}, {"paper", id}, {"skin", skin}, {"size", "s"}, {"lines", exampleLines()}};
        slip = render(note, 1, 1.5);
        QPixmapCache::insert(key, slip);
    }
    const auto size = QSizeF(slip.size()).scaled(box.size(), Qt::KeepAspectRatio);
    QRectF target(QPointF(), size);
    target.moveCenter(box.center());
    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.fillRect(target.adjusted(-.7, -.7, .7, 1.7), QColor(34, 28, 16, 54));
    p.drawPixmap(target, slip, slip.rect());
    p.restore();
}

QPixmap Paper::render(const QJsonObject &note, int next, qreal dpr, QList<QRect> *checks, int scroll,
                      int *maxScroll, int maxHeight, ScrollCache *cache) {
    const int skin = paperSkin(note.value("skin").toInt());
    const auto &s = stocks[skin];
    const int index = themeIndex(note.value("paper").toString());
    const auto &theme = themes[index];
    const auto mode = layoutFor(index);
    const auto page = pageFor(mode, index % perGroup, s);
    const bool classic = mode == Classic;
    const QColor ink(mode == Photo ? theme.stock : (theme.ink ? theme.ink : s.ink));
    const QColor accent(theme.accent);
    const QString type = note.value("font").toString("mono");
    const bool thermal = type == "mono", typewriter = type == "type";
    const auto size = note.value("textSize").toString();
    const int px = s.font + (size == "small" ? -5 : size == "large" ? 6 : 0);
    const qreal step = s.leading * px / s.font;
    const int logicalW = width(skin, note.value("size").toString());
    const qreal k = art[skin].scale();
    const int w = qRound(logicalW / k);
    const int id = note.value("id").toInt(note.value("sourceId").toInt());
    struct Slice {
        QImage stock, content;
        QJsonObject note;
        QList<QRect> checks;
        int next, limit, range, first, last, sheetHeight;
        qreal dpr;
    };
    // Shared budget fits a wide 300% receipt plus one viewport of prefetch.
    static QCache<qint64, Slice> slices(24 * 1024 * 1024);
    auto viewport = [&](const Slice &slice) {
        if (maxScroll)
            *maxScroll = slice.range;
        if (checks) {
            *checks = slice.checks;
            for (auto &box : *checks)
                if (box.isValid())
                    box.translate(0, -scroll);
        }
        // The teeth and slot shadow stay fixed. Only ink, ornaments and punch holes move.
        auto stock = slice.stock;
        QPainter layer(&stock);
        layer.setCompositionMode(QPainter::CompositionMode_SourceAtop);
        layer.drawImage(0, -qRound((scroll - slice.first) * dpr), slice.content);
        layer.setRenderHint(QPainter::Antialiasing);
        layer.scale(k * dpr, k * dpr);
        layer.translate(0, -scroll / k);
        cutouts(layer, mode, w, slice.sheetHeight, qRound(scroll / k), qRound(maxHeight / k));
        layer.end();
        stock.setDevicePixelRatio(dpr);
        return QPixmap::fromImage(std::move(stock));
    };
    if (cache) {
        const auto *saved = slices.object(cache->key);
        if (saved && saved->dpr == dpr && saved->limit == maxHeight && saved->next == next && saved->note == note) {
            scroll = qBound(0, scroll, saved->range);
            if (scroll >= saved->first && scroll <= saved->last)
                return viewport(*saved);
        }
        slices.remove(cache->key);
    }
    const int meta = note.value("date").toBool() ? 41 : 0;
    const bool bars = note.value("barcode").toBool(true);
    QFont normal = thermal ? typeface(skin, px, note.value("language").toString(), false)
                           : fontAt(typewriter ? "Courier New" : "Microsoft YaHei UI", px);
    normal.setHintingPreference(QFont::PreferNoHinting);

    struct Row {
        std::unique_ptr<QTextLayout> layout;
        QRectF check;
        bool circle, done, title;
        int top, bottom;
    };
    std::vector<Row> rows;
    const auto lines = note.value("lines").toArray();
    int done = 0, tasks = 0;
    for (const auto &line : lines) {
        const auto check = line.toObject().value("check");
        tasks += check.isBool();
        done += check.toBool();
    }
    rows.reserve(lines.size());
    qreal y = classic ? s.first - s.leading * .5 + meta : page.top;
    for (const auto &v : lines) {
        const auto row = v.toObject();
        const bool first = rows.empty();
        const bool hasCheck = row.value("check").isBool();
        const qreal box = s.checkSize * qreal(px) / s.font;
        const int left = first && mode == Cafe ? 181 : page.left;
        int right = page.right;
        if (first) {
            if (mode == Focus && tasks) right = 159;
            if (mode == Washi) right = 148;
            if (mode == Airmail) right = 150;
        }
        const qreal indent = hasCheck ? s.indent + box - s.checkSize : 0;
        const qreal x = left + indent;
        const qreal space = w - right - x;
        QString text = row.value("text").toString();
        QFont font = normal;
        bool title = first && !hasCheck && page.titleBoost && !text.trimmed().isEmpty();
        if (title) {
            font.setPixelSize(px + page.titleBoost);
            font.setWeight(QFont::Bold);
            if (QFontMetricsF(font).horizontalAdvance(text) > space) {
                title = false;
                font = normal;
            }
        }
        const qreal leading = title ? step + page.titleBoost * 1.4 : step;
        const QRectF check = hasCheck ? QRectF(left + 1, y + (leading - box) * .5, box, box) : QRectF();
        if (text.isEmpty())
            text = " ";
        const int top = qRound(y);
        auto layout = std::make_unique<QTextLayout>(text, font);
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        option.setUseDesignMetrics(true);
        if (title && (mode == Washi || mode == Invitation || mode == Photo))
            option.setAlignment(Qt::AlignHCenter);
        layout->setTextOption(option);
        if (thermal) {
            QTextCharFormat fmt;
            fmt.setTextOutline(QPen(ink, skin == 2 ? .7 : .95, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            layout->setFormats({{0, int(text.size()), fmt}});
        } else if (typewriter) {
            static const QRegularExpression cjk(R"([\p{Han}\p{Hiragana}\p{Katakana}]+)");
            QList<QTextLayout::FormatRange> formats;
            auto matches = cjk.globalMatch(text);
            while (matches.hasNext()) {
                const auto m = matches.next();
                auto glyph = fontAt(embeddedFont("receipt-typewriter-cjk.otf"), qRound(.94 * font.pixelSize()));
                glyph.setStretch(82);
                QTextCharFormat fmt;
                fmt.setFont(glyph);
                formats.append({int(m.capturedStart()), int(m.capturedLength()), fmt});
            }
            layout->setFormats(formats);
        }
        layout->beginLayout();
        for (auto line = layout->createLine(); line.isValid(); line = layout->createLine()) {
            const bool pastBadge = first && ((mode == Cafe && y >= 180) || (mode == Focus && y >= 145) ||
                                             (mode == Airmail && y >= 140) || (mode == Washi && y >= 120));
            const qreal lineX = pastBadge ? page.left + indent : x;
            line.setLineWidth(pastBadge ? w - page.right - lineX : space);
            line.setPosition({lineX, y + (leading - line.height()) * .5});
            y += leading;
        }
        layout->endLayout();
        rows.push_back({std::move(layout), check, row.value("shape") == "circle",
                        row.value("check").toBool(), title, top, qRound(y)});
        if (!classic) {
            y += page.gap + (title ? 15 : 0);
            if (first && mode == Cafe) y = qMax(y, 201.);
            if (first && mode == Focus && tasks) y = qMax(y, 169.);
            if (first && mode == Airmail) y = qMax(y, 150.);
        }
    }
    const int shift = qRound(y - s.first - 3.5 * s.leading);
    const int footer = qRound(y) + 15;
    const int barcodeY = footer + meta;
    const int baseline = barcodeY + (bars && page.barHeight ? page.barHeight + 9 : 0);
    const int sheetHeight = classic ? s.height + shift - (bars ? 0 : s.barH + 26)
                                   : qMax(baseline + page.bottom, mode == Ticket ? 259 : 221);
    const int fullHeight = qRound(sheetHeight * k);
    const int logicalH = qMin(fullHeight, maxHeight);
    const int range = fullHeight - logicalH;
    if (maxScroll)
        *maxScroll = range;
    scroll = qBound(0, scroll, range);
    if (checks)
        checks->clear();
    const int h = qRound(logicalH / k);
    const QSize pixels(qRound(logicalW * dpr), qRound(logicalH * dpr));
    QImage raster(w, h, QImage::Format_ARGB32_Premultiplied);
    raster.fill(Qt::transparent);
    QPainter p(&raster);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    p.setClipPath(edge(skin, raster.size(), false));
    if (note.value("id").toInt() > 0)
        p.setClipPath(edge(skin, raster.size(), true), Qt::IntersectClip);
    stockTexture(p, skin, w, h, theme.stock);
    std::unique_ptr<Slice> slice;
    if (cache && range) {
        // Prefetch half a viewport on each side, never a raster as tall as the full note.
        const int first = qMax(0, scroll - logicalH / 2), last = qMin(range, scroll + logicalH / 2);
        p.end();
        slice.reset(new Slice{{}, {}, note, {}, next, maxHeight, range, first, last, sheetHeight, dpr});
        slice->stock = raster.scaled(pixels, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        raster = QImage(w, h + qRound((last - first) / k), QImage::Format_ARGB32_Premultiplied);
        raster.fill(Qt::transparent);
        p.begin(&raster);
        p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
        p.setClipRect(raster.rect());
        p.translate(0, -first / k);
    } else {
        p.translate(0, -scroll / k);
    }
    pattern(p, index, w, sheetHeight);
    if (classic) {
        stamp(p, skin, s.titleY, w, ink);
        rule(p, s, s.top + meta, w, skin == 3, ink);
        rule(p, s, s.bottom + shift, w, skin == 3, ink);
    }
    const int contentWidth = w - page.left - page.right;
    if (meta) {
        auto when = QDateTime::fromString(note.value("created").toString(), Qt::ISODate).toLocalTime();
        const QString serial = id ? QString("%1").arg(id, 3, 10, QLatin1Char('0')) : "---";
        p.setPen(ink);
        p.setFont(fontAt("Consolas", classic ? 25 : qMin(27, contentWidth / 14)));
        const QRect info(page.left, classic ? s.top - 11 : footer, contentWidth, 34);
        p.drawText(info, Qt::AlignLeft | Qt::AlignVCenter, "No." + serial);
        p.drawText(info, Qt::AlignRight | Qt::AlignVCenter, when.toString("yyyy-MM-dd HH:mm"));
    }
    int lineNumber = 0;
    for (const auto &row : rows) {
        if (checks || slice) {
            const QRect box = QTransform::fromScale(k, k).mapRect(row.check).toAlignedRect();
            if (slice)
                slice->checks.append(box);
            else
                checks->append(box.isValid() ? box.translated(0, -scroll) : QRect());
        }
        ++lineNumber;
        const int mid = row.top + qRound(step / 2.);
        if (mode == Focus && !row.title) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, row.done ? 79 : 157));
            p.drawRoundedRect(QRectF(28, row.top - 8, w - 56, row.bottom - row.top + 16), 19, 19);
        } else if (mode == Night) {
            p.setPen(QPen(accent, 2));
            if (lineNumber > 1)
                p.drawLine(37, rows[lineNumber - 2].top + qRound(step / 2.) + 9, 37, mid - 10);
            p.setPen(Qt::NoPen);
            p.setBrush(accent);
            p.drawPolygon(QPolygon{{37, mid - 13}, {42, mid - 4}, {49, mid}, {42, mid + 4},
                                   {37, mid + 13}, {32, mid + 4}, {25, mid}, {32, mid - 4}});
        } else if (mode == Console) {
            p.setPen(accent);
            p.setFont(fontAt("Consolas", 24));
            p.drawText(QRect(26, mid - 21, 51, 42), Qt::AlignRight | Qt::AlignVCenter,
                       QString("%1").arg(lineNumber, 2, 10, QLatin1Char('0')));
        } else if (row.title && (mode == Letter || mode == Notebook || mode == Postcard || mode == Ticket ||
                                 mode == Invitation || mode == Washi || mode == Parcel)) {
            const int underline = row.bottom + 4;
            if (mode == Letter || mode == Notebook) {
                const int length = qRound(row.layout->lineAt(0).naturalTextWidth());
                p.save();
                p.setOpacity(.51);
                p.fillRect(page.left - 3, underline - 20, length + 9, 17, accent);
                p.restore();
            } else {
                p.setPen(QPen(accent, mode == Parcel ? 5 : 2));
                p.drawLine(page.left, underline, w - page.right, underline);
            }
        }
        if (row.check.isValid())
            mark(p, row.check, ink, row.circle, row.done);
        p.setPen(ink);
        row.layout->draw(&p, {});
    }
    if (!classic)
        details(p, mode, theme, w, sheetHeight, done, tasks, bars);
    const int number = id ? id : next;
    if (mode == Cafe && tasks) {
        const int rail = bars ? contentWidth / 2 - 12 : contentWidth;
        const int cy = barcodeY + (bars ? 23 : 4);
        if (tasks <= 6) {
            p.setPen(QPen(ink, 2.5, Qt::DotLine));
            for (int i = 0; i < tasks; ++i) {
                const int cx = page.left + 16 + i * qMin(46, rail / tasks);
                p.setBrush(i < done ? accent : QColor(255, 255, 255, 115));
                p.drawEllipse(QPoint(cx, cy), 15, 15);
                if (i < done) {
                    p.save();
                    p.setPen(QPen(Qt::white, 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                    p.drawPolyline(QPolygon{{cx - 7, cy}, {cx - 1, cy + 5}, {cx + 7, cy - 5}});
                    p.restore();
                }
            }
        } else {
            p.setPen(ink);
            p.setFont(fontAt("Consolas", 27));
            p.drawText(QRect(page.left, cy - 19, rail, 38), Qt::AlignVCenter, QString("%1 / %2").arg(done).arg(tasks));
        }
    }
    if (bars) {
        if (classic) {
            barcode(p, s, s.barY + shift, w, number, ink);
        } else if (mode == Ticket) {
            p.save();
            p.translate(w - 30, 91);
            p.rotate(90);
            codeIn(p, s, {0, 0, qMin(456, sheetHeight - 132), 56}, number, QColor(theme.stock));
            p.restore();
        } else if (mode == Photo) {
            codeIn(p, s, {31, sheetHeight - 74, w / 2, 36}, number, QColor(theme.ink));
        } else {
            int length = mode == Parcel ? contentWidth : contentWidth * 3 / 5;
            int start = page.left;
            if (mode == Cafe || mode == Postcard || mode == Console) {
                length = contentWidth / 2;
                start = w - page.right - length;
            } else if (mode == Washi || mode == Invitation) {
                start += (contentWidth - length) / 2;
            }
            codeIn(p, s, {start, barcodeY, length, page.barHeight}, number, ink);
        }
    }
    if (slice) {
        p.end();
        const auto size = pixels + QSize(0, qRound((slice->last - slice->first) * dpr));
        slice->content = raster.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const auto bytes = slice->stock.sizeInBytes() + slice->content.sizeInBytes();
        cache->key = slice->stock.cacheKey();
        const auto frame = viewport(*slice);
        slices.insert(cache->key, slice.release(), bytes);
        return frame;
    }
    cutouts(p, mode, w, sheetHeight, qRound(scroll / k), h);
    p.end();
    auto out = QPixmap::fromImage(raster.scaled(pixels, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    out.setDevicePixelRatio(dpr);
    return out;
}
