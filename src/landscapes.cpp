#include "themes.h"
#include <QPainter>
#include <QPainterPath>

namespace {
QColor fade(QColor c, int alpha) {
    c.setAlpha(alpha);
    return c;
}

void disc(QPainter &p, qreal x, qreal y, qreal r, QColor color) {
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(QPointF(x, y), r, r);
}

void glint(QPainter &p, qreal x, qreal y, qreal size, QColor color) {
    p.save();
    p.translate(x, y);
    p.scale(size * .8, size);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(
        QPolygonF{{0, -1}, {.23, -.24}, {1, 0}, {.23, .24}, {0, 1}, {-.23, .24}, {-1, 0}, {-.23, -.24}});
    p.restore();
}

void cloud(QPainter &p, int x, int y, qreal size, QColor color = Qt::white) {
    p.save();
    p.translate(x, y);
    p.scale(size, size);
    p.setBrush(color);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(-40, -12, 80, 24, 12, 12);
    p.drawEllipse(-26, -21, 26, 26);
    p.drawEllipse(-9, -32, 34, 36);
    p.restore();
}

void fir(QPainter &p, int x, int y, qreal size, QColor color) {
    p.save();
    p.translate(x, y);
    p.scale(size, size);
    p.setBrush(color);
    p.setPen(Qt::NoPen);
    p.drawPolygon(QPolygon{{-3, 0}, {-3, -9}, {-24, -9}, {-12, -28}, {-19, -28}, {-9, -45}, {-14, -45},
                           {0, -73}, {14, -45}, {9, -45}, {19, -28}, {12, -28}, {24, -9}, {3, -9}, {3, 0}});
    p.restore();
}

void shape(QPainter &p, const QPolygon &points, QColor color) {
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(points);
}

void glow(QPainter &p, int x, int y, int radius, QColor color) {
    QRadialGradient g(x, y, radius);
    g.setColorAt(0, color);
    g.setColorAt(1, fade(color, 0));
    p.fillRect(x - radius, y - radius, 2 * radius, 2 * radius, g);
}

void hills(QPainter &p, int y, int rise, QColor color) {
    QPainterPath ridge;
    ridge.moveTo(0, y);
    ridge.cubicTo(134, y - rise, 214, y + rise, 327, y);
    ridge.cubicTo(430, y - rise, 495, y + rise / 2, 600, y - rise / 2);
    ridge.lineTo(600, 170);
    ridge.lineTo(0, 170);
    p.fillPath(ridge, color);
}

void birds(QPainter &p, int x, int y, QColor color) {
    p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (auto at : {QPoint(x, y), QPoint(x + 48, y - 19), QPoint(x + 73, y + 10)})
        p.drawPolyline(QPolygon{at, at + QPoint(12, 7), at + QPoint(24, -2)});
}

void ocean(QPainter &p, QColor light, QColor dark) {
    for (int i = 0; i < 3; ++i) {
        const int y = 110 + i * 23;
        QPainterPath wave;
        wave.moveTo(-5, y);
        for (int x = 0; x < 600; x += 150)
            wave.cubicTo(x + 33, y - 35, x + 102, y + 23, x + 150, y);
        wave.lineTo(605, 170);
        wave.lineTo(-5, 170);
        p.fillPath(wave, i == 0 ? light : i == 1 ? dark.lighter(132) : dark);
    }
    for (int i = 0; i < 19; ++i)
        p.fillRect((i * 83) % 583, 114 + i * 29 % 42, i * 11 % 31 + 7, 3, fade(Qt::white, 126));
}

void day(QPainter &p, int v, QColor paper, QColor accent, qreal stretch) {
    constexpr unsigned int sky[] = {0x65bfee, 0x8fdcfa, 0x7897b1, 0x88bed1,
                                    0xff985c, 0xba77b9, 0x52c0d2, 0x71b7c2};
    QLinearGradient wash(0, 0, 0, 143);
    wash.setColorAt(0, sky[v]);
    wash.setColorAt(1, v == 5 ? QColor(0xffbf83) : paper);
    p.fillRect(0, 0, 600, 166, wash);
    switch (v) {
    case 0: { // Balloon above the cloud bank
        cloud(p, 45, 90, 2.3, 0xefedff);
        cloud(p, 326, 109, 1.3);
        cloud(p, 581, 86, 2., 0xebf8ff);
        birds(p, 168, 62, 0x346890);
        p.save();
        p.translate(444, 62);
        p.scale(1 / stretch, 1);
        p.fillRect(-10, 46, 20, 14, QColor(0x9d563b));
        for (int i : {40, 25, 10}) {
            QPainterPath balloon;
            balloon.moveTo(-9, 40);
            balloon.cubicTo(-i, 9, -i * 1.6, -38, 0, -38);
            balloon.cubicTo(i * 1.6, -38, i, 9, 9, 40);
            p.fillPath(balloon, i == 25 ? QColor(0xfff4ce) : QColor(0xf45c48));
        }
        p.restore();
        for (int i = 0; i < 8; ++i)
            cloud(p, 82 * i, 163, 2.1 + i * 5 % 11 * .08);
        break;
    }
    case 1: {
        int r = 136;
        for (QColor hue : {0xff7976, 0xffac57, 0xffe566, 0x50c89e, 0x619bed, 0x9780d8}) {
            p.setPen(QPen(hue, 14));
            p.drawArc(288 - r, 158 - r, 2 * r, 2 * r, 0, 180 * 16);
            r -= 13;
        }
        for (int i : {0, 137, 419, 581})
            cloud(p, i, i % 2 ? 139 : 104, 3.1, 0xfff8fb);
        glint(p, 113, 55, 15, Qt::white);
        glint(p, 489, 79, 22, Qt::white);
        hills(p, 157, -42, 0xb4e6d6);
        break;
    }
    case 2: {
        hills(p, 104, 81, 0x759eab);
        hills(p, 111, -51, 0x507b8d);
        p.fillRect(0, 118, 600, 56, QColor(0xbad6db));
        p.setPen(QPen(fade(Qt::white, 172), 3));
        for (int i = 0; i < 51; ++i) {
            const int x = 11 + i * 97 % 593, y = i * 35 % 113;
            p.drawLine(x, y, x - 10, y + 19);
        }
        for (int i = 0; i < 7; ++i)
            p.drawEllipse(10 + i * 99, 123 + i * 51 % 39, 35 + i * 11 % 34, 6);
        p.setPen(QPen(QColor(0x283d52), 5));
        p.drawLine(226, 40, 226, 130);
        p.drawArc(204, 118, 22, 23, 0, -180 * 16);
        p.setPen(Qt::NoPen);
        for (int r : {71, 42}) {
            p.setBrush(r == 71 ? QColor(0xcf3a39) : QColor(0xff6752));
            p.drawPie(226 - r, 46, r * 2, 90, 0, 180 * 16);
        }
        break;
    }
    case 3:
        hills(p, 103, 56, 0xe7f7fb);
        for (int x = 0; x < 610; x += 27)
            fir(p, x, 143, .63 + x % 23 * .025, 0x74a9af);
        p.fillRect(333, 90, 83, 57, QColor(0xaf6141));
        p.fillRect(390, 52, 13, 30, QColor(0x864535));
        shape(p, {{315, 97}, {374, 52}, {434, 97}}, 0x854940);
        p.setPen(QPen(Qt::white, 10, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(QPolygon{{315, 92}, {374, 47}, {434, 92}});
        for (int x : {345, 384})
            p.fillRect(x, 102, 18, 22, QColor(0xffdf81));
        hills(p, 134, -30, 0xf4fbff);
        for (int x : {10, 64, 101, 219, 471, 558, 600})
            fir(p, x, 154, x % 4 * .28 + .93, 0x226572);
        for (int i = 0; i < 48; ++i)
            disc(p, i * 113 % 600, i * 63 % 154, i % 2 + 2, Qt::white);
        break;
    case 4:
        glow(p, 217, 99, 173, 0xfffc9e);
        p.setPen(Qt::NoPen);
        p.setBrush(0xfffee4);
        p.drawEllipse(QPointF(217, 99), 62 / stretch, 62.);
        birds(p, 395, 57, 0x824751);
        p.fillRect(0, 102, 600, 70, accent);
        for (int i = 0; i < 10; ++i) {
            int half = 76 - 6 * i;
            p.fillRect(217 - half + i * 31 % 19, 102 + i * 6, half * 2, 4, QColor(0xfff5a9));
        }
        hills(p, 144, 81, 0xd55e44);
        hills(p, 166, -73, 0x84404c);
        break;
    case 5:
        p.setPen(Qt::NoPen);
        p.setBrush(0xffecaf);
        p.drawEllipse(QPointF(398, 90), 63 / stretch, 63.);
        for (int i = 0; i < 5; ++i)
            p.fillRect(316, 76 + 12 * i, 158, 2 + i, QColor(0xff987b));
        birds(p, 91, 68, 0x70335d);
        hills(p, 109, 117, 0xda6867);
        hills(p, 136, -74, 0x954466);
        hills(p, 161, 86, 0x4e3159);
        for (int x : {442, 474, 512, 570, 590})
            fir(p, x, 177, x % 3 * .3 + .47, 0x4e3159);
        break;
    case 6:
        cloud(p, 130, 69, 1.35);
        cloud(p, 559, 48, .8);
        shape(p, {{337, 89}, {403, 16}, {403, 89}}, 0xfffbef);
        shape(p, {{412, 89}, {412, 31}, {458, 89}}, 0xf37e51);
        shape(p, {{322, 95}, {469, 95}, {443, 126}, {345, 126}}, 0x174c5d);
        ocean(p, 0x58c5bd, 0x116b92);
        break;
    case 7:
        disc(p, 497, 51, 26, 0xffdc8e);
        shape(p, {{0, 82}, {64, 48}, {181, 106}, {370, 80}, {442, 37}, {600, 121},
                  {600, 166}, {0, 166}}, 0x7aafad);
        shape(p, {{30, 139}, {215, 19}, {345, 122}, {449, 139}}, 0x3f7b84);
        shape(p, {{30, 139}, {215, 19}, {179, 79}, {199, 90}, {163, 139}}, 0x285169);
        shape(p, {{133, 72}, {215, 19}, {285, 75}, {226, 50}, {199, 70}, {185, 56}}, 0xfffbf1);
        hills(p, 131, 75, 0x25595a);
        p.fillRect(0, 138, 600, 30, QColor(0x85ccc5));
        for (int i = 0; i < 4; ++i)
            p.fillRect(146 + i * 17, 140 + i * 6, 132 - i * 31, 3, QColor(0xf2fff2));
        for (int x : {7, 50, 88, 526, 558, 597})
            fir(p, x, 184, x % 3 * .36 + .62, 0x153f47);
        break;
    }
}

void night(QPainter &p, int v, QColor accent, qreal stretch) {
    QLinearGradient horizon(0, 0, 0, 159);
    horizon.setColorAt(0, fade(accent, 0));
    horizon.setColorAt(1, fade(accent, v == 15 ? 161 : 60));
    p.fillRect(0, 0, 600, 170, horizon);
    for (int i = 0; i < 69; ++i)
        disc(p, i * 127 % 600, i * 71 % 162, 1 + i * 5 % 3 * .75, fade(Qt::white, 66 + i * 37 % 185));
    switch (v) {
    case 8:
        p.setBrush(Qt::NoBrush);
        for (int i = 0; i < 21; ++i) {
            int r = 24 + i * 14;
            p.setPen(QPen(fade(accent, 75 + i * 41 % 141), 2.7));
            p.drawArc(283 - r, 210 - r, r * 2, r * 2, (11 + i * 3 % 36) * 16, (74 + i * 53 % 97) * 16);
        }
        for (auto pt : {QPoint(150, 84), QPoint(292, 44), QPoint(484, 95)})
            glint(p, pt.x(), pt.y(), 12, Qt::white);
        hills(p, 151, -87, 0x0a1d35);
        break;
    case 9: {
        p.save();
        p.translate(179, 78);
        p.scale(1 / stretch, 1);
        glow(p, 0, 0, 101, fade(accent, 102));
        QPainterPath moon, shade;
        moon.addEllipse(-55, -55, 110, 110);
        shade.addEllipse(-21, -74, 97, 97);
        p.fillPath(moon.subtracted(shade), accent);
        glint(p, 37, 1, 17, 0xfff6b2);
        p.restore();
        for (int i : {34, 262, 383, 521, 578})
            cloud(p, i, 146 - i % 34, 1.8 + (i % 7) * .12, 0x79608b);
        hills(p, 145, 48, 0x4b3d66);
        break;
    }
    case 10: {
        disc(p, 106, 120, 21, 0xf9798d);
        disc(p, 137, 91, 8, 0xffe4aa);
        glint(p, 510, 65, 14, Qt::white);
        p.save();
        p.translate(331, 93);
        p.scale(1 / stretch, 1);
        p.rotate(-19);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(accent, 10));
        p.drawEllipse(-112, -24, 224, 48);
        QLinearGradient planet(0, -64, 0, 64);
        planet.setColorAt(0, 0xffecac);
        planet.setColorAt(.49, 0xffa481);
        planet.setColorAt(.5, 0xee8c83);
        planet.setColorAt(1, 0xa85087);
        p.setPen(Qt::NoPen);
        p.setBrush(planet);
        p.drawEllipse(-64, -64, 128, 128);
        p.setPen(QPen(QColor(0xffeabc), 10));
        p.drawArc(-112, -24, 224, 48, 0, -180 * 16);
        p.setPen(QPen(QColor(0xff937d), 3));
        p.drawEllipse(-128, -33, 256, 66);
        p.restore();
        break;
    }
    case 11:
        for (int i = 0; i < 3; ++i) {
            QLinearGradient light(0, 0, 0, 150);
            const QColor hue = i == 0 ? QColor(0xb782ff) : i == 1 ? accent : QColor(0x57dbff);
            light.setColorAt(0, fade(hue, 0));
            light.setColorAt(.54, fade(hue, 170));
            light.setColorAt(1, fade(hue, 0));
            QPainterPath ribbon;
            ribbon.moveTo(0, 10 + 26 * i);
            ribbon.cubicTo(120, 108 - 31 * i, 380, -85 + 63 * i, 600, 103 - i * 42);
            ribbon.lineTo(600, 148);
            ribbon.cubicTo(390, 14 + 45 * i, 275, 200, 0, 118);
            p.fillPath(ribbon, light);
        }
        hills(p, 151, 39, 0x10293c);
        for (int x = 0; x < 628; x += 18)
            fir(p, x, 175, .47 + x % 17 * .022 + qAbs(x - 300) * .0018, 0x092232);
        break;
    case 12:
        for (auto pt : {QPoint(42, 85), QPoint(167, 119), QPoint(276, 64), QPoint(351, 104), QPoint(504, 87)}) {
            QPoint end = pt + QPoint(139, -80);
            QLinearGradient trail(pt, end);
            trail.setColorAt(0, Qt::white);
            trail.setColorAt(1, fade(accent, 0));
            p.setPen(QPen(QBrush(trail), pt.y() > 90 ? 6 : 3));
            p.drawLine(pt, end);
            glint(p, pt.x(), pt.y(), pt.y() > 90 ? 16 : 8, Qt::white);
        }
        shape(p, {{0, 109}, {61, 86}, {196, 151}, {295, 116}, {368, 140}, {516, 97},
                  {600, 125}, {600, 170}, {0, 170}}, 0x2e2858);
        hills(p, 161, -55, 0x161a3c);
        break;
    case 13:
        for (auto stars : {QPolygon{{15, 38}, {73, 76}, {120, 80}, {171, 117}, {231, 112}, {253, 55}, {185, 58}, {171, 117}},
                           QPolygon{{332, 40}, {397, 117}, {460, 61}, {515, 88}, {568, 29}}}) {
            p.setPen(QPen(accent, 2.5));
            p.drawPolyline(stars);
            for (auto star : stars) {
                glow(p, star.x(), star.y(), 17, fade(accent, 197));
                disc(p, star.x(), star.y(), 4, Qt::white);
            }
            glint(p, stars[2].x(), stars[2].y(), 13, Qt::white);
        }
        break;
    case 14: {
        disc(p, 91, 63, 24, 0xffde95);
        QLinearGradient beam(452, 0, 149, 0);
        beam.setColorAt(0, fade(accent, 162));
        beam.setColorAt(1, fade(accent, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(beam);
        p.drawPolygon(QPolygon{{450, 45}, {170, 0}, {140, 105}});
        ocean(p, 0x498390, 0x13536d);
        shape(p, {{423, 142}, {438, 52}, {461, 52}, {476, 142}}, 0xfff0d7);
        for (int i : {0, 1})
            p.fillRect(435 - 6 * i, 66 + 30 * i, 29 + 12 * i, 14, QColor(0xe65b4e));
        p.fillRect(437, 36, 26, 19, QColor(0xffcf5f));
        shape(p, {{428, 35}, {450, 17}, {472, 35}}, 0xf56354);
        glow(p, 450, 46, 38, fade(accent, 159));
        shape(p, {{307, 170}, {416, 128}, {499, 117}, {600, 140}, {600, 170}}, 0x0e2b3c);
        break;
    }
    case 15:
        glow(p, 375, 138, 156, 0xff987b);
        disc(p, 363, 110, 47, 0xffc584);
        for (int i = 0; i < 27; ++i) {
            const int x = 23 * i, y = 60 + i * 67 % 69;
            p.fillRect(x, y, 24, 158 - y, QColor(0x533665));
        }
        for (int i = 0; i < 18; ++i) {
            const int x = 35 * i, y = i == 5 ? 42 : 70 + i * 27 % 67;
            p.fillRect(x + 14, y - 19, 3, 21, QColor(0x211934));
            p.fillRect(x, y, 36, 170 - y, QColor(0x211934));
            for (int j = y + 7; j < 157; j += 12)
                p.fillRect(x + ((j + i) % 5) * 5 + 3, j, 7, 5, j % 3 ? 0xffdf87 : 0x9bd7ff);
        }
        break;
    }
}
} // namespace

void drawLandscape(QPainter &p, const Paper::Theme &theme, int variant, int w, int h) {
    const bool evening = variant >= 8;
    const qreal stretch = w / 600.;
    p.save();
    if (evening)
        p.translate(0, h - 170);
    p.scale(stretch, 1);
    p.setClipRect(QRect(0, 0, 600, evening ? 170 : 166), Qt::IntersectClip);
    if (evening)
        night(p, variant, theme.accent, stretch);
    else
        day(p, variant, theme.stock, theme.accent, stretch);
    p.restore();
}
