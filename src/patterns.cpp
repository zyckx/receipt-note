#include "themes.h"
#include <QPainter>
#include <QPainterPath>

void drawIllustratedSheet(QPainter &, const Paper::Theme &, int variant, int w, int h);
void drawLandscape(QPainter &, const Paper::Theme &, int variant, int w, int h);

namespace {
using Paper::Theme;

void stationery(QPainter &p, int v, int w, int h, QColor accent) {
    const int step = v == 0 ? 42 : v == 6 ? 32 : 52;
    const auto area = p.clipBoundingRect().toRect();
    const int start = area.top() / step, end = area.bottom() / step + 1;
    p.setPen(QPen(accent, 2));
    p.setOpacity(v == 7 || v == 6 ? .18 : .26);
    if (v == 3) { // Short fibres, stable while scrolling.
        p.setOpacity(.19);
        for (int i = start * 48; i < end * 48; ++i) {
            int x = (i * 271 + i % 17 * 97) % w, y = i * step / 48;
            p.drawLine(x, y, x + (i % 5) * 2, y + i % 7 - 3);
        }
        return;
    }
    for (int i = start; i <= end; ++i) {
        const int y = i * step;
        if (v == 1) {
            p.setPen(QPen(accent, 6, Qt::SolidLine, Qt::RoundCap));
            for (int x = 26; x < w; x += step)
                p.drawPoint(x, y);
        } else if (v == 7) {
            if (i % 2 == 0)
                for (int j = 0; j <= 4; ++j)
                    p.drawLine(0, y + j * 13, w, y + j * 13);
        } else if (v == 4 && i % 2)
            p.fillRect(0, y, w, step, QColor(0xb5d6b3));
        else
            p.drawLine(0, y, w, y);
    }
    if (v == 0 || v == 6 || v == 4) {
        const int spacing = v == 4 ? 3 * step : step;
        for (int x = w / 2 % spacing; x < w; x += spacing)
            p.drawLine(x, 0, x, h);
    }
    p.setOpacity(.62);
    p.setPen(QPen(v == 2 || v == 5 ? QColor(0xd35b5c) : accent, 2));
    p.drawLine(64, 0, 64, h);
    if (v == 5)
        p.drawLine(70, 0, 70, h);
}

void ticket(QPainter &p, const Theme &t, int v, int w, int h) {
    const QColor a(t.accent), ink(t.ink);
    const auto area = p.clipBoundingRect().toRect();
    if (v == 0) {
        for (int i = -1; i <= w / 36; ++i) {
            p.setPen(QPen(i % 2 ? ink : a, 15));
            for (int y : {0, h - 28})
                p.drawLine(i * 36, y + 26, i * 36 + 20, y);
        }
        return;
    }
    if (v == 6) {
        p.fillRect(22, 32, w - 44, h - 124, ink);
        constexpr unsigned int hues[]{0xe35546, 0xf1a134, 0xf5d446, 0x56a97d, 0x5089bd};
        for (int i = 0; i < 5; ++i)
            p.fillRect(w - 105 + i * 14, h - 76, 14, 39, QColor(hues[i]));
        return;
    }
    if (v == 5) {
        p.setPen(QPen(ink, 4));
        p.drawRect(19, 26, w - 38, h - 52);
        p.fillRect(19, 26, w - 38, 86, ink);
        for (int i = 0; i < 6; ++i) {
            p.setPen(QPen(a, 10));
            p.drawLine(w - 45 - i * 18, 42, w - 62 - i * 18, 94);
        }
        return;
    }
    const int stub = w - 116;
    p.fillRect(stub, 0, 116, h, a);
    p.setPen(QPen(ink, 3, Qt::DashLine));
    p.drawLine(stub - 9, 0, stub - 9, h);
    if (v == 1) {
        p.setPen(QPen(a, 6));
        p.drawLine(31, 66, stub - 45, 66);
        for (int i = 0; i < 5; ++i) {
            p.setBrush(i == 0 || i == 4 ? a : QColor(t.stock));
            p.drawEllipse(QPoint(31 + (stub - 76) * i / 4, 66), 11, 11);
        }
    } else if (v == 4 || v == 7) {
        p.setPen(QPen(a, 4));
        p.drawRect(19, 25, stub - 46, h - 50);
        if (v == 4)
            p.drawRect(26, 32, stub - 60, h - 64);
    } else {
        p.fillRect(0, 0, stub - 10, 25, a);
        p.fillRect(0, h - 25, stub - 10, 25, a);
        p.setPen(Qt::NoPen);
        p.setBrush(a);
        if (v == 2) {
            for (int i = area.top() / 34; i * 34 <= area.bottom(); ++i)
                p.drawRoundedRect(9, i * 34, 14, 13, 2, 2);
        } else {
            for (int i = 0; i < 28; ++i) {
                const int height = 11 + i * 71 % 37;
                p.fillRect(30 + (stub - 71) * i / 27, 60 - height / 2, 6, height, a);
            }
        }
    }
}

void washi(QPainter &p, int v, int w, int h, QColor accent) {
    QPixmap tile(96, 96);
    tile.fill(Qt::transparent);
    QPainter q(&tile);
    q.setRenderHint(QPainter::Antialiasing);
    q.setPen(QPen(accent, 3));
    switch (v) {
    case 0:
        for (int y : {48, 96})
            for (int x = y % 96; x <= 96; x += 96)
                for (int r : {12, 24, 36, 46})
                    q.drawArc(x - r, y - r, 2 * r, 2 * r, 0, 180 * 16);
        break;
    case 1:
        q.translate(48, 48);
        for (int i = 0; i < 5; ++i) {
            q.drawEllipse(-15, -37, 30, 30);
            q.rotate(72);
        }
        break;
    case 2:
        q.setBrush(accent);
        for (int y : {0, 48})
            for (int x = y / 2; x < 96; x += 48)
                q.drawPolygon(QPolygon{{x, y + 45}, {x + 24, y + 5}, {x + 48, y + 45}});
        q.drawPolygon(QPolygon{{-24, 93}, {0, 53}, {24, 93}});
        break;
    case 3:
        for (int y : {0, 48, 96})
            for (int x = y % 96; x <= 96; x += 96)
                q.drawEllipse(x - 48, y - 48, 96, 96);
        break;
    case 4:
        q.setOpacity(.6);
        q.fillRect(0, 0, 48, 96, accent);
        q.fillRect(0, 0, 96, 48, accent);
        break;
    case 5:
        q.setPen(QPen(accent, 8));
        q.drawLine(64, 22, 71, 36);
        q.setPen(QPen(QColor(0x27ac99), 9));
        q.drawLine(16, 46, 31, 35);
        q.setPen(QPen(QColor(0xff7259), 9));
        q.drawLine(38, 77, 53, 82);
        break;
    case 6:
        for (int i : {0, 32, 64, 96})
            q.drawPolyline(QPolygon{{0, i}, {48, i - 32}, {96, i}});
        break;
    case 7:
        q.fillRect(0, 0, 48, 48, accent);
        q.fillRect(48, 48, 48, 48, accent);
        break;
    }
    q.end();
    const QBrush pattern(tile);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setOpacity(.71);
    p.fillRect(0, 0, w, h, pattern);
    p.setOpacity(1.);
    p.fillRect(42, 42, w - 84, h - 84, QColor(0xfffcf1));
    p.setPen(QPen(accent, 2));
    p.drawRect(50, 50, w - 100, h - 100);
    p.fillRect(42, 42, 11, h - 84, accent);
    p.fillRect(w - 128, 43, 47, 52, accent);
    p.setBrush(accent);
    p.setPen(Qt::NoPen);
    p.drawPolygon(QPolygon{{w - 128, 94}, {w - 128, 117}, {w - 104, 94}, {w - 81, 117}, {w - 81, 94}});
}

void gradient(QPainter &p, int v, int w, int h, QColor accent) {
    const int end = v % 3 == 0 ? w : v % 3 == 1 ? -w : 0;
    QLinearGradient wash((w - end) / 2, 0, (w + end) / 2, h);
    wash.setColorAt(0, Qt::transparent);
    if (v == 5 || v == 7)
        wash.setColorAt(.49, v == 5 ? QColor(0xfff4ed) : QColor(0xb2ffec));
    wash.setColorAt(1, accent);
    p.setOpacity(.83);
    p.fillRect(0, 0, w, h, wash);
    QRadialGradient glow(w * .83, h * .21, w * .69);
    glow.setColorAt(0, QColor(255, 255, 255, 194));
    glow.setColorAt(1, QColor(255, 255, 255, 0));
    p.fillRect(0, 0, w, h, glow);
}

void dark(QPainter &p, int v, int w, int h, QColor accent) {
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(accent, v == 1 ? 3 : 5));
    const auto area = p.clipBoundingRect().toRect();
    if (v == 0 || v == 5) {
        p.save();
        p.setOpacity(.065);
        const int spacing = v == 0 ? 11 : 31;
        for (int y = (area.top() / spacing) * spacing - w; y < area.bottom(); y += spacing)
            p.drawLine(0, y, w, y + (v == 0 ? 0 : w));
        p.restore();
    }
    if (v == 1 || v == 4) {
        p.drawRect(19, 24, w - 38, h - 48);
        if (v == 4) {
            QRadialGradient velvet(w / 2, h / 2, w * .58);
            velvet.setColorAt(0., QColor(255, 85, 124, 45));
            velvet.setColorAt(1., QColor(64, 2, 28, 5));
            p.fillRect(0, 0, w, h, velvet);
        }
    }
    for (int side : {0, 1}) {
        p.save();
        if (side) {
            p.translate(w, 0);
            p.scale(-1, 1);
        }
        if (v == 0) {
            p.drawPolyline(QPolygon{{19, 46}, {43, 67}, {19, 88}});
            p.fillRect(43, 85, 22, 6, accent);
        } else if (v == 1) {
            p.drawRect(30, 35, 31, 31);
            p.drawRect(30, h - 66, 31, 31);
            p.drawLine(20, 83, 78, 25);
            p.drawLine(20, h - 83, 78, h - 25);
        } else if (v == 2) {
            for (int i = 0; i < 7; ++i) {
                int y = 18 + i * 13;
                p.fillRect(0, y, 14 + i * 33 % 60, 7, i % 2 ? QColor(0x54efff) : accent);
                p.fillRect(0, h - y, 20 + i * 23 % 62, 7, i % 2 ? accent : QColor(0x54efff));
            }
        } else if (v == 3) {
            for (int x : {10, 24}) {
                p.drawPolyline(QPolygon{{x, h}, {x, 106 - x}, {x + 25, 81 - x}, {x + 25, 43 - x}});
                p.drawEllipse(x + 19, 31 - x, 12, 12);
            }
        } else if (v == 4) {
            for (int y : {54, h - 54})
                p.drawPolygon(QPolygon{{19, y}, {39, y - 28}, {59, y}, {39, y + 28}});
        } else if (v == 5) {
            p.drawPolyline(QPolygon{{19, 94}, {19, 30}, {83, 30}});
            p.drawPolyline(QPolygon{{19, h - 94}, {19, h - 30}, {83, h - 30}});
        } else if (v == 6) {
            for (int i = 0; i < 3; ++i)
                p.fillRect(9 + i * 10, 0, 7, h, i == 1 ? QColor(0xfff6e8) : accent);
        } else {
            p.fillRect(0, 0, 33, h, QColor(0x100f0e));
            for (int i = area.top() / 39; i * 39 < area.bottom(); ++i)
                p.fillRect(8, i * 39 + 9, 17, 20, accent);
        }
        p.restore();
    }
}
} // namespace

void Paper::pattern(QPainter &p, int index, int w, int h) {
    const int group = index / perGroup, v = index % perGroup;
    const auto &theme = themes[index];
    if (group == 0)
        return;
    p.save();
    p.setBrush(Qt::NoBrush);
    const QColor accent(theme.accent);
    switch (group) {
    case 1: stationery(p, v, w, h, accent); break;
    case 2:
    case 3: drawIllustratedSheet(p, theme, (group - 2) * perGroup + v, w, h); break;
    case 4:
    case 8: drawLandscape(p, theme, group == 4 ? v : v + perGroup, w, h); break;
    case 5: ticket(p, theme, v, w, h); break;
    case 6: washi(p, v, w, h, accent); break;
    case 7: gradient(p, v, w, h, accent); break;
    case 9: dark(p, v, w, h, accent); break;
    }
    p.restore();
}
