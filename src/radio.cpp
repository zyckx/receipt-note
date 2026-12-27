#include "ui.h"
#include <QPainterPath>

void drawRadio(QPainter &p, int w, const QColor &body, const QString &serial) {
    p.save();
    const int d = w - 334;
    const QColor cream(0xfff5d9), brass(0xac8d50), charcoal(0x343a33), coral(0xf65e43);
    const QColor ink = body.lightness() < 120 ? cream : QColor(0x214b44);
    auto ramp = [](QRectF r, QColor top, QColor bottom) {
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0, top);
        g.setColorAt(1, bottom);
        return g;
    };
    auto inset = [&](QRectF r, qreal radius, const QBrush &fill) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 236, 146));
        p.drawRoundedRect(r.translated(0, 1.3), radius, radius);
        p.setBrush(ramp(r, QColor(0x38392f), QColor(0x9d967f)));
        p.drawRoundedRect(r, radius, radius);
        p.setBrush(fill);
        p.drawRoundedRect(r.adjusted(1.6, 2, -1.6, -1), radius - 1, radius - 1);
    };

    // Swept shoulders and a short Bakelite plinth above the rubber feet.
    QPainterPath shell;
    shell.moveTo(0, 208);
    shell.lineTo(0, 73);
    shell.cubicTo(0, 21, 22, 0, 95, 0);
    shell.lineTo(w - 95, 0);
    shell.cubicTo(w - 22, 0, w, 21, w, 73);
    shell.lineTo(w, 208);
    shell.quadTo(w, 237, w - 29, 237);
    shell.lineTo(29, 237);
    shell.quadTo(0, 237, 0, 208);
    p.setPen(Qt::NoPen);
    for (int i = 9; i >= 1; --i) {
        p.setBrush(QColor(24, 25, 18, 4 + (10 - i) * 2));
        p.drawRoundedRect(QRectF(10 - i, 99, w - 18 + 2 * i, 143 + i), 27, 30);
    }
    p.setBrush(charcoal.darker(142));
    for (int x : {34, w - 80})
        p.drawRoundedRect(QRectF(x, 231, 46, 11), 4, 4);
    auto glaze = ramp(shell.boundingRect(), body.lighter(136), body.darker(157));
    glaze.setColorAt(.08, body.lighter(111));
    glaze.setColorAt(.38, body);
    glaze.setColorAt(.85, body.darker(110));
    glaze.setColorAt(.97, body.darker(121));
    p.fillPath(shell.translated(0, 2.5), body.darker(221));
    p.fillPath(shell, glaze);
    p.save();
    p.setClipPath(shell);
    QLinearGradient sides(0, 0, w, 0);
    sides.setColorAt(0, QColor(16, 27, 24, 99));
    sides.setColorAt(6. / w, QColor(255, 255, 247, 115));
    sides.setColorAt(17. / w, Qt::transparent);
    sides.setColorAt(1 - 19. / w, Qt::transparent);
    sides.setColorAt(1 - 6. / w, QColor(19, 25, 22, 74));
    sides.setColorAt(1, QColor(18, 25, 23, 154));
    p.fillPath(shell, sides);
    p.strokePath(shell.translated(0, 2.2), QPen(QColor(255, 255, 246, 144), 1.1));
    p.fillRect(0, 203, w, 34, QColor(28, 42, 35, 46));
    p.fillRect(0, 203, w, 1, QColor(255, 255, 236, 151));
    p.fillRect(0, 231, w, 1, QColor(0xe6cb88));
    p.restore();

    // Recessed ivory key island and the bevel around the display glass.
    const QRectF deck(w - 109, 49, 98, 151);
    inset(deck, 17, ramp(deck, cream, QColor(0xd6c9a8)));
    p.setPen(QPen(QColor(255, 255, 255, 169), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(deck.adjusted(3, 3, -3, -3), 14, 14);
    p.setPen(QPen(QColor(98, 77, 42, 65), 1));
    p.drawLine(w - 98, 146, w - 20, 146);
    const QRectF screen(18, 51, 202 + d, 119);
    inset(screen, 15, ramp(screen, brass, cream));
    auto glass = ramp(screen, QColor(0xa39e82), QColor(0xf7f2d8));
    glass.setColorAt(.12, QColor(0xe1e2c8));
    glass.setColorAt(.26, QColor(0xf0f0d9));
    glass.setColorAt(.92, QColor(0xedebd4));
    p.setPen(QPen(QColor(0x716b4c), 1.2));
    p.setBrush(glass);
    p.drawRoundedRect(screen.adjusted(4, 4, -4, -4), 11, 11);

    // Small perforated speaker and raised logotype.
    p.setPen(Qt::NoPen);
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 8; ++i) {
            const QPointF dot(37 + i * 4.4 + (j % 2) * 2.2, 23 + j * 4.5);
            p.setBrush(QColor(255, 255, 235, 134));
            p.drawEllipse(dot + QPointF(0, .8), 1.35, 1.35);
            p.setBrush(charcoal);
            p.drawEllipse(dot, 1.25, 1.25);
        }
    auto logo = face(12, QFont::Bold, "Georgia");
    logo.setItalic(true);
    logo.setLetterSpacing(QFont::AbsoluteSpacing, .35);
    p.setFont(logo);
    p.setPen(QColor(255, 255, 240, 134));
    p.drawText(QRect(73, 21, 110, 21), Qt::AlignCenter, "RECEIPT NOTE");
    p.setPen(ink);
    p.drawText(QRect(73, 20, 110, 21), Qt::AlignCenter, "RECEIPT NOTE");
    p.setFont(face(10, QFont::DemiBold, "Consolas"));
    p.drawText(QRect(179 + d, 20, 60, 21), Qt::AlignCenter, serial);

    const QRectF dial(18, 176, 202 + d, 22);
    inset(dial, 8, ramp(dial, QColor(0x15231e), QColor(0x405048)));
    p.setPen(QPen(QColor(0xe4cf92), .85));
    for (int i = 0; 28 + i * 4 < dial.right() - 8; ++i) {
        const int x = 28 + i * 4;
        p.drawLine(x, 181, x, i % 5 ? 185 : 189);
        if (!(i % 5))
            p.drawLine(x, 192, x, 194);
    }
    p.fillRect(93 + d / 3, 178, 2, 19, coral);
    p.setBrush(coral);
    p.setPen(Qt::NoPen);
    p.drawPolygon(QPolygon{{89 + d / 3, 178}, {99 + d / 3, 178}, {94 + d / 3, 184}});
    p.setBrush(QColor(255, 255, 255, 32));
    p.drawRoundedRect(dial.adjusted(3, 2, -3, -11), 5, 5);
    p.restore();
}
