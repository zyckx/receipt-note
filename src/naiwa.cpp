#include "ui.h"
#include "skinart.h"
#include <QPainterPath>
#include <cmath>

void drawNaiwa(QPainter &p, int w, const QColor &body, const QString &serial, int laughMs) {
    const qreal mid = w * .5;
    const QColor cocoa(0x482218), caramel(0x99502b), cream(0xffeca9);
    // Six short beats during feed. The control surfaces stay still under the mouse.
    const qreal phase = laughMs < 0 ? 0 : laughMs * 3.14159265 / 150.;
    const qreal bounce = std::sin(phase) * std::sin(phase);
    const qreal tip = std::sin(phase * .5) * bounce;
    auto glaze = [](QRectF r, QColor light, QColor base, QColor edge) {
        QRadialGradient g(r.center(), r.width() * .64, r.topLeft() + QPointF(.34 * r.width(), .23 * r.height()));
        g.setColorAt(0, light);
        g.setColorAt(.61, base);
        g.setColorAt(1, edge);
        return g;
    };
    auto oval = [&](QRectF r, QBrush fill, QColor edge = Qt::transparent, qreal width = 1.) {
        p.setPen(edge.alpha() ? QPen(edge, width) : QPen(Qt::NoPen));
        p.setBrush(fill);
        p.drawEllipse(r);
    };
    p.save();
    for (int i = 10; i > 0; --i)
        oval(QRectF(13 - i, 228 - i, w - 26 + 2 * i, 24 + 2 * i), QColor(47, 21, 11, 12));

    QPainterPath pear;
    pear.moveTo(mid, 20);
    pear.cubicTo(mid - 102, 5, 39, 75, 18, 151);
    pear.cubicTo(-4, 248, 62, 254, mid, 249);
    pear.cubicTo(w - 62, 254, w + 4, 248, w - 18, 151);
    pear.cubicTo(w - 39, 75, mid + 102, 5, mid, 20);
    const auto shell = pear.boundingRect();
    p.fillPath(pear.translated(0, 5), body.darker(205));
    p.fillPath(pear, glaze(shell, body.lighter(151), body, body.darker(134)));
    p.strokePath(pear, QPen(cocoa, 2.2));
    p.save();
    p.setClipPath(pear);
    p.strokePath(pear.translated(0, 3), QPen(QColor(255, 253, 198, 137), 3));
    oval(QRectF(37, 68, w - 74, 198), glaze(shell, 0xffffeb, 0xffefb3, 0xeaa955), QColor(143, 71, 9, 95), 1.4);
    p.restore();

    for (int side : {-1, 1}) {
        p.save();
        if (side == 1) {
            p.translate(w, 0);
            p.scale(-1, 1);
        }
        // The two brown paws wrap around the belly, with the tools set into their pads.
        p.setPen(QPen(cocoa, 51, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(38, 113, 29, 165);
        p.setPen(QPen(caramel, 47, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(38, 113, 29, 165);
        p.setPen(QPen(QColor(0x653420), 42, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(39, 116, 30, 164);
        p.save();
        p.translate(32, 177);
        p.rotate(-11 + 17 * bounce);
        for (int j = 0; j < 3; ++j) {
            QRectF toe(-15 + j * 11, 1 - j * 2, 15, 20);
            oval(toe, glaze(toe, 0xd09165, 0x96512e, 0x542b1e), cocoa, 1.4);
        }
        p.restore();
        const QRectF foot(3, 218, 46, 34);
        oval(foot, glaze(foot, 0xca8555, 0x77422b, 0x3b1c19), cocoa, 1.8);
        for (int j = 0; j < 3; ++j)
            oval(QRectF(4 + j * 11, 237 + j * 2, 14, 12), QColor(0x995436), cocoa, 1.3);
        const QRectF ear(40, 42, 37, 37);
        oval(ear, glaze(ear, body.lighter(150), body, body.darker(155)), cocoa, 1.8);
        p.restore();
    }

    // Move the eyes and jaw about the cheeks, leaving the editor and the paper slot anchored.
    p.save();
    p.translate(mid + tip * 5, 53 - 4 * bounce);
    p.rotate(4 * tip);
    for (int side : {-1, 1}) {
        const qreal cx = side * (34 + bounce * 5), cy = -24 + side * (1 + tip);
        const QRectF socket(cx - 29, cy - 28, 58, 54);
        oval(socket, glaze(socket, body.lighter(160), body, body.darker(142)), cocoa, 2);
        const QRectF eye(cx - 23, cy - 23, 46, 45);
        oval(eye, glaze(eye, 0xffffff, 0xfffee4, 0xdaac58), cocoa, 1.6);
        const QPointF look(cx - side * (4 + bounce * 2), cy + 3 - 11 * bounce);
        const auto iris = QRectF(look.x() - 16, look.y() - 16, 32, 32);
        oval(iris, glaze(iris, 0xdffc77, 0x88cb51, 0x286042), 0x252418, 1.6);
        oval(iris.adjusted(3, 2, -3, -4), QColor(0x1b1417));
        oval(iris.adjusted(7, 5, -16, -18), Qt::white);
        oval(iris.adjusted(21, 18, -7, -10), QColor(0xffffd1));
        p.save();
        p.translate(side * 64, 2);
        p.scale(1 + .3 * bounce, 1 + bounce);
        oval(QRectF(-13, -5, 26, 11), QColor(250, 98, 50, 151));
        p.restore();
        if (bounce > .1) {
            p.save();
            p.translate(side * (65 + 17 * bounce), -24 - 11 * bounce);
            p.rotate(-side * 62);
            p.scale(bounce, bounce);
            QPainterPath tear;
            tear.moveTo(0, -10);
            tear.cubicTo(-20, 15, 20, 15, 0, -10);
            p.fillPath(tear, QColor(0x67deff));
            p.strokePath(tear, QPen(cocoa, 1.4));
            oval(QRectF(-4, -1, 3, 5), Qt::white);
            p.restore();
        }
        for (int j = -1; j <= 1; ++j) {
            p.setPen(QPen(QColor(0xa7401c), 1.6, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(side * 64 + j * 5, 1), QPointF(side * 64 + j * 5 - 2, 4));
        }
    }
    QPainterPath grin;
    const qreal bottom = 18 + bounce * 11;
    grin.moveTo(-45 - 6 * bounce, -3);
    grin.cubicTo(-14, 5 - bounce * 11, 14, 4 - bounce * 11, 45 + 6 * bounce, -5);
    grin.cubicTo(32, bottom + 3, -19, bottom + 17, -45 - 6 * bounce, -3);
    p.fillPath(grin, QColor(0x461622));
    p.save();
    p.setClipPath(grin);
    oval(QRectF(-22, bottom - 9, 51, 24), QColor(0xf06463), 0x8f2d2c);
    oval(QRectF(-13, bottom - 7, 19, 5), QColor(0xffa47e));
    p.setBrush(0xfff9d5);
    p.setPen(QPen(cocoa, 1));
    p.drawRoundedRect(QRectF(-19, -10, 14, 19), 3, 3);
    p.drawRoundedRect(QRectF(-5, -10, 12, 17), 3, 3);
    p.restore();
    p.strokePath(grin, QPen(cocoa, 2.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.restore();

    const QRectF rim = art[Naiwa].screen.adjusted(0, 0, w - 334, 0);
    p.setPen(QPen(QColor(0xfffae5), 2));
    p.setBrush(caramel);
    p.drawRoundedRect(rim.translated(0, 2), 23, 23);
    p.setPen(QPen(cocoa, 1.6));
    p.setBrush(cream);
    p.drawRoundedRect(rim, 23, 23);
    QLinearGradient glass(rim.topLeft(), rim.bottomLeft());
    glass.setColorAt(0, 0xc4a76b);
    glass.setColorAt(.09, skinAt(Naiwa).display);
    glass.setColorAt(1, 0xfff5d4);
    p.setBrush(glass);
    p.setPen(QPen(caramel, 1.1));
    p.drawRoundedRect(rim.adjusted(5, 5, -5, -5), 18, 18);
    p.setFont(face(11, QFont::Bold, "Consolas"));
    p.setPen(cocoa);
    p.drawText(QRectF(mid - 114, 199, 57, 19), Qt::AlignCenter, serial);
    for (int j = -2; j <= 2; ++j) {
        const int h = 7 - 2 * std::abs(j);
        p.setPen(QPen(caramel, 3, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(mid + 83 + j * 6, 210 - h), QPointF(mid + 83 + j * 6, 210 + h));
    }
    p.restore();
}
