#include "paper.h"
#include "model.h"
#include "skinart.h"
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

void stockTexture(QPainter &p, int skin, int w, int h, const QColor &tint) {
    const QPixmap paper(QString(":/skins/paper%1.png").arg(skin));
    const int sh = stocks[skin].height, sw = stocks[skin].width;
    // The slot shadow appears only once, even on a long, scrollable receipt.
    p.drawPixmap(QRect(0, 0, w, 20), paper, QRect(0, 0, sw, 20));
    for (int y = 20; y < h; y += sh - 20)
        p.drawPixmap(QRect(0, y, w, sh - 20), paper, QRect(0, 20, sw, sh - 20));
    if (tint.isValid()) {
        p.save();
        p.setCompositionMode(QPainter::CompositionMode_Multiply);
        p.fillRect(0, 0, w, h, tint);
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
    if (display && skin == 3) {
        const QString variant = language == "ja" ? "ja" : language == "zh-TW" ? "zh_tw" : "zh_hans";
        return fontAt(embeddedFont("fusion-pixel-12px-proportional-" + variant + ".otf"), px, .9);
    }
    const auto spacing = display ? std::array{.05, .4, .1, 0.} : std::array{.65, .85, .7, 1.25};
    QFont font = fontAt(language == "ja"      ? "Yu Gothic UI"
                        : language == "zh-TW" ? "Microsoft JhengHei UI"
                                              : "Microsoft YaHei UI",
                        px, spacing[skin]);
    font.setHintingPreference(QFont::PreferNoHinting);
    return font;
}

int Paper::width(int skin, const QString &size) {
    return qRound(stocks[skin].width * art[skin].scale()) + Model::paperWidth(size) - Model::paperWidth("s");
}

QPainterPath Paper::tornTop(int skin, QSizeF size) {
    const qreal k = art[skin].scale();
    return QTransform::fromScale(k, k).map(edge(skin, size / k, true));
}

void Paper::shadow(QPainter &p, QSizeF size, int skin) {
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

QPair<QColor, QColor> Paper::colors(const QString &paper, QRgb defaultInk) {
    static const QHash<QString, QColor> papers{{"ivory", 0xf7efdf},    {"mint", 0xe6f5ed},
                                               {"yellow", 0xfff4ce},   {"pink-blue", 0xffe9f1},
                                               {"blue-red", 0xe9f5ff}, {"purple-mint", 0x604a76}};
    static const QHash<QString, QColor> inks{
        {"pink-blue", 0x234b85}, {"blue-red", 0x982f3e}, {"purple-mint", 0xb8f3d8}};
    return {papers.value(paper), inks.value(paper, defaultInk)};
}

QPixmap Paper::render(const QJsonObject &note, int next, qreal dpr, QList<QRect> *checks, int scroll,
                      int *maxScroll, int maxHeight) {
    const int skin = note.value("skin").toInt();
    const auto &s = stocks[skin];
    const auto [tint, ink] = colors(note.value("paper").toString(), s.ink);
    const QString type = note.value("font").toString("mono");
    const bool thermal = type == "mono", typewriter = type == "type";
    const auto size = note.value("textSize").toString();
    const int px = s.font + (size == "small" ? -5 : size == "large" ? 6 : 0);
    const qreal step = s.leading * px / s.font;
    const int logicalW = width(skin, note.value("size").toString());
    const qreal k = art[skin].scale();
    const int w = qRound(logicalW / k);
    const int id = note.value("id").toInt(note.value("sourceId").toInt());
    const int meta = note.value("date").toBool() ? 41 : 0;
    const bool bars = note.value("barcode").toBool(true);
    QFont normal = thermal ? typeface(skin, px, note.value("language").toString(), false)
                           : fontAt(typewriter ? "Courier New" : "Microsoft YaHei UI", px);
    normal.setHintingPreference(QFont::PreferNoHinting);

    struct Row {
        std::unique_ptr<QTextLayout> layout;
        QRectF check;
        bool circle, done;
    };
    std::vector<Row> rows;
    const auto lines = note.value("lines").toArray();
    rows.reserve(lines.size());
    qreal y = s.first - s.leading * .5 + meta;
    for (const auto &v : lines) {
        const auto row = v.toObject();
        const bool hasCheck = row.value("check").isBool();
        const qreal box = s.checkSize * qreal(px) / s.font;
        const qreal x = s.inset + (hasCheck ? s.indent + box - s.checkSize : 0);
        const QRectF check = hasCheck ? QRectF(s.inset + 1, y + (step - box) * .5, box, box) : QRectF();
        QString text = row.value("text").toString();
        if (text.isEmpty())
            text = " ";
        auto layout = std::make_unique<QTextLayout>(text, normal);
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        option.setUseDesignMetrics(true);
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
                auto glyph = fontAt(embeddedFont("receipt-typewriter-cjk.otf"), qRound(.94 * px));
                glyph.setStretch(82);
                QTextCharFormat fmt;
                fmt.setFont(glyph);
                formats.append({int(m.capturedStart()), int(m.capturedLength()), fmt});
            }
            layout->setFormats(formats);
        }
        layout->beginLayout();
        for (auto line = layout->createLine(); line.isValid(); line = layout->createLine()) {
            line.setLineWidth(w - x - s.inset);
            line.setPosition({x, y + (step - line.height()) * .5});
            y += step;
        }
        layout->endLayout();
        rows.push_back(
            {std::move(layout), check, row.value("shape") == "circle", row.value("check").toBool()});
    }
    const int shift = qRound(y - s.first - 3.5 * s.leading);
    const int fullHeight = qRound((s.height + shift - (bars ? 0 : s.barH + 26)) * k);
    const int logicalH = qMin(fullHeight, maxHeight);
    const int range = fullHeight - logicalH;
    if (maxScroll)
        *maxScroll = range;
    scroll = qBound(0, scroll, range);
    if (checks)
        checks->clear();
    const int h = qRound(logicalH / k);
    QImage raster(w, h, QImage::Format_ARGB32_Premultiplied);
    raster.fill(Qt::transparent);
    QPainter p(&raster);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    p.setClipPath(edge(skin, raster.size(), false));
    if (note.value("id").toInt() > 0)
        p.setClipPath(edge(skin, raster.size(), true), Qt::IntersectClip);
    stockTexture(p, skin, w, h, tint);
    p.translate(0, -scroll / k);
    stamp(p, skin, s.titleY, w, ink);
    if (meta) {
        auto when = QDateTime::fromString(note.value("created").toString(), Qt::ISODate).toLocalTime();
        const QString serial = id ? QString("%1").arg(id, 3, 10, QLatin1Char('0')) : "---";
        p.setPen(ink);
        p.setFont(fontAt("Consolas", 25));
        const QRect info(s.inset, s.top - 11, w - 2 * s.inset, 34);
        p.drawText(info, Qt::AlignLeft | Qt::AlignVCenter, "No." + serial);
        p.drawText(info, Qt::AlignRight | Qt::AlignVCenter, when.toString("yyyy-MM-dd HH:mm"));
    }
    rule(p, s, s.top + meta, w, skin == 3, ink);
    rule(p, s, s.bottom + shift, w, skin == 3, ink);
    p.setPen(ink);
    for (const auto &row : rows) {
        if (checks)
            checks->append(
                row.check.isValid()
                    ? QTransform::fromScale(k, k).mapRect(row.check).translated(0, -scroll).toAlignedRect()
                    : QRect());
        if (row.check.isValid())
            mark(p, row.check, ink, row.circle, row.done);
        row.layout->draw(&p, {});
    }
    if (bars)
        barcode(p, s, s.barY + shift, w, id ? id : next, ink);
    if (range > 0) {
        p.resetTransform();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(ink.red(), ink.green(), ink.blue(), 90));
        const qreal thumb = qMax(18., (logicalH - 18.) * logicalH / fullHeight);
        p.drawRoundedRect(
            QRectF(w - 6. / k, (6 + (logicalH - 18. - thumb) * scroll / range) / k, 3. / k, thumb / k), 4, 4);
    }
    p.end();
    auto out = QPixmap::fromImage(raster.scaled(qRound(logicalW * dpr), qRound(logicalH * dpr),
                                                Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    out.setDevicePixelRatio(dpr);
    return out;
}
