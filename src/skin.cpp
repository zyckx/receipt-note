#include "ui.h"
#include <QPainterPath>
#include "skinart.h"
#include <QPixmapCache>
#include <QLinearGradient>
#include <cmath>

void drawDeviceKey(QPainter &p, QRectF r, int skin, int slot, const QString &icon, const QString &text,
                   bool down, bool hover);

const Skin &skinAt(int i) {
    static const Skin skins[] = {
        {"#f8f4ed", "#e5dfd4", "#262524", "#dcdfd8", "#22211f", "#ff641c", "#241b15", "#f5f2eb", "德系工业"},
        {"#fff3dd", "#ecdbbf", "#57351e", "#f6eedf", "#412919", "#c36f50", "#fff0cd", "#faf2e2", "日系文具"},
        {"#fefefe", "#c6c7cb", "#28292c", "#f8f9fa", "#252628", "#343537", "#fcfcfc", "#f9fafb", "银铝极简"},
        {"#514e4b", "#2a2928", "#e8d8bc", "#1c140d", "#ffbe1d", "#dc841e", "#fff2ca", "#302f2e", "复古电子"},
        {"#90c8bb", "#71aaa2", "#224841", "#ebeada", "#263e32", "#b64531", "#fff9ee", "#eff6f2", "海盐电台"},
        {"#b9adf5", "#9a8acc", "#393355", "#cdeedc", "#173638", "#674db7", "#ffffff", "#f3f1fc", "像素掌机"},
        {"#efac37", "#d59537", "#352d24", "#dce2ba", "#1c2b20", "#9e4d08", "#ffedca", "#f6f3e9", "户外机能"},
        {"#923d3d", "#773637", "#452c26", "#fdf6e6", "#352827", "#963736", "#fff7dc", "#f8f2e9", "打字机"},
        {"#ffcb48", "#e9a51b", "#442916", "#fff9e9", "#412716", "#a43f17", "#fffaf2", "#fff8e5", "奶龙"}};
    static_assert(std::size(skins) == skinCount);
    return skins[i];
}

QColor bodyColor(const QString &body, QColor original) {
    static const QHash<QString, QColor> colors = {{"snow", "#ffffff"},     {"black", "#222323"},
                                                  {"mint", "#75cfac"},     {"pink", "#f7a7b5"},
                                                  {"lavender", "#b397ed"}, {"yellow", "#fed571"}};
    return colors.value(body, original);
}

namespace {
QPixmap caps(int skin) {
    const auto path = QString(":/skins/keys%1.png").arg(skin);
    QPixmap pix;
    if (!QPixmapCache::find(path, &pix)) {
        pix.load(path);
        QPixmapCache::insert(path, pix);
    }
    return pix;
}

QImage surface(int skin, int width) {
    QImage source(QString(":/skins/body%1.png").arg(skin));
    if (width == 334)
        return source;
    const auto &a = art[skin];
    const int extra = qRound((width - 334) / a.scale());
    QImage wide(source.width() + extra, source.height(), QImage::Format_ARGB32_Premultiplied);
    QPainter p(&wide);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    // Repeat only unoccupied material, never stretch type, circles or corner bevels.
    int top = 0;
    auto band = [&](int bottom, int split, int repeat) {
        int x = split - a.shell.x(), h = bottom - top;
        p.drawImage(0, top, source, 0, top, x, h);
        for (int n = 0; n < extra; n += repeat)
            p.drawImage(x + n, top, source, x - repeat, top, qMin(repeat, extra - n), h);
        p.drawImage(x + extra, top, source, x, top, source.width() - x, h);
        top = bottom;
    };
    band(qMax(a.screen.y(), a.serial.bottom() + 21) - a.shell.y(), a.splitHeader, skin == 3 ? 15 : 46);
    band(a.key[0].y() - a.shell.y() - 13, 690, skin == 3 ? 102 : 35);
    band(a.blade.y() - a.shell.y() - 23, a.splitKeys, skin == 0 ? 7 : 19);
    band(source.height(), 570, 94);
    return wide;
}

void shadow(QPainter &p, QRectF r, qreal radius, qreal drop, qreal blur, int opacity) {
    p.save();
    p.setPen(Qt::NoPen);
    for (int i = 12; i >= -12; --i) {
        const qreal t = i / 12., b = blur * t;
        p.setBrush(QColor(20, 15, 12, qRound(opacity * std::exp(-3. * t * t) / 12.)));
        auto curve = qMax(0., radius + b);
        p.drawRoundedRect(r.translated(drop * .21, drop).adjusted(-b, -b, b, b), curve, curve);
    }
    p.restore();
}
} // namespace

QPixmap machine(int index, int w, int serial, qreal dpr, const QString &body) {
    const auto &a = art[index];
    const QRectF r(12, 10, w, a.shell.height() * a.scale());
    auto cacheKey = QString("housing/%1/%2/%3/%4").arg(index).arg(w).arg(dpr).arg(body);
    const auto id = QString("No.%1").arg(serial, 3, 10, QLatin1Char('0'));
    if (index >= Radio)
        cacheKey += id;
    QPixmap result;
    if (!QPixmapCache::find(cacheKey, &result)) {
        result = QPixmap(qRound((w + 24) * dpr), qRound(SkinArt::canvasHeight * dpr));
        result.setDevicePixelRatio(dpr);
        result.fill(Qt::transparent);
        QPainter p(&result);
        p.setRenderHint(QPainter::Antialiasing);
        if (index >= Radio) {
            p.translate(r.topLeft());
            drawDevice(p, index, w, bodyColor(body, skinAt(index).top), id);
            p.end();
            QPixmapCache::insert(cacheKey, result);
            return result;
        }
        const qreal radius = index == 3 ? 36 : a.radius * a.scale();
        shadow(p, r.adjusted(4, 5, -6, -1), radius, 8, 15, 91);
        shadow(p, r.adjusted(2, 6, -3, -1), radius, 2.5, 6, 98);
        const auto texture = surface(index, w);
        QImage layer = texture.scaled(qRound(w * dpr), qRound(r.height() * dpr), Qt::IgnoreAspectRatio,
                                      Qt::SmoothTransformation);
        layer.setDevicePixelRatio(dpr);
        auto color = bodyColor(body);
        if (color.isValid()) {
            QPainter tint(&layer);
            tint.setRenderHint(QPainter::Antialiasing);
            tint.translate(-r.topLeft());
            QPainterPath mask;
            mask.addRect(r);
            auto screen = a.map(a.screen).adjusted(0, 0, w - 334, 0);
            const qreal corner = std::array{4, 10, 29, 9}[index];
            mask.addRoundedRect(screen, corner, corner);
            const QRect rail[] = {
                {114, 697, 894, 44}, {181, 718, 753, 24}, {139, 725, 838, 15}, {109, 697, 900, 91}};
            mask.addRoundedRect(a.map(rail[index]).adjusted(0, 0, w - 334, 0), 4, 4);
            color.setAlpha(index == 3 ? 40 : 92);
            tint.setCompositionMode(QPainter::CompositionMode_SourceAtop);
            tint.fillPath(mask, color);
        }
        p.drawImage(r.topLeft(), layer);
        p.end();
        QPixmapCache::insert(cacheKey, result);
    }
    if (index >= Radio)
        return result;
    QPainter p(&result);
    auto box = a.map(a.serial, w - 334);
    QPainterPath digits;
    digits.addText(0, 0, face(42, QFont::DemiBold, index == 2 ? "Segoe UI" : "Consolas"), id);
    const auto bounds = digits.boundingRect();
    const qreal height = a.scale() * std::array{16, 17, 19, 16}[index];
    const qreal width = qMin(box.width(), a.scale() * std::array{79, 84, 85, 68}[index] * id.size() / 6.);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(box.center());
    p.scale(width / bounds.width(), height / bounds.height());
    p.translate(-bounds.center());
    p.fillPath(digits, skinAt(index).ink);
    return result;
}

void drawKey(QPainter &p, QRectF r, int skin, int slot, const QString &icon, const QString &text, bool down,
             bool hover) {
    if (skin >= Radio)
        return drawDeviceKey(p, r, skin, slot, icon, text, down, hover);
    const auto &a = art[skin];
    const auto &s = skinAt(skin);
    static const QStringList legends = {"settings", "list", "archive", "stack", "print", "minus", "power"};
    const bool action = slot == 4;
    const bool split = action && r.width() < a.cap(4, 334).width() * .75;
    const bool original =
        icon == legends[slot] && !split && (!action || text.isEmpty() || (skin != 0 && text == "打印"));
    const bool flat = (skin == 2 && slot < 4) || (slot >= 5 && skin != 1 && !(skin == 3 && slot == 6));
    const bool pill = skin == 1 || (skin == 2 && action);
    const qreal radius = pill ? r.height() * .5 : flat ? 4. : a.capRadius * a.scale();
    const auto key = a.key[slot];
    QRectF src(key.x() - a.shell.x(),
               (slot >= 5  ? 2
                : original ? 0
                           : 1) *
                   SkinArt::rowHeight,
               key.width(), key.height());
    const auto sheet = caps(skin);
    p.save();
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.setPen(Qt::NoPen);
    if (down && !flat) {
        p.setBrush(QColor(29, 19, 12, 165));
        p.drawRoundedRect(r, radius, radius);
        r.adjust(.45, skin == 1 ? 2.15 : 1.8, -.45, -.1);
    }
    if (!flat) {
        QPainterPath clip;
        clip.addRoundedRect(r, radius, radius);
        p.setClipPath(clip, Qt::IntersectClip);
    }
    if (split) {
        const bool cancel = icon.isEmpty() || icon == "close";
        const qreal edge = qMin(r.width() * .48, r.height() * .48);
        const qreal border = edge / a.scale();
        if (cancel) {
            QLinearGradient g(r.topLeft(), r.bottomLeft());
            g.setColorAt(0, s.top);
            g.setColorAt(1, s.bottom);
            p.fillRect(r, g);
        } else {
            p.drawPixmap(QRectF(r.x(), r.y(), edge, r.height()), sheet,
                         QRectF(src.x(), src.y(), border, src.height()));
            p.drawPixmap(r.adjusted(edge, 0, -edge, 0), sheet, src.adjusted(border, 0, -border, 0));
            p.drawPixmap(QRectF(r.right() - edge, r.y(), edge, r.height()), sheet,
                         QRectF(src.right() - border, src.y(), border, src.height()));
        }
    } else if (!flat || slot < 5) {
        // Area-filter the stamped symbols at the active display scale before compositing.
        const auto dpr = p.device()->devicePixelRatioF();
        const auto size = (r.size() * dpr).toSize();
        const auto keyId = QString("cap/%1/%2/%3/%4/%5").arg(skin).arg(slot).arg(original).arg(dpr).arg(down);
        QPixmap stamp;
        if (!QPixmapCache::find(keyId, &stamp)) {
            stamp = sheet.copy(src.toRect()).scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            stamp.setDevicePixelRatio(dpr);
            QPixmapCache::insert(keyId, stamp);
        }
        p.drawPixmap(r.topLeft(), stamp);
    }
    if (!original) {
        const QColor ink = action && !icon.isEmpty() && icon != "close" ? s.accentText : s.ink;
        QFont f = face(action && !split ? 12 : 10, QFont::DemiBold);
        int side = skin == 1 && action ? 18 : 17;
        int tw = QFontMetrics(f).horizontalAdvance(text);
        int gap = text.isEmpty() || icon.isEmpty() ? 0 : 6;
        if (!text.isEmpty() && tw + gap + (icon.isEmpty() ? 0 : side) > r.width() - 4) {
            if (!icon.isEmpty())
                side = 0;
            f.setPixelSize(10);
            tw = QFontMetrics(f).horizontalAdvance(text);
            gap = 0;
        }
        if (icon.isEmpty())
            side = 0;
        auto mid = r.center() + QPointF(0, flat ? 0 : -.5);
        auto x = mid.x() - (tw + gap + side) / 2.;
        if (side)
            symbol(icon, ink).paint(&p, QRect(qRound(x), qRound(mid.y() - side / 2.), side, side));
        if (!text.isEmpty()) {
            p.setFont(f);
            p.setPen(ink);
            p.drawText(QRectF(x + side + gap - 1, mid.y() - 10, tw + 2, 20), Qt::AlignCenter, text);
        }
    }
    if (down || hover) {
        p.setPen(Qt::NoPen);
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0, down   ? QColor(12, 8, 5, 74)
                        : flat ? QColor(120, 120, 120, 33)
                               : QColor(255, 255, 255, 36));
        g.setColorAt(.45, down   ? QColor(12, 8, 5, 30)
                          : flat ? QColor(120, 120, 120, 25)
                                 : QColor(255, 255, 255, 14));
        g.setColorAt(1, down ? QColor(12, 8, 5, 17) : QColor(255, 255, 255, 3));
        p.setBrush(g);
        p.drawRoundedRect(r, radius, radius);
    }
    p.restore();
}

void drawCutter(QPainter &p, QRectF r, int skin, bool down) {
    const auto &a = art[skin];
    const auto size = a.map(a.blade).size();
    QRectF tab(r.center().x() - size.width() * .5, r.center().y() - size.height() * .5, size.width(),
               size.height());
    p.save();
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    if (down)
        tab.translate(0, .9);
    shadow(p, tab.adjusted(1, .5, -1, -1), skin == 1 ? 8 : 3, down ? 1 : 3, down ? 2 : 4, 135);
    if (skin < Radio) {
        p.drawPixmap(tab, caps(skin), QRectF(QPointF(0, 2 * SkinArt::rowHeight), a.blade.size()));
    } else {
        const QColor metal(std::array{0xd6ae6e, 0x8675c0, 0xffb82f, 0xd6b379, 0xf6c459}[skin - Radio]);
        QLinearGradient g(tab.topLeft(), tab.bottomLeft());
        g.setColorAt(0, metal.lighter(155));
        g.setColorAt(.35, metal.lighter(114));
        g.setColorAt(.79, metal);
        g.setColorAt(1, metal.darker(156));
        p.setPen(QPen(QColor(44, 29, 20, 188), .9));
        p.setBrush(g);
        p.drawRoundedRect(tab, skin == Field ? 2 : 6, skin == Field ? 2 : 6);
        for (int i = -2; i <= 2; ++i) {
            const auto x = tab.center().x() + i * 3;
            p.setPen(QPen(metal.darker(165), 1));
            p.drawLine(QPointF(x, tab.top() + 4), QPointF(x, tab.bottom() - 4));
            p.setPen(QPen(metal.lighter(153), .8));
            p.drawLine(QPointF(x + 1, tab.top() + 4), QPointF(x + 1, tab.bottom() - 4));
        }
    }
    p.restore();
}
