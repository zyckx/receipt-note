#include "skinart.h"
#include "ui.h"
#include <QPixmapCache>
#include <QResource>
#include <src/webp/decode.h>

void drawNaiwa(QPainter &p, int w, const QColor &body, const QString &serial, int pose) {
    p.save();
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    const qreal edge = w - 111;
    const QColor cocoa(0x523322);
    const auto round = [&](QRectF rect, qreal radius, QBrush fill, QPen pen = Qt::NoPen) {
        p.setPen(pen);
        p.setBrush(fill);
        p.drawRoundedRect(rect, radius, radius);
    };
    auto finish = [](qreal top, qreal bottom, QColor a, QColor b) {
        QLinearGradient g(0, top, 0, bottom);
        g.setColorAt(0, a);
        g.setColorAt(1, b);
        return g;
    };

    // A single moulded base carries the paper slot and the character's feet.
    for (int i = 9; i > 0; --i)
        round(QRectF(6 - i, 219 - i, w - 12 + i * 2, 37 + 2 * i), 18 + i, QColor(46, 28, 11, 13));
    round(QRectF(1, 203, w - 2, 51), 20, finish(203, 253, 0x845334, 0x482e22), QPen(QColor(0x372218), 1.));
    auto base = finish(196, 248, body.lighter(155), body.darker(153));
    base.setColorAt(.28, body.lighter(108));
    base.setColorAt(.79, body);
    round(QRectF(0, 196, w, 52), 19, base, QPen(body.darker(181), 1.));
    round(QRectF(2, 197, w - 4, 19), 10, finish(197, 216, 0xfff2bf, 0xf5ce77), QPen(body.darker(125), 1.));

    const QRectF shell(0, 5, edge, 207);
    round(shell.translated(1, 3), 30, body.darker(175));
    auto housing = finish(5, 212, body.lighter(141), body.darker(147));
    housing.setColorAt(.08, body.lighter(112));
    housing.setColorAt(.34, body);
    housing.setColorAt(.9, body.darker(106));
    round(shell, 29, housing, QPen(body.darker(177), 1.1));
    round(shell.adjusted(2, 2, -2, -3), 27, Qt::NoBrush, QPen(QColor(255, 255, 214, 110), 1.5));
    const auto rim = QRectF(art[Naiwa].screen).adjusted(0, 0, w - 334, 0);
    round(rim.translated(0, 1.5), 18, body.lighter(142));
    round(rim, 18, finish(45, 160, 0x60412a, 0x9c6d37));
    auto glass = finish(47, 158, 0xd7be92, 0xffedc5);
    glass.setColorAt(.08, skinAt(Naiwa).display);
    glass.setColorAt(.88, 0xfff6db);
    round(rim.adjusted(2, 2, -2, -2), 16, glass);

    // Recessed status lamp, receipt counter and speaker grille.
    round(QRectF(18, 21, 10, 10), 5, cocoa);
    round(QRectF(19.5, 22.5, 7, 7), 3.5, finish(22, 29, 0xc8ff99, 0x59a144));
    p.setPen(body.lightness() < 115 ? QColor(0xfff1d0) : cocoa);
    p.setFont(face(12, QFont::Bold, "Consolas"));
    p.drawText(QRectF(34, 15, edge - 119, 22), Qt::AlignLeft | Qt::AlignVCenter, serial);
    for (int i = 0; i < 5; ++i) {
        const qreal x = edge - 120 + i * 6;
        round(QRectF(x, 21, 3, 12), 1.5, QColor(255, 246, 211, 130));
        round(QRectF(x, 20, 3, 12), 1.5, QColor(61, 33, 14, 160));
    }

    p.translate(w - 138, 11);
    auto contact = [&](qreal x, qreal y, qreal spread, int opacity) {
        p.save();
        p.translate(x, y);
        p.scale(spread, 5.);
        QRadialGradient shadow(0, 0, 1);
        shadow.setColorAt(0, QColor(67, 35, 8, opacity));
        shadow.setColorAt(1, Qt::transparent);
        p.setPen(Qt::NoPen);
        p.setBrush(shadow);
        p.drawEllipse(QPointF(), 1., 1.);
        p.restore();
    };
    contact(85, 195, 59, pose >= 276 ? 180 : 65);
    if (pose < 268) {
        contact(63, 184, 22, 132);
        contact(102, 197, 24, 150);
    }

    drawNailongPose(p, {0, 0, 164, 205}, pose);
    p.restore();
}

QPixmap nailongStrip(int index) {
    // The two sheets used for the idle pose and eating animation stay lossless.
    const auto path = QString(":/naiwa/frames/%1.").arg(index) + (index < 2 ? "png" : "webp");
    QPixmap strip;
    if (QPixmapCache::find(path, &strip))
        return strip;
    QImage image;
    if (index < 2) {
        image.load(path);
    } else {
        const QResource data(path);
        image = QImage(1440, 720, QImage::Format_RGBA8888);
        if (!WebPDecodeRGBAInto(data.data(), data.size(), image.bits(), image.sizeInBytes(), image.bytesPerLine()))
            return {};
    }
    strip = QPixmap::fromImage(std::move(image));
    QPixmapCache::insert(path, strip);
    return strip;
}

void drawNailongPose(QPainter &p, QRectF bounds, int pose) {
    const auto strip = nailongStrip(pose / 10);
    const int fw = strip.width() / 5, fh = strip.height() / 2;
    const QRectF source((pose % 5) * fw, (pose % 10 / 5) * fh, fw, fh);
    p.drawPixmap(bounds, strip, source);
}
