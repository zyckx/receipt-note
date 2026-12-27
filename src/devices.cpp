#include "skinart.h"
#include "ui.h"
#include <QPainterPath>

void drawNaiwa(QPainter &p, int w, const QColor &body, const QString &serial, int laughMs);
void drawRadio(QPainter &p, int w, const QColor &body, const QString &serial);
void drawTypewriter(QPainter &p, int w, const QColor &body, const QString &serial);

namespace {
QLinearGradient finish(QRectF r, QColor top, QColor bottom) {
    QLinearGradient g(r.topLeft(), r.bottomLeft());
    g.setColorAt(0, top);
    g.setColorAt(1, bottom);
    return g;
}

void screen(QPainter &p, int skin, int w) {
    const bool game = skin == Handheld;
    const QRectF frame = art[skin].screen.adjusted(0, 0, w - 334, 0);
    const int radius = game ? 15 : 6;
    p.setPen(QPen(QColor(255, 255, 246, 152), 1.5));
    p.setBrush(finish(frame, 0x171520, 0x575659));
    p.drawRoundedRect(frame.translated(0, 1), radius, radius);
    p.setPen(QPen(QColor(0x181622), 1.5));
    p.setBrush(finish(frame, game ? 0x433f60 : 0x484847, 0x22202c));
    p.drawRoundedRect(frame, radius, radius);
    const QRectF glass = frame.adjusted(6, 6, -6, -6);
    const auto tint = skinAt(skin).display;
    auto lcd = finish(glass, tint.darker(145), tint.darker(103));
    lcd.setColorAt(.09, tint);
    lcd.setColorAt(.48, tint.lighter(104));
    p.setBrush(lcd);
    p.drawRoundedRect(glass, radius - 5, radius - 5);
    if (game) {
        for (int y = glass.y() + 4; y < glass.bottom() - 3; y += 3)
            p.fillRect(glass.x() + 3, y, glass.width() - 6, 1, QColor(39, 99, 73, 13));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 32));
    p.drawRoundedRect(glass.adjusted(2, 1, -2, -glass.height() * .56), radius - 6, radius - 6);
}

void handheld(QPainter &p, int w, const QColor &body, const QString &serial) {
    const QColor ink = body.lightness() < 120 ? 0xeeeaff : 0x443b68;
    const auto dark = body.darker(166);
    const int mid = w / 2;
    p.setPen(Qt::NoPen);
    for (int i = 9; i > 0; --i) {
        p.setBrush(QColor(22, 14, 34, 18 - i));
        p.drawRoundedRect(26 - i, 170, w - 52 + 2 * i, 78 + i, 19, 19);
    }
    const QRectF dock(20, 186, w - 40, 58);
    p.setPen(QPen(QColor(0x29243e), 1));
    p.setBrush(finish(dock, 0x6a628d, 0x28243e));
    p.drawRoundedRect(dock, 16, 16);
    p.fillRect(40, 236, w - 80, 1, QColor(255, 255, 255, 64));

    QPainterPath pad;
    pad.moveTo(78, 10);
    pad.cubicTo(28, -16, 9, 26, 3, 93);
    pad.cubicTo(-5, 149, 1, 204, 28, 204);
    pad.cubicTo(48, 204, 46, 184, 64, 198);
    pad.quadTo(79, 205, 100, 205);
    pad.lineTo(w - 100, 205);
    pad.quadTo(w - 79, 205, w - 64, 198);
    pad.cubicTo(w - 46, 184, w - 48, 204, w - 28, 204);
    pad.cubicTo(w - 1, 204, w + 5, 149, w - 3, 93);
    pad.cubicTo(w - 9, 26, w - 28, -16, w - 78, 10);
    pad.closeSubpath();
    p.fillPath(pad.translated(0, 8), QColor(26, 18, 48, 88));
    p.fillPath(pad.translated(0, 5), dark.darker(145));
    p.fillPath(pad.translated(0, 3), dark);
    auto plastic = finish(pad.boundingRect(), body.lighter(140), body.darker(125));
    plastic.setColorAt(.12, body.lighter(112));
    plastic.setColorAt(.6, body);
    plastic.setColorAt(.94, body.darker(108));
    p.fillPath(pad, plastic);
    p.save();
    p.setClipPath(pad);
    p.strokePath(pad, QPen(QColor(33, 22, 77, 80), 3));
    p.strokePath(pad.translated(0, 3), QPen(QColor(255, 255, 255, 125), 1.5));
    for (int x : {28, w - 28}) {
        QRadialGradient grip(x, 76, 115);
        grip.setColorAt(0, QColor(255, 255, 255, 95));
        grip.setColorAt(.56, Qt::transparent);
        grip.setColorAt(.81, QColor(42, 24, 86, 40));
        grip.setColorAt(1, Qt::transparent);
        p.fillPath(pad, grip);
        const int key = x == 28 ? 0 : 2;
        auto center = [&](int i) {
            return art[Handheld].cap(i, w).center() - QPointF(12, 10);
        };
        const auto start = center(key), end = center(key + 1);
        p.setPen(QPen(QColor(255, 255, 255, 115), 43, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(start + QPointF(0, 1), end + QPointF(0, 1));
        p.setPen(QPen(dark, 43, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(start, end);
        p.setPen(QPen(body.darker(115), 40, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(start + QPointF(0, 1), end + QPointF(0, 1));
        p.setPen(QPen(dark, 2.6, Qt::SolidLine, Qt::RoundCap));
        for (int i = -2; i <= 2; ++i)
            p.drawLine(x + 5 * i - 2, 170 - i * 2, x + 5 * i + 1, 159 - i * 2);
    }
    p.restore();
    screen(p, Handheld, w);
    p.setFont(face(12, QFont::Bold, "Consolas"));
    p.setPen(ink);
    p.drawText(QRect(mid - 56, 14, 112, 18), Qt::AlignCenter, "RECEIPT NOTE");
    p.setFont(face(10, QFont::Bold, "Consolas"));
    p.drawText(QRect(w - 108, 14, 64, 18), Qt::AlignCenter, serial);
    // An 8-bit heart in the status strip.
    for (int y = 0; y < 6; ++y) {
        const int row = std::array{54, 127, 127, 62, 28, 8}[y];
        for (int x = 0; x < 7; ++x)
            if (row & (1 << x))
                p.fillRect(57 + x * 2, 17 + y * 2, 2, 2, QColor(0xe63470));
    }
    for (int i = 0; i < 3; ++i)
        p.fillRect(77 + i * 5, 25 - i * 3, 3, 4 + i * 3, ink);
}

void field(QPainter &p, int w, const QColor &body, const QString &serial) {
    const QColor rubber(0x232526);
    const auto edge = body.darker(163);
    const int mid = w / 2;
    QPainterPath handle;
    handle.addRoundedRect(mid - 90, 0, 180, 58, 14, 14);
    handle.addRoundedRect(mid - 74, 12, 148, 40, 6, 6);
    p.fillPath(handle.translated(0, 3), rubber);
    p.fillPath(handle, finish(handle.boundingRect(), 0x585a59, 0x191c1c));
    for (int x = mid - 60; x <= mid + 60; x += 6) {
        p.fillRect(x, 1, 2, 10, rubber);
        p.fillRect(x + 2, 1, 1, 10, QColor(255, 255, 255, 72));
    }
    QPainterPath shell;
    shell.addPolygon(QPolygon{{21, 28}, {w - 21, 28}, {w - 3, 46}, {w - 3, 226},
                              {w - 21, 244}, {21, 244}, {3, 226}, {3, 46}});
    shell.closeSubpath();
    p.setPen(Qt::NoPen);
    for (int i = 8; i > 0; --i) {
        p.setBrush(QColor(28, 20, 10, 20 - i));
        p.drawRoundedRect(13 - i, 178, w - 26 + 2 * i, 74 + i, 20, 20);
    }
    auto paint = finish(shell.boundingRect(), body.lighter(143), body.darker(153));
    paint.setColorAt(.04, body.lighter(112));
    paint.setColorAt(.55, body);
    paint.setColorAt(.84, body.darker(107));
    p.fillPath(shell.translated(0, 5), rubber);
    p.fillPath(shell, paint);
    p.strokePath(shell, QPen(edge, 1.5));
    for (int side : {0, 1}) {
        p.save();
        if (side) {
            p.translate(w, 0);
            p.scale(-1, 1);
        }
        p.setPen(QPen(rubber, 1));
        p.setBrush(finish(QRectF(0, 26, 0, 47), 0x535453, 0x1c1d1d));
        p.drawPolygon(QPolygon{{0, 47}, {20, 26}, {56, 26}, {62, 32}, {57, 37},
                               {23, 37}, {11, 51}, {11, 79}, {0, 73}});
        p.setPen(Qt::NoPen);
        p.setBrush(rubber);
        p.drawPolygon(QPolygon{{0, 233}, {0, 184}, {11, 178}, {11, 205}, {20, 209}, {57, 243}, {53, 249}, {16, 249}});
        for (int y = 83; y < 178; y += 8) {
            p.fillRect(2, y, 7, 4, edge);
            p.fillRect(2, y + 4, 7, 1, body.lighter(140));
        }
        for (int y : {50, 232}) {
            p.setPen(QPen(rubber, 1));
            p.setBrush(QColor(0x86857b));
            p.drawEllipse(QPoint(6, y), 3, 3);
            p.drawLine(5, y + 1, 7, y - 1);
        }
        p.restore();
    }
    p.setPen(QPen(edge, 1.5));
    p.setBrush(QColor(0x262929));
    p.drawRoundedRect(14, 40, 44, 164, 6, 6);
    screen(p, Field, w);
    p.setPen(body.lightness() < 120 ? QColor(0xfff4c7) : rubber);
    p.setFont(face(10, QFont::Black, "Consolas"));
    p.drawText(QRect(70, 30, 116, 16), Qt::AlignVCenter, "RECEIPT NOTE");
    p.drawText(QRect(w - 125, 30, 60, 16), Qt::AlignCenter, serial);
    p.setPen(Qt::NoPen);
    p.setBrush(rubber);
    for (int x = 153; x < w - 171; x += 8)
        p.drawPolygon(QPolygon{{x - 3, 198}, {x + 3, 175}, {x + 7, 175}, {x + 1, 198}});
    p.setBrush(finish(QRectF(0, 208, 0, 37), 0x4b4c4a, 0x1d1e1e));
    p.drawRoundedRect(11, 208, w - 22, 35, 6, 6);
    p.fillRect(17, 209, w - 34, 1, QColor(255, 255, 255, 87));
}
} // namespace

void drawDevice(QPainter &p, int skin, int w, const QColor &body, const QString &serial, int laughMs) {
    switch (skin) {
    case Radio: drawRadio(p, w, body, serial); break;
    case Handheld: handheld(p, w, body, serial); break;
    case Field: field(p, w, body, serial); break;
    case Typewriter: drawTypewriter(p, w, body, serial); break;
    case Naiwa: drawNaiwa(p, w, body, serial, laughMs); break;
    }
    const auto &blade = art[skin].blade;
    const int x = blade.x() + 2;
    const int y = blade.y() + blade.height() / 2;
    const QRectF rail(x, y - 6, w - x * 2, 12);
    p.setPen(QPen(QColor(255, 249, 238, 130), 1.2));
    p.setBrush(finish(rail, 0x0c0b0e, 0x3a3734));
    p.drawRoundedRect(rail, 6, 6);
    p.setPen(QPen(QColor(0x100f11), 1));
    p.drawRoundedRect(rail.translated(0, -1), 6, 6);
    p.fillRect(x + 5, y + 1, w - 2 * x - 10, 3, QColor(0x08080a));
}

void drawDeviceKey(QPainter &p, QRectF r, int skin, int slot, const QString &icon, const QString &text,
                   bool down, bool hover) {
    p.save();
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    const bool action = slot == 4, small = slot >= 5;
    const bool split = action && r.width() < art[skin].key[4].width() * .75;
    const bool brass = skin == Typewriter && !action;
    const qreal radius = small && skin == Radio ? 11 : art[skin].capRadius;
    QColor cap, ink;
    if (skin == Radio) {
        const bool coral = action && !icon.isEmpty();
        cap = coral ? 0xe35238 : 0xf9edcf;
        ink = coral ? 0xfff9e7 : 0x373429;
    } else if (skin == Handheld) {
        cap = std::array{0x564c7a, 0x564c7a, 0xdf3d79, 0xffc04d, 0x6350ba, 0x5c537d, 0x5c537d}[slot];
        ink = slot == 3 ? 0x442e38 : 0xffffff;
    } else if (skin == Field) {
        cap = action ? 0x282b2b : 0x434749;
        ink = action ? 0xffcf64 : 0xfffbef;
    } else if (skin == Naiwa) {
        cap = action ? 0xd8442e : small ? 0x704936 : 0xffedb1;
        ink = action || small ? 0xfffbe5 : 0x422011;
    } else {
        cap = action ? 0xf3e0b9 : 0x2f2926;
        ink = action ? 0x352a25 : 0xffefd2;
    }
    if (hover)
        cap = cap.lighter(112);
    const qreal curve = brass ? r.height() * .5 : radius;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(16, 11, 12, 100));
    p.drawRoundedRect(r.adjusted(0, 1, 0, 1.7), curve, curve);
    p.setPen(QPen(QColor(22, 16, 14, 204), .95));
    p.setBrush(cap.darker(175));
    p.drawRoundedRect(r.adjusted(.5, 0, -.5, -.4), curve, curve);
    r.adjust(1, down ? 2.6 : .5, -1, down ? -1 : -3);
    if (brass) {
        auto rim = finish(r, 0xffedbe, 0x9b703e);
        rim.setColorAt(.44, 0xad844e);
        rim.setColorAt(.84, 0xfad69b);
        p.setBrush(rim);
        p.drawEllipse(r);
        r.adjust(2, 2, -2, -2);
    }
    auto glaze = finish(r, cap.lighter(136), cap.darker(126));
    glaze.setColorAt(.17, cap.lighter(110));
    glaze.setColorAt(.72, cap);
    p.setBrush(glaze);
    p.setPen(QPen(QColor(255, 255, 255, 86), .8));
    p.drawRoundedRect(r, curve, curve);
    const int side = icon.isEmpty() ? 0 : small ? 13 : 18;
    const int gap = text.isEmpty() || !side ? 0 : 6;
    if (!text.isEmpty()) {
        QFont font = face(split ? 10 : 13, QFont::DemiBold);
        if (QFontMetrics(font).horizontalAdvance(text) + side + gap > r.width() - 6)
            font.setPixelSize(9);
        p.setFont(font);
    }
    const int tw = p.fontMetrics().horizontalAdvance(text);
    const qreal x = r.center().x() - (side + gap + tw) / 2.;
    if (side)
        symbol(icon, ink).paint(&p, QRect(qRound(x), qRound(r.center().y() - side / 2.), side, side));
    if (!text.isEmpty()) {
        p.setPen(ink);
        p.drawText(QRectF(x + side + gap - 1, r.top(), tw + 2, r.height()), Qt::AlignCenter, text);
    }
    p.restore();
}
