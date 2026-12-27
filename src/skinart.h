#pragma once
#include <QRect>
#include <array>

// Source coordinates on the approved renders. All live controls and the preview
// use this same mapping. Only the unoccupied bands grow for wider paper.
struct SkinArt {
    static constexpr int rowHeight = 105;
    static constexpr int canvasHeight = 278;
    QRect shell, screen, serial, editor;
    std::array<QRect, 7> key; // tools, action, minimize, power
    QRect blade;
    int paperY, splitHeader, splitKeys;
    int radius, capRadius;
    qreal scale() const { return 334. / shell.width(); }
    QRectF map(QRect r, int extra = 0) const {
        const auto k = scale();
        return {12 + (r.x() - shell.x()) * k + extra, 10 + (r.y() - shell.y()) * k, r.width() * k,
                r.height() * k};
    }
    QRectF cap(int i, int width) const { return map(key[i], i >= 4 ? width - 334 : 0); }
    QRect entry(int width) const { return map(editor).toRect().adjusted(0, 0, width - 334, 0); }
    int paperTop() const { return qRound(10 + (paperY - shell.y()) * scale()); }
};

inline constexpr SkinArt art[] = {{{71, 103, 981, 699},
                                   {115, 224, 894, 308},
                                   {682, 153, 96, 27},
                                   {159, 251, 809, 265},
                                   {{{114, 565, 127, 87},
                                     {260, 565, 122, 87},
                                     {400, 565, 122, 87},
                                     {540, 565, 122, 87},
                                     {720, 568, 290, 85},
                                     {838, 147, 37, 39},
                                     {920, 145, 39, 41}}},
                                   {135, 694, 51, 53},
                                   734,
                                   571,
                                   689,
                                   10,
                                   10},
                                  {{73, 90, 973, 722},
                                   {142, 225, 835, 292},
                                   {657, 152, 99, 27},
                                   {189, 258, 741, 246},
                                   {{{164, 549, 92, 93},
                                     {293, 549, 91, 93},
                                     {420, 549, 92, 93},
                                     {548, 549, 92, 93},
                                     {757, 546, 215, 101},
                                     {815, 136, 59, 60},
                                     {906, 136, 59, 60}}},
                                   {191, 705, 84, 51},
                                   741,
                                   558,
                                   692,
                                   131,
                                   48},
                                  {{72, 102, 976, 679},
                                   {87, 118, 946, 576},
                                   {666, 170, 100, 35},
                                   {154, 263, 814, 273},
                                   {{{151, 592, 56, 55},
                                     {266, 592, 57, 55},
                                     {384, 592, 57, 55},
                                     {500, 592, 57, 55},
                                     {785, 586, 205, 68},
                                     {831, 165, 43, 43},
                                     {922, 163, 46, 46}}},
                                   {139, 716, 70, 35},
                                   738,
                                   563,
                                   683,
                                   99,
                                   10},
                                  {{59, 123, 999, 712},
                                   {120, 259, 878, 280},
                                   {548, 185, 78, 25},
                                   {176, 276, 769, 259},
                                   {{{145, 576, 104, 89},
                                     {276, 576, 104, 89},
                                     {406, 576, 103, 89},
                                     {536, 576, 103, 89},
                                     {758, 576, 231, 89},
                                     {681, 178, 36, 40},
                                     {898, 173, 84, 48}}},
                                   {161, 714, 96, 62},
                                   759,
                                   486,
                                   675,
                                   41,
                                   12}};
