#include "disposal.h"
#include "ui.h"
#include <QPainter>
#include <QPainterPath>
#include <cmath>

namespace {
constexpr qreal pi = 3.141592653589793;

qreal progress(qreal t, qreal from, qreal to) {
    return qBound(0., (t - from) / (to - from), 1.);
}

qreal ease(qreal t, qreal from, qreal to) {
    const auto u = progress(t, from, to);
    return u * u * (3 - 2 * u);
}

// Each crease and spark keeps the same position when a frame is repainted.
qreal sample(quint32 i) {
    i = (i ^ (i >> 16)) * 0x7feb352dU;
    i = (i ^ (i >> 15)) * 0x846ca68bU;
    return (i >> 8) / 16777216.;
}

void wrinkle(QPainter &p, const QPixmap &paper, qreal w, qreal h, qreal fold) {
    constexpr int n = 8;
    QPointF grid[n + 1][n + 1];
    const qreal rumple = fold * (.19 + .28 * (1 - fold));
    for (int y = 0; y <= n; ++y) {
        for (int x = 0; x <= n; ++x) {
            const auto i = 2 * (y * (n + 1) + x + 1);
            const qreal u = 2. * x / n - 1, v = 2. * y / n - 1;
            const qreal a = u * std::sqrt(1 - .51 * fold * v * v) + rumple * (sample(i) - .5);
            const qreal b = v * std::sqrt(1 - .51 * fold * u * u) + rumple * (sample(i + 1) - .5);
            grid[y][x] = {a * w / 2, b * h / 2};
        }
    }

    const qreal sw = paper.width() / qreal(n), sh = paper.height() / qreal(n);
    p.save();
    // Shared edges must be covered once, without antialiasing seams between facets.
    p.setRenderHint(QPainter::Antialiasing, false);
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            const auto &b = grid[y][x + 1], &c = grid[y + 1][x];
            for (int side : {0, 1}) {
                const auto &a = grid[y + side][x + side];
                const auto u = side ? a - c : b - a, v = side ? a - b : c - a;
                const auto origin = side ? b + c - a : a;
                QPainterPath facet(a);
                facet.lineTo(b);
                facet.lineTo(c);
                facet.closeSubpath();
                p.save();
                p.setClipPath(facet, Qt::IntersectClip);
                p.setTransform(QTransform(u.x(), u.y(), v.x(), v.y(), origin.x(), origin.y()), true);
                p.drawPixmap(QRectF(0, 0, 1, 1), paper, QRectF(x * sw, y * sh, sw, sh));
                p.restore();
                const qreal light = sample(207 + 2 * (n * y + x) + side) - .2 - .34 * x / n - .46 * y / n;
                QLinearGradient crease(a, (b + c) * .5);
                crease.setColorAt(0, QColor(255, 253, 244, qRound(106 * fold)));
                const int alpha = qRound(210 * std::abs(light) * fold);
                crease.setColorAt(1, light < 0 ? QColor(36, 34, 38, alpha) : QColor(255, 254, 245, alpha));
                p.fillPath(facet, crease);
            }
        }
    }
    p.restore();
}

void basket(QPainter &p, bool front) {
    QLinearGradient steel(-37, 0, 37, 0);
    steel.setColorAt(0, QColor(122, 131, 133));
    steel.setColorAt(.13, QColor(197, 205, 201));
    steel.setColorAt(.34, QColor(244, 244, 232));
    steel.setColorAt(.65, QColor(197, 202, 195));
    steel.setColorAt(.89, QColor(139, 148, 146));
    steel.setColorAt(1, QColor(92, 101, 104));
    p.setPen(QPen(QColor(55, 60, 60, 195), 1.1));
    if (!front) {
        p.save();
        p.translate(2, 60);
        p.scale(1, .235);
        QRadialGradient shadow(0, 0, 40);
        shadow.setColorAt(0, QColor(22, 18, 15, 100));
        shadow.setColorAt(1, Qt::transparent);
        p.setPen(Qt::NoPen);
        p.setBrush(shadow);
        p.drawEllipse(QPointF(), 40, 40);
        p.restore();
        p.setBrush(steel);
        p.drawEllipse(QPointF(), 38, 10);
        QLinearGradient inside(0, -9, 0, 8);
        inside.setColorAt(0, QColor(76, 83, 82));
        inside.setColorAt(1, QColor(30, 34, 35));
        p.setBrush(inside);
        p.drawEllipse(QPointF(0, 1), 34.5, 7.5);
        return;
    }
    QPainterPath bin({-36, 2});
    bin.lineTo(-28, 54);
    bin.cubicTo(-26, 63, 26, 63, 28, 54);
    bin.lineTo(36, 2);
    bin.cubicTo(33, 11, -33, 11, -36, 2);
    bin.closeSubpath();
    p.setBrush(steel);
    p.drawPath(bin);
    for (int i = -3; i <= 3; ++i) {
        const QPointF a(i * 8.4, 20 - i * i * .44), b(i * 7., 50 - i * i * .45);
        p.setPen(QPen(QColor(255, 255, 246, 172), 4.4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a + QPointF(.9, .9), b + QPointF(.9, .9));
        p.setPen(QPen(QColor(52, 62, 63, 168), 4., Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b);
    }
    QPainterPath lip({-38, 0});
    lip.cubicTo(-38, 12, 38, 12, 38, 0);
    lip.lineTo(38, 4);
    lip.cubicTo(38, 17, -38, 17, -38, 4);
    lip.closeSubpath();
    p.setPen(QPen(QColor(42, 52, 53, 185), 1.));
    p.drawPath(lip);
    p.setPen(QPen(QColor(255, 255, 250, 208), 1.2));
    p.drawArc(QRectF(-37, -9, 74, 19), 185 * 16, 170 * 16);
}
} // namespace

void drawCrumple(QPainter &p, const QPixmap &paper, const QRectF &rect, const QRectF &stage, qreal t) {
    const qreal scale = qMin(1., stage.height() / 206.);
    const qreal appear = ease(t, .24, .39), exit = ease(t, .89, 1);
    const qreal impact = std::sin(2 * pi * progress(t, .78, .91)) * (1 - ease(t, .78, .91));
    const QPointF mouth(stage.width() * .79, qMin(stage.height() * .76, stage.height() - 76 * scale));
    auto bin = [&](bool front) {
        if (appear == 0)
            return;
        p.save();
        p.setOpacity(appear * (1 - exit));
        p.translate(mouth + QPointF(0, scale * (22 * (1 - appear) + 6 * impact + 22 * exit)));
        p.rotate(-5 * impact);
        p.scale(scale * (1 + .045 * impact), scale * (1 - .10 * impact));
        basket(p, front);
        p.restore();
    };
    bin(false);
    if (t < .84) {
        const auto fold = ease(t, 0, .35), prep = ease(t, .34, .44);
        const auto fly = progress(t, .44, .78), drop = progress(t, .78, .84);
        const auto arc = qMin(132., stage.height() * .36);
        const QPointF pull(stage.width() * (.295 - .107 * prep), stage.height() * (.49 + .07 * prep));
        const QPointF start = rect.center() * (1 - fold) + pull * fold;
        const auto center = start * (1 - fly) + mouth * fly +
                            QPointF(0, -4 * arc * fly * (1 - fly) + 39 * scale * drop);
        const qreal diameter = scale * (56 - 13 * fly - 8 * drop + 3 * std::sin(pi * prep));
        const qreal w = diameter + (rect.width() - diameter) * (1 - ease(t, 0, .31));
        const qreal h = diameter + (rect.height() - diameter) * (1 - ease(t, .03, .35));
        p.save();
        p.translate(center);
        p.rotate((-12 * fold + 7 * std::sin(4 * pi * fold)) * qMin(1., w / h) -
                 22 * prep + 310 * fly + 45 * drop);
        if (fold > 0) {
            QRadialGradient shadow(0, 0, .64);
            shadow.setColorAt(.54, QColor(27, 18, 16, qRound(60 * fold)));
            shadow.setColorAt(1, Qt::transparent);
            p.save();
            p.scale(w, h);
            p.fillRect(QRectF(-.64, -.64, 1.28, 1.28), shadow);
            p.restore();
        }
        wrinkle(p, paper, w, h, fold);
        p.restore();
    }
    bin(true);
}

void drawNailongEat(QPainter &p, const QPixmap &paper, const QRectF &rect, const QRectF &stage, qreal t) {
    if (t == 0) {
        p.drawPixmap(rect, paper, paper.rect());
        return;
    }
    // Work in a fixed arena centred on the visible slip, even for a tall, scrolled stack.
    const qreal k = qMin(1.32, qMin(stage.width() / 268, stage.height() / 236));
    const QPointF origin = stage.center() - QPointF(134, 118) * k;
    const auto enter = ease(t, .025, .19), exit = ease(t, .89, 1.);
    const auto bite = ease(t, .27, .34) - ease(t, .35, .425);
    const auto gulp = ease(t, .515, .58) - ease(t, .58, .655);
    const auto laugh = ease(t, .625, .73) - ease(t, .82, .93);
    const auto bob = laugh * std::sin(2 * pi * (t - .67) * 10);
    const auto eaten = .48 * ease(t, .225, .34) + .52 * ease(t, .395, .54);
    const int pose = qRound(8 * ease(t, .13, .215) - 2 * bite - 3 * gulp + 6 * laugh);
    const auto hop = ease(t, .62, .79);
    const auto scale = .61 * (.55 + .45 * enter - .53 * exit);
    const qreal x = 193 + 19 * (1 - enter) - 10 * bite - 12 * gulp - 42 * hop;
    const qreal y = 219 - 9 * std::sin(pi * enter) - 12 * std::sin(pi * hop) - 2 * bob;
    const qreal sx = scale * (1 + .07 * bite + .10 * gulp - .025 * bob);
    const qreal sy = scale * (1 - .055 * bite - .08 * gulp + .025 * bob);
    p.save();
    p.translate(origin);
    p.scale(k, k);
    p.setOpacity(enter * (1 - exit));
    p.setPen(Qt::NoPen);
    auto contact = [&](qreal dx, qreal dy, qreal width, int alpha) {
        p.save();
        p.translate(x + dx * sx, 219 + dy * sy);
        p.scale(width * sx, width * sy * .2);
        QRadialGradient shade(0, 0, 1);
        shade.setColorAt(0, QColor(46, 25, 10, alpha));
        shade.setColorAt(1, Qt::transparent);
        p.setBrush(shade);
        p.drawEllipse(QPointF(), 1., 1.);
        p.restore();
    };
    contact(0, -6, 101, 73);
    contact(-37, -20, 36, qRound(150 * ease(y, 207, 219)));
    contact(39, -1, 33, qRound(150 * ease(y, 207, 219)));
    drawNailongPose(p, {x - 151 * sx, y - 346 * sy, 288 * sx, 360 * sy}, pose);

    // Jaw centres in the 288 x 360 source frames, from closed to wide open.
    constexpr QPointF lips[] = {{110, 58}, {110, 58}, {115, 60}, {122, 71}, {122, 71},
                                {130, 87}, {143, 99}, {152, 93}, {162, 83}};
    const auto lip = lips[qMin(8, pose)];
    const QPointF mouth(x + (lip.x() - 151) * sx, y + (lip.y() - 346) * sy);
    if (eaten < 1) {
        p.setOpacity(1);
        const auto lift = ease(t, 0, .164), tuck = ease(t, .116, .226);
        const auto start = (rect.topLeft() - origin) / k;
        // Advance the source crop by each bite. The free end flutters as the leading edge narrows.
        auto span = [&](qreal v) {
            const qreal u = v - eaten;
            const auto wide = ease(u, 0, .55);
            const qreal curl = std::sin(8 * pi * t + 6 * u) * u;
            const QPointF lead = QPointF(82, 45) * (1 - tuck) + mouth * tuck;
            const QPointF spine = lead + QPointF(-113 * u - 20 * std::sin(pi * u) + curl * 7,
                                                  132 * u - 24 * std::sin(pi * u) + curl * 9) * tuck +
                                  QPointF(-10 * v, 134 * v) * (1 - tuck);
            const QPointF center = (start + QPointF(.5 * rect.width(), v * rect.height()) / k) * (1 - lift) +
                                   spine * lift;
            const qreal width = (1 - lift) * rect.width() / k +
                                lift * (101 * (1 - tuck) + (13 + 74 * wide - bite * 7) * tuck);
            const auto axis = QPointF(1 - .26 * tuck, .085 + .48 * tuck + .1 * curl) * lift +
                              QPointF(1, 0) * (1 - lift);
            return QLineF(center - axis * (.5 * width), center + axis * (.5 * width));
        };
        constexpr int strips = 28;
        const qreal step = (1 - eaten) / strips;
        QLineF lines[strips + 1];
        QPolygonF outline;
        for (int i = 0; i <= strips; ++i) {
            lines[i] = span(eaten + step * i);
            outline << lines[i].p1();
        }
        for (int i = strips; i >= 0; --i)
            outline << lines[i].p2();
        for (int i = 1; i <= 4; ++i) {
            p.setBrush(QColor(54, 32, 15, qRound(11 * lift)));
            p.drawPolygon(outline.translated(i * .6, 1.6 * i));
        }
        p.save();
        p.setRenderHint(QPainter::Antialiasing, false);
        for (int i = 0; i < strips; ++i) {
            const auto &top = lines[i], &bottom = lines[i + 1];
            QPolygonF corners{top.p1(), top.p2(), bottom.p2(), bottom.p1()};
            QTransform projected;
            if (QTransform::squareToQuad(corners, projected)) {
                p.save();
                p.setTransform(projected, true);
                p.drawPixmap(QRectF(0, 0, 1, 1), paper,
                             QRectF(0, (eaten + i * step) * paper.height(), paper.width(), step * paper.height()));
                p.restore();
                const qreal fold = std::cos(9 * i / qreal(strips) - 13 * t);
                p.setBrush(QColor(76, 38, 14, qRound(tuck * (12 + 12 * fold + 82 * std::exp(-i * .38)))));
                p.drawPolygon(corners);
            }
        }
        p.restore();
    }
    // Crumbs arc out on contact, then two tiny highlights pop as he swallows.
    for (qreal hit : {.34, .54}) {
        const qreal a = progress(t, hit, hit + .135);
        if (a <= 0 || a >= 1)
            continue;
        for (int i = 0; i < 6; ++i) {
            p.save();
            p.translate(173 - a * (24 + sample(i) * 64), 81 - a * (15 + 77 * sample(i + 23)) + 93 * a * a);
            p.rotate(312 * a + 53 * i);
            p.scale(1 - a, 1 - a);
            p.setBrush(i % 2 ? QColor(0xffbe32) : QColor(0xfff4db));
            p.setPen(QPen(QColor(133, 81, 18, 162), .7));
            p.drawRect(QRectF(-3, -2, 6, 4));
            p.restore();
        }
    }
    for (int i : {-1, 1}) {
        const auto a = progress(t, .63 + i * .028, .895 + i * .028);
        const auto r = std::sin(pi * a) * (i == 1 ? 10 : 8);
        if (r < .1)
            continue;
        p.save();
        p.translate(x + i * (63 + 13 * a), 78 - 39 * a + i * 14);
        p.scale(r, r);
        p.setBrush(QColor(0xffdf59));
        p.setPen(QPen(QColor(0xb87c23), .1));
        p.drawPolygon(QPolygonF{{0, -1.45}, {.28, -.26}, {1, 0}, {.28, .26}, {0, 1.45},
                                {-.28, .26}, {-1, 0}, {-.28, -.26}});
        p.restore();
    }
    p.restore();
}

void drawStardust(QPainter &p, const QPixmap &paper, const QRectF &rect, qreal t) {
    p.save();
    p.translate(rect.topLeft());
    const auto w = rect.width(), h = rect.height();
    const int cols = qCeil(w / 3.);
    auto wave = [cols](int i) {
        const auto u = qreal(i) / cols;
        return .145 * (1 - u) + .033 * std::sin(10 * u) + .045 * sample(i + 1);
    };
    if (t < .69) {
        QPainterPath edge;
        for (int i = 0; i <= cols; ++i) {
            const auto y = h * (1 + wave(i) - t / .56);
            if (i)
                edge.lineTo(w * i / cols, y);
            else
                edge.moveTo(0, y);
        }
        auto sheet = edge;
        sheet.lineTo(w, 0);
        sheet.lineTo(0, 0);
        p.save();
        p.setClipPath(sheet, Qt::IntersectClip);
        p.drawPixmap(QRectF(0, 0, w, h), paper, paper.rect());
        p.setClipRect(QRectF(0, 0, w, h), Qt::IntersectClip);
        p.strokePath(edge, QPen(QColor(255, 175, 60, 83), 9));
        p.strokePath(edge, QPen(QColor(255, 251, 189), 3));
        p.restore();
    }
    p.setPen(Qt::NoPen);
    const int count = qRound(w * h / 100);
    for (int i = 1; i <= count; ++i) {
        const auto j = i * 6;
        const qreal u = sample(j), v = sample(j + 1);
        const qreal start = .56 * (1 - v + wave(qRound(u * cols)));
        const qreal age = (t - start) / (.20 + .13 * sample(j + 2));
        if (age < 0 || age >= 1)
            continue;
        const qreal size = (.9 + 2.3 * sample(j + 3)) * (1 - age * age);
        const auto x = w * u + (sample(j + 4) * 47 - 11) * age + 5 * std::sin(age * pi * 2 + i);
        const auto y = h * v - (22 + 60 * sample(j + 5)) * age;
        const auto glow = ease(age, 0, .1) * (1 - ease(age, .42, 1)) * ease(y, -27, 0);
        p.setOpacity(glow);
        p.setBrush(i % 3 == 0 ? QColor(255, 250, 217) : QColor(255, 183, 70));
        if (i % 9 == 0) {
            p.save();
            p.translate(x, y);
            p.rotate(age * 90);
            p.scale(size, size);
            p.setPen(QPen(QColor(250, 160, 36, 185), .32));
            p.setBrush(QColor(255, 251, 208));
            p.drawPolygon(QPolygonF{{0, -2.6}, {.43, -.43}, {2.1, 0}, {.43, .43},
                                    {0, 2.6}, {-.43, .43}, {-2.1, 0}, {-.43, -.43}});
            p.restore();
        } else {
            p.drawEllipse(QPointF(x, y), size * .65, size * .65);
        }
    }
    p.restore();
}
