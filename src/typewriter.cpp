#include "ui.h"
#include <QPainterPath>

void drawTypewriter(QPainter &p, int w, const QColor &body, const QString &serial) {
    p.save();
    const QColor brass(0xd3ad72), ebony(0x302925);
    auto cylinder = [&](QRectF box, bool polished) {
        QLinearGradient g(box.topLeft(), box.bottomLeft());
        g.setColorAt(0, polished ? 0x725234 : 0x1d1a19);
        g.setColorAt(.18, polished ? 0xebce98 : 0x524d46);
        g.setColorAt(.32, polished ? 0xffedc6 : 0x3f3935);
        g.setColorAt(.71, polished ? 0xa37b4c : 0x1a1817);
        g.setColorAt(1, polished ? 0x664627 : 0x302a26);
        p.setPen(QPen(QColor(31, 22, 19, 190), .8));
        p.setBrush(g);
        p.drawRoundedRect(box, 2, 2);
    };

    // The exposed paper and the carriage have independent silhouettes above the keyboard.
    p.setPen(Qt::NoPen);
    for (int i = 8; i > 0; --i) {
        p.setBrush(QColor(35, 21, 13, 3 + (8 - i) * 2));
        p.drawRoundedRect(41 - i, 8 - i, w - 80 + 2 * i, 118 + 2 * i, 2 + i, 2 + i);
        p.drawRoundedRect(3 - i, 212 - i, w - 6 + 2 * i, 43 + 2 * i, 11 + i, 11 + i);
    }
    cylinder({16., 78., w - 32., 12.}, true);
    QLinearGradient paper(0, 4, 0, 118);
    paper.setColorAt(0, 0xfffdf4);
    paper.setColorAt(.69, 0xf9f3e5);
    paper.setColorAt(.9, 0xefe7d2);
    paper.setColorAt(1, 0xbca989);
    p.setPen(QPen(QColor(0xbcad95), .8));
    p.setBrush(paper);
    p.drawRoundedRect(40, 4, w - 80, 114, 1, 1);
    p.fillRect(41, 5, w - 82, 1, Qt::white);
    p.fillRect(41, 6, 1, 102, QColor(255, 255, 255, 175));
    p.fillRect(w - 43, 6, 2, 102, QColor(137, 91, 35, 23));

    QPainterPath deck;
    deck.moveTo(37, 108);
    deck.lineTo(w - 37, 108);
    deck.quadTo(w - 18, 108, w - 16, 129);
    deck.lineTo(w - 1, 216);
    deck.quadTo(w + 3, 240, w - 15, 240);
    deck.lineTo(15, 240);
    deck.quadTo(-3, 240, 1, 216);
    deck.lineTo(16, 129);
    deck.quadTo(18, 108, 37, 108);
    deck.closeSubpath();
    p.setPen(QPen(body.darker(216), 1));
    p.setBrush(ebony);
    p.drawPath(deck.translated(0, 10));
    p.setBrush(body.darker(155));
    p.drawPath(deck.translated(0, 7));
    QLinearGradient enamel(0, 111, 0, 240);
    enamel.setColorAt(0, body.darker(125));
    enamel.setColorAt(.13, body.lighter(132));
    enamel.setColorAt(.32, body);
    enamel.setColorAt(.7, body.darker(116));
    enamel.setColorAt(.85, body.lighter(117));
    enamel.setColorAt(.98, body);
    enamel.setColorAt(1, body.darker(140));
    p.setBrush(enamel);
    p.drawPath(deck);
    p.setPen(QPen(QColor(255, 243, 211, 108), 1));
    p.drawLine(13, 239, w - 13, 239);
    p.fillRect(17, 244, w - 34, 1, QColor(0xd5ad69));

    QPainterPath well;
    well.moveTo(42, 133);
    well.lineTo(w - 42, 133);
    well.quadTo(w - 32, 133, w - 30, 143);
    well.lineTo(w - 22, 198);
    well.quadTo(w - 20, 213, w - 34, 213);
    well.lineTo(34, 213);
    well.quadTo(20, 213, 22, 198);
    well.lineTo(30, 143);
    well.quadTo(32, 133, 42, 133);
    well.closeSubpath();
    p.setPen(QPen(QColor(255, 224, 167, 140), 1.8));
    p.setBrush(body.darker(165));
    p.drawPath(well.translated(0, 1));
    QLinearGradient bed(0, 133, 0, 213);
    bed.setColorAt(0, 0x1b1513);
    bed.setColorAt(.10, 0x463936);
    bed.setColorAt(.48, 0x2a211e);
    bed.setColorAt(.91, 0x3a312d);
    bed.setColorAt(1, 0x211b17);
    p.setBrush(bed);
    p.setPen(QPen(QColor(0x291b17), 2));
    p.drawPath(well);

    cylinder({8., 111., w - 16., 16.}, false);
    for (int x = w / 2, i = 0; x < w - 51; x += 4, ++i) {
        int h = i % 5 ? 2 : 4;
        for (int tick : {x, w - x})
            p.fillRect(QRectF(tick, 115, .8, h), QColor(237, 214, 170, 177));
    }
    cylinder({23., 121., w - 46., 5.}, true);
    for (int side : {0, 1}) {
        p.save();
        if (side) {
            p.translate(w, 0);
            p.scale(-1, 1);
        }
        p.setPen(QPen(ebony, 8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(22, 86, 28, 118);
        p.setPen(QPen(brass.darker(124), 4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(21, 86, 27, 118);
        cylinder({6, 67, 29, 33}, false);
        cylinder({33, 76, 6, 15}, true);
        cylinder({3, 106, 17, 24}, false);
        for (int x = 5; x < 19; x += 3)
            p.fillRect(x, 108, 1, 20, QColor(225, 206, 182, 68));
        cylinder({42, 100, 10, 27}, true);
        cylinder({64, 118, 11, 10}, false);
        p.setPen(QPen(QColor(255, 215, 199, 87), 1.6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(18, 136, 5, 215);
        for (int i = 0; i < 4; ++i) {
            p.fillRect(35 - i, 187 + 5 * i, 20, 2, QColor(15, 11, 9, 190));
            p.fillRect(35 - i, 189 + 5 * i, 20, 1, QColor(250, 215, 170, 52));
        }
        p.restore();
    }

    const QRectF plate(w / 2. - 33, 146, 66, 22);
    cylinder(plate, true);
    p.setPen(QPen(QColor(0x694728), .8));
    p.setBrush(ebony);
    p.drawRoundedRect(plate.adjusted(2, 2, -2, -2), 2, 2);
    p.setFont(face(10, QFont::DemiBold, "Consolas"));
    p.setPen(QColor(0xffe4ac));
    p.drawText(plate, Qt::AlignCenter, serial);
    p.setBrush(brass);
    p.setPen(Qt::NoPen);
    for (int x : {w / 2 - 26, w / 2 + 26})
        p.drawEllipse(QPointF(x, 157), 1.4, 1.4);
    p.restore();
}
