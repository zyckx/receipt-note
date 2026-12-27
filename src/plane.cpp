#include "disposal.h"
#include <QPainter>
#include <QPainterPath>

void drawPaperPlane(QPainter &p, const QPixmap &paper, const QRectF &rect, const QRectF &stage, qreal t) {
    if (t == 0) {
        p.drawPixmap(rect, paper, paper.rect());
        return;
    }
    const auto ease = [t](qreal start, qreal end) {
        const qreal u = qBound(0., (t - start) / (end - start), 1.);
        return u * u * (3 - 2 * u);
    };
    const qreal fold = ease(0, .34), ridge = ease(.29, .47), pull = ease(.43, .58);
    const qreal launch = qMax(0., (t - .58) / .42), flight = launch * launch * (1.65 - .65 * launch);
    const qreal size = qMin(134., qMin(stage.width() * .48, stage.height() * .72));
    const qreal w = rect.width() * .5 * (1 - fold) + size * .35 * fold;
    const qreal h = rect.height() * (1 - fold) + size * fold;
    const QPointF start = rect.center() + QPointF(-.15, .06) * (size * pull);
    const qreal dx = stage.right() - size * .07 - start.x();
    const qreal dy = qMin(start.y() - stage.top() - size * .07, dx * .86);
    const QPointF direction(dx, -.45 * dy);
    const QPointF center = start + direction * flight - QPointF(0, .55 * dy * flight * flight);

    p.save();
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    if (launch > 0) {
        QPainterPath trail(start);
        trail.quadTo(start + direction * (.5 * flight), center);
        const qreal glow = ease(.62, .78) * (1 - ease(.85, 1));
        QLinearGradient streak(start, center);
        streak.setColorAt(.55 * flight, Qt::transparent);
        streak.setColorAt(1, QColor(255, 251, 232, qRound(240 * glow)));
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(streak, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(trail);
    }
    p.setOpacity(p.opacity() * (1 - ease(.85, 1)));
    p.translate(center);
    p.rotate(68 * ease(.28, .54) - 20 * flight);
    p.scale(1 - .93 * flight, 1 - .93 * flight);
    p.translate(0, -.5 * h);

    // Each corner flips across the diagonal from the nose to the corresponding wingtip.
    const QPointF keel(.105 * w * ridge, h * (1 - .2 * ridge));
    for (int side : {-1, 1}) {
        const qreal turn = side < 0 ? ease(0, .23) : ease(.065, .295);
        const QPointF wing(side * w, h * (1 - (side > 0 ? .08 : 0.) * ridge));
        const QPointF corner(side * w * (1 - turn + .18 * ridge), h * (turn - (.38 - .02 * side) * ridge));
        const auto facet = [&](QPointF end, QPointF edge, bool flap) {
            QPainterPath face;
            face.lineTo(end);
            face.lineTo(edge);
            face.closeSubpath();
            // Map the original printed triangle onto its projected vertices.
            const QPointF u = (flap ? edge : end - edge) / (side * w);
            const QPointF v = (flap ? end - edge : edge) / h;
            p.save();
            p.setClipPath(face, Qt::IntersectClip);
            p.setTransform(QTransform(u.x(), u.y(), v.x(), v.y(), 0, 0), true);
            p.drawPixmap(QRectF(-w, 0, 2 * w, h), paper, paper.rect());
            p.restore();
            if (flap && turn > .5) {
                QLinearGradient back(edge, wing);
                back.setColorAt(0, side < 0 ? QColor(131, 142, 155, 165) : QColor(241, 240, 232, 204));
                back.setColorAt(1, side < 0 ? QColor(255, 253, 243, 219) : QColor(161, 173, 186, 176));
                p.fillPath(face, back);
            } else {
                const qreal shade = flap ? .8 * turn : ridge * (side < 0 ? .86 : .48);
                p.fillPath(face, QColor(31, 41, 55, qRound(255 * shade)));
            }
            p.strokePath(face, QPen(QColor(35, 39, 48, qRound(80 * fold)), .8));
        };
        facet(wing + (corner - wing) * ridge, keel, false);
        facet(wing, corner, true);
    }
    p.restore();
}
