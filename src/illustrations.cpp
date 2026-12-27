#include "themes.h"
#include <QLineF>
#include <QPainter>
#include <QPainterPath>

namespace {
void leafShape(QPainter &p, QPointF a, QPointF b, qreal width, QColor color) {
    const QLineF stem(a, b);
    const QPointF side = (stem.normalVector().p2() - a) * (width / stem.length());
    QPainterPath shape(a);
    shape.quadTo(stem.center() + side, b);
    shape.quadTo(stem.center() - side, a);
    p.fillPath(shape, color);
}

void drawIllustration(QPainter &p, const Paper::Theme &theme, int variant) {
    const QColor accent(theme.accent), green(0x47855e), lime(0x8fba62), cream(0xfff8dc);
    auto oval = [&](qreal x, qreal y, qreal rx, qreal ry, QColor color) {
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawEllipse(QPointF(x, y), rx, ry);
    };
    auto stroke = [&](QColor color, qreal width) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    };
    auto leaf = [&](QPointF a, QPointF b, qreal width, QColor color) {
        leafShape(p, a, b, width, color);
    };

    p.save();
    QPainterPath shape;
    switch (variant) {
    case 0: // Cherry blossom
        p.translate(50, 51);
        shape.cubicTo(-22, -18, -21, -42, -6, -46);
        shape.lineTo(0, -39);
        shape.lineTo(6, -46);
        shape.cubicTo(21, -42, 22, -18, 0, 0);
        for (int i = 0; i < 5; ++i) {
            p.fillPath(shape, i % 2 ? QColor(0xff9cae) : QColor(0xffb5bf));
            stroke(accent, 2.5);
            p.drawLine(0, 0, 0, -18);
            oval(0, -19, 3, 3, accent);
            p.rotate(72);
        }
        oval(0, 0, 9, 9, 0xffcd53);
        break;
    case 1: // Daisy
    case 2: { // Sunflower
        const bool daisy = variant == 1;
        p.translate(50, 50);
        for (int i = 0; i < 12; ++i) {
            if (daisy) {
                oval(0, -29, 9, 18, 0xd5d5ad);
                oval(0, -29, 7, 16, 0xfffff7);
            } else {
                leaf({0, -8}, {0, -48}, 17, i % 2 ? 0xffce35 : 0xf6a322);
            }
            p.rotate(30);
        }
        oval(0, 0, 20, 20, daisy ? 0xfbb831 : 0x80472b);
        for (int i = 0; i < 7; ++i) {
            oval(0, 12, 2.5, 2.5, daisy ? 0xffdc71 : 0xc3803c);
            p.rotate(360. / 7);
        }
        break;
    }
    case 3: // Tulip
        stroke(green, 6);
        p.drawLine(50, 40, 50, 91);
        leaf({51, 94}, {9, 51}, 22, green);
        leaf({49, 94}, {91, 45}, 24, lime);
        leaf({50, 58}, {50, 3}, 41, accent.darker(110));
        shape.moveTo(21, 10);
        shape.quadTo(39, 15, 50, 30);
        shape.quadTo(61, 15, 79, 10);
        shape.cubicTo(89, 81, 11, 81, 21, 10);
        p.fillPath(shape, accent);
        break;
    case 4: // Lavender
        p.translate(46, 95);
        for (int angle : {-20, 7, 32}) {
            p.save();
            p.rotate(angle);
            stroke(green, 3);
            p.drawLine(0, 0, 0, -75);
            leaf({0, -10}, {-12, -42}, 9, green);
            for (int i = 0; i < 5; ++i) {
                const qreal y = -37 - i * 9;
                leaf({0, y}, {-11, y - 14}, 11, accent);
                leaf({0, y}, {11, y - 14}, 11, accent.lighter(128));
            }
            oval(0, -84, 5, 8, accent);
            p.restore();
        }
        break;
    case 5: // Ginkgo
        stroke(0xbe8335, 4);
        p.drawLine(39, 95, 51, 67);
        shape.moveTo(50, 74);
        shape.quadTo(36, 53, 4, 44);
        shape.quadTo(13, 8, 47, 9);
        shape.lineTo(50, 32);
        shape.lineTo(55, 9);
        shape.quadTo(86, 8, 96, 44);
        shape.quadTo(66, 52, 50, 74);
        p.fillPath(shape, accent);
        stroke(0xfbe07c, 2.5);
        for (int x : {17, 29, 39, 61, 71, 83})
            p.drawLine(50, 68, x, 14 + (x - 50) * (x - 50) / 58);
        break;
    case 6: // Clover
        p.translate(50, 46);
        stroke(green, 5);
        shape.quadTo(1, 38, -18, 49);
        p.drawPath(shape);
        shape = QPainterPath();
        shape.cubicTo(-41, -22, -16, -49, 0, -33);
        shape.cubicTo(16, -49, 41, -22, 0, 0);
        p.rotate(20);
        for (int i = 0; i < 4; ++i) {
            p.fillPath(shape, i % 2 ? lime : accent);
            p.rotate(90);
        }
        oval(0, 0, 5, 5, cream);
        break;
    case 8: // Strawberry
        shape.moveTo(50, 21);
        shape.cubicTo(-24, 9, 25, 95, 50, 95);
        shape.cubicTo(75, 95, 124, 9, 50, 21);
        p.fillPath(shape, accent);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4 - i; ++j)
                oval(26 + j * 16 + i * 8, 40 + i * 14, 2.5, 4, cream);
        for (int x : {19, 35, 65, 81})
            leaf({50, 21}, {qreal(x), x == 35 || x == 65 ? 36. : 13.}, 13, green);
        leaf({50, 25}, {43, 2}, 12, lime);
        break;
    case 9: // Lemon
        leaf({52, 34}, {96, 6}, 21, green);
        p.translate(45, 55);
        oval(0, 0, 41, 41, accent);
        oval(0, 0, 35, 35, cream);
        oval(0, 0, 30, 30, 0xffd849);
        stroke(cream, 4);
        for (int i = 0; i < 4; ++i) {
            p.drawLine(-31, 0, 31, 0);
            p.rotate(45);
        }
        break;
    case 10: // Cherries
        stroke(green, 4);
        shape.moveTo(26, 69);
        shape.quadTo(52, 42, 52, 10);
        shape.quadTo(57, 40, 74, 60);
        p.drawPath(shape);
        leaf({52, 10}, {9, 26}, 20, lime);
        oval(26, 73, 22, 21, accent);
        oval(73, 62, 22, 21, accent.darker(114));
        oval(18, 65, 5, 4, cream);
        oval(65, 54, 5, 4, cream);
        break;
    case 11: // Peach
        leaf({48, 33}, {83, 5}, 18, green);
        leaf({48, 33}, {10, 8}, 23, lime);
        shape.moveTo(50, 28);
        shape.cubicTo(-3, 3, -10, 79, 50, 95);
        shape.cubicTo(110, 79, 103, 3, 50, 28);
        p.fillPath(shape, QColor(0xffaa92));
        shape = QPainterPath({50, 28});
        shape.quadTo(76, 50, 54, 81);
        stroke(accent, 4);
        p.drawPath(shape);
        oval(28, 44, 6, 4, cream);
        break;
    case 12: // Avocado
        shape.moveTo(50, 8);
        shape.cubicTo(31, 8, 16, 49, 16, 63);
        shape.cubicTo(16, 104, 84, 104, 84, 63);
        shape.cubicTo(84, 49, 69, 8, 50, 8);
        stroke(green, 8);
        p.setBrush(QColor(0xcde376));
        p.drawPath(shape);
        oval(50, 62, 24, 25, 0xffefae);
        oval(50, 63, 18, 18, 0x9c552d);
        oval(44, 57, 5, 4, 0xd99052);
        break;
    case 13: { // Watermelon
        p.translate(50, 10);
        p.setPen(Qt::NoPen);
        auto wedge = [&](int r, QColor color) {
            p.setBrush(color);
            p.drawPie(-r, -r, r * 2, r * 2, -124 * 16, 68 * 16);
        };
        wedge(84, green);
        wedge(76, cream);
        wedge(70, accent);
        for (int x : {-20, 0, 20})
            oval(x, x ? 52 : 34, 3, 5, 0x533431);
        break;
    }
    case 14: // Doughnut
        p.translate(50, 50);
        stroke(0xd7904d, 33);
        p.drawEllipse(QPointF(0, 3), 28, 28);
        stroke(accent, 29);
        p.drawEllipse(QPointF(), 28, 28);
        for (int i = 0; i < 12; ++i) {
            stroke(i % 3 ? cream : 0x468b8b, 4);
            p.drawLine(-3, -30, 3, i % 2 ? -24 : -35);
            p.rotate(30);
        }
        break;
    case 15: // Coffee
        oval(47, 83, 43, 10, 0xd7ad87);
        stroke(accent, 7);
        p.drawEllipse(QPointF(79, 55), 15, 12);
        shape.moveTo(11, 39);
        shape.cubicTo(11, 103, 79, 103, 79, 39);
        p.fillPath(shape, accent);
        oval(45, 39, 34, 11, cream);
        oval(45, 40, 29, 8, 0x703c22);
        oval(41, 39, 16, 4, 0xdba36b);
        stroke(0xc2855a, 4);
        shape.clear();
        for (int x : {34, 52}) {
            shape.moveTo(x, 21);
            shape.cubicTo(x + 10, 14, x - 9, 12, x, 5);
        }
        p.drawPath(shape);
        break;
    }
    p.restore();
}

void shop(QPainter &p, const Paper::Theme &theme, int v, int w) {
    const QColor accent(theme.accent);
    constexpr QRgb fabric[] = {0xfff9eb, 0xfffde7, 0xffced6, 0xfff6e4,
                               0xfff7ce, 0xb2ead1, 0xffe2b6, 0xffedd8};
    const int count = qRound(w / (v % 2 ? 120. : 96.)) * 2 + 1;
    const qreal width = qreal(w) / count;
    for (int i = 0; i < count; ++i) {
        const qreal x = i * width;
        const QColor c = i % 2 ? QColor(fabric[v - 8]) : accent;
        const qreal lean = (w * .5 - x) * .08;
        QPainterPath panel({x - 1, 49});
        panel.lineTo(i == 0 ? 0 : x + lean - 1, 0);
        panel.lineTo(i == count - 1 ? w : x + width + lean - .08 * width, 0);
        panel.lineTo(x + width, 49);
        QLinearGradient shine(0, 0, 0, 49);
        shine.setColorAt(0, c.darker(109));
        shine.setColorAt(1, c.lighter(109));
        p.fillPath(panel, shine);
        if (i % 2 == 0 && (v == 8 || v == 14)) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 250, 227, 190));
            for (int j : {-1, 0, 1})
                p.drawEllipse(QPointF(x + width / 2 + j * 12 + lean / 2, j ? 19 : 35), 3., 3.);
        }
        QPainterPath flap({x, 48});
        flap.lineTo(x, 67);
        flap.cubicTo(x, 96, x + width, 96, x + width, 67);
        flap.lineTo(x + width, 48);
        p.fillPath(flap.translated(0, 6), QColor(82, 29, 7, 28));
        p.fillPath(flap, c.darker(108));
    }
    p.translate(95, 112);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(66, 25, 10, 30));
    p.drawEllipse(-66, -61, 132, 132);
    p.setBrush(QColor(0xfffbef));
    p.drawEllipse(-65, -65, 130, 130);
    p.setPen(QPen(accent, 3, Qt::DashLine, Qt::RoundCap));
    p.drawEllipse(-56, -56, 112, 112);
    p.rotate(v == 15 ? 0 : -10);
    p.translate(-49, -49);
    p.scale(.98, .98);
    drawIllustration(p, theme, v);
}

void garden(QPainter &p, const Paper::Theme &theme, int v, int h) {
    const QColor flower(theme.accent), herb(v == 4 ? 0x76928c : 0x568659), bud(0x9eb962);
    auto sprig = [&](int x, int y, int size, int angle) {
        p.save();
        p.translate(x, y);
        p.rotate(angle);
        p.scale(size / 100., size / 100.);
        p.translate(-50, -50);
        drawIllustration(p, theme, v);
        p.restore();
    };
    auto stem = [&](QPoint start, QPoint control, QPoint end, QColor c, qreal thickness) {
        QPainterPath path(start);
        path.quadTo(control, end);
        p.strokePath(path, QPen(c, thickness, Qt::SolidLine, Qt::RoundCap));
    };
    auto leaf = [&](QPoint a, QPoint b, int width, QColor color) {
        leafShape(p, a, b, width, color);
    };
    const QRect visible = p.clipBoundingRect().toAlignedRect();
    if (v == 7) {
        p.setOpacity(.36);
        stem({86, h}, {68, h / 2}, {94, 0}, herb, 10);
        p.setOpacity(1);
        p.setPen(QPen(flower, 13));
        p.drawLine(35, 0, 35, h);
        for (int y = 45 + visible.top() / 126 * 126; y < visible.bottom() + 36; y += 126) {
            p.fillRect(26, y, 18, 6, bud);
            leaf({35, y}, {4, y - 35}, 13, herb);
            leaf({35, y}, {97, y - 20}, 17, herb);
            leaf({35, y}, {80, y + 53}, 19, bud);
            leaf({35, y}, {100, y + 15}, 13, flower);
        }
        return;
    }
    if (v == 0 || v == 5) {
        const QColor wood(v == 0 ? 0x98504e : 0xa47236);
        stem({113, 0}, {96, 64}, {12, 96}, wood, 5);
        stem({85, 53}, {53, 52}, {41, 23}, wood, 3);
        leaf({82, 52}, {104, 103}, 18, v == 0 ? bud : flower);
        sprig(40, 45, 68, -18);
        sprig(24, 92, 39, -46);
        sprig(79, 72, 48, 22);
        sprig(61, h - 44, 74, 35);
    } else if (v == 6) {
        for (int y = visible.top() / 196 * 196; y < visible.bottom(); y += 196) {
            stem({52, y}, {112, y + 51}, {52, y + 98}, herb, 3);
            stem({52, y + 98}, {-7, y + 150}, {52, y + 196}, herb, 3);
            sprig(65, y + 54, 81, 35);
            sprig(32, y + 134, 57, -21);
            leaf({35, y + 178}, {83, y + 159}, 23, bud);
        }
        return;
    } else {
        const int top = h - qMin(208, h - 52);
        stem({61, h + 7}, {86, h - 69}, {48, top}, herb, v == 2 ? 6 : 3);
        stem({61, h + 7}, {28, h - 65}, {27, h - 105}, herb, 3);
        leaf({59, h}, {7, h - 69}, v == 4 ? 10 : 23, herb);
        leaf({62, h - 28}, {100, h - 101}, v == 4 ? 11 : 23, bud);
        sprig(47, top, v == 1 ? 73 : 99, -11);
        sprig(28, h - 111, 60, -23);
        sprig(77, h - 76, v == 1 ? 46 : 65, 17);
        if (h > 355)
            sprig(62, 71, v == 1 ? 56 : 77, 20);
    }
    p.setOpacity(.58);
    const int bottom = qMin(visible.bottom() + 30, v == 0 || v == 5 ? h - 95 : h - 270);
    for (int y = 137 + qMax(0, visible.top() - 137) / 86 * 86; y < bottom; y += 86) {
        const int x = (y * 13 % 56) + 16;
        if (v == 5)
            sprig(x, y, 35, y % 145 - 70);
        else {
            leaf({x, y}, {x + 17, y - 26}, 12, flower);
            leaf({x + 16, y + 16}, {x + 35, y + 22}, 8, flower);
        }
    }
}
} // namespace

void drawIllustratedSheet(QPainter &p, const Paper::Theme &theme, int variant, int w, int h) {
    p.save();
    if (variant < 8) {
        p.translate(w - 110, 0);
        garden(p, theme, variant, h);
    } else {
        shop(p, theme, variant, w);
    }
    p.restore();
}
