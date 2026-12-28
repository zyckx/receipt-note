#pragma once

#include <QPixmap>

void drawCrumple(QPainter &p, const QPixmap &paper, const QRectF &rect, const QRectF &stage, qreal t);
void drawPaperPlane(QPainter &p, const QPixmap &paper, const QRectF &rect, const QRectF &stage, qreal t);
void drawStardust(QPainter &p, const QPixmap &paper, const QRectF &rect, qreal t);
void drawNailongEat(QPainter &p, const QPixmap &paper, const QRectF &rect, const QRectF &stage, qreal t);
