#include "skinart.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <webp/encode.h>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QDebug>

// Build the material layers once. The application never loads the poster,
// example text, desktop background or the example receipt.
namespace {
QPainterPath silhouette(int skin) {
    auto &a = art[skin];
    QPainterPath path;
    if (skin != 3) {
        path.addRoundedRect(QRectF(a.shell).adjusted(.65, .65, -.65, -.65), a.radius, a.radius);
        return path;
    }
    path.moveTo(142, 124);
    path.lineTo(977, 124);
    path.quadTo(994, 124, 1008, 136);
    path.lineTo(1042, 166);
    path.quadTo(1057, 179, 1057, 198);
    path.lineTo(1057, 751);
    path.quadTo(1057, 772, 1042, 785);
    path.lineTo(1007, 821);
    path.quadTo(994, 834, 976, 834);
    path.lineTo(139, 834);
    path.quadTo(122, 834, 109, 821);
    path.lineTo(75, 786);
    path.quadTo(60, 772, 60, 750);
    path.lineTo(60, 200);
    path.quadTo(60, 182, 72, 170);
    path.lineTo(111, 135);
    path.quadTo(124, 124, 142, 124);
    return path;
}

// Repeat a clean strip on the same scanline to retain the bevels, ruling,
// brushed finish and lighting across a movable component.
void strip(QImage &img, QRect dest, int start, int width) {
    for (int y = dest.top(); y <= dest.bottom(); ++y) {
        auto row = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = dest.left(); x <= dest.right(); ++x)
            row[x] = row[start + (x - dest.left()) % width];
    }
}

void blankDisplay(QImage &img, QRect area, int sample) {
    // Match the shading at both ends of each scanline. Feather only in the
    // unused margin so that no pixels from the example text survive.
    for (int y = area.top(); y <= area.bottom(); ++y) {
        auto row = reinterpret_cast<QRgb *>(img.scanLine(y));
        int l = area.left(), r = area.right();
        auto exposure = [&](int x, int dir) {
            int diff = 0;
            for (int dy = -4; dy <= 4; ++dy) {
                auto orig = reinterpret_cast<const QRgb *>(img.constScanLine(y + dy));
                for (int k = 1; k <= 7; ++k) {
                    int i = x + dir * k;
                    diff += qGray(orig[i]) - qGray(orig[sample + i - l]);
                }
            }
            return qRound(diff / 63.);
        };
        int d0 = exposure(l, -1), d1 = exposure(r, 1);
        for (int x = l; x <= r; ++x) {
            int weight = qMin(17, qMin(qMin(x - l, r - x), qMin(y - area.top(), area.bottom() - y)));
            int offset = (d0 * (r - x) + d1 * (x - l)) / (r - l);
            QRgb a = row[x], b = row[sample + x - l];
            auto mix = [&](int before, int after) {
                return qBound(0, (before * (17 - weight) + (after + offset) * weight + 8) / 17, 255);
            };
            row[x] = qRgb(mix(qRed(a), qRed(b)), mix(qGreen(a), qGreen(b)), mix(qBlue(a), qBlue(b)));
        }
    }
}

void slotEnd(QImage &img, QRect dest, int sum) {
    for (int y = dest.top(); y <= dest.bottom(); ++y) {
        auto row = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = dest.left(); x <= dest.right(); ++x)
            row[x] = row[sum - x];
    }
}

void blankPanel(QImage &img, int skin) {
    switch (skin) {
    case 0:
        blankDisplay(img, {135, 237, 379, 284}, 532);
        strip(img, {682, 155, 98, 22}, 581, 69);
        strip(img, {240, 730, 637, 72}, 881, 98);
        strip(img, {128, 691, 111, 109}, 244, 82);
        break;
    case 1:
        blankDisplay(img, {163, 240, 321, 259}, 576);
        strip(img, {660, 154, 94, 23}, 535, 93);
        strip(img, {284, 736, 572, 76}, 860, 46);
        slotEnd(img, {169, 699, 111, 94}, 1119);
        strip(img, {280, 699, 15, 94}, 340, 15);
        break;
    case 2:
        blankDisplay(img, {114, 224, 407, 320}, 563);
        strip(img, {668, 175, 97, 25}, 511, 97);
        strip(img, {254, 734, 612, 47}, 869, 42);
        slotEnd(img, {112, 707, 128, 57}, 1114);
        break;
    case 3:
        strip(img, {164, 281, 320, 236}, 549, 320);
        strip(img, {550, 188, 75, 21}, 469, 36);
        strip(img, {258, 754, 600, 81}, 861, 85);
        strip(img, {156, 711, 114, 95}, 368, 60);
        break;
    }
}

void cleanLegend(QImage &img, int skin, int i) {
    auto b = art[skin].key[i];
    // Alternate commands reuse the unlettered keycap.
    if (i >= 5 || i == 0)
        return;
    if (i == 4) {
        const QRect label[] = {
            {772, 581, 200, 56}, {830, 561, 71, 65}, {822, 598, 140, 44}, {806, 595, 154, 50}};
        const int source[] = {743, 796, 810, 776};
        strip(img, label[skin], source[skin], 12);
    } else if (skin == 2) {
        strip(img, b, 591, b.width());
    } else if (skin == 1) {
        strip(img, {b.center().x() - 28, b.top() + 18, 57, 50}, b.left() + 14, 3);
    } else {
        strip(img, {b.center().x() - 28, b.center().y() - 28, 56, 56}, b.left() + 11, 5);
    }
}

// Source coordinates on the renders. Keep the printed mark independent of
// the paper so the runtime can reflow its own text and cut the lower edge.
struct PaperArt {
    QRect sheet, title;
    int lastBlankRow;
};
constexpr PaperArt receipt[] = {
    {{261, 734, 594, 554}, {370, 791, 380, 35}, 1268},
    {{295, 741, 530, 536}, {375, 796, 372, 33}, 1260},
    {{273, 738, 570, 552}, {371, 792, 380, 34}, 1268},
    {{277, 759, 564, 528}, {358, 817, 396, 35}, 1265},
};

bool bakePaper(const QImage &img, int skin) {
    const auto &a = receipt[skin];
    QImage title(a.title.size(), QImage::Format_ARGB32);
    for (int y = 0; y < title.height(); ++y) {
        auto dst = reinterpret_cast<QRgb *>(title.scanLine(y));
        for (int x = 0; x < title.width(); ++x) {
            // The paper grain in these crops stays above 227. Keep the
            // continuous ink coverage, including worn strokes and halftones.
            int value = qGray(img.pixel(a.title.x() + x, a.title.y() + y));
            dst[x] = qRgba(0, 0, 0, qBound(0, (227 - value) * 255 / 199, 255));
        }
    }

    // Separate the paper's broad lighting from the fine directional grain.
    // All four designs have full-width blank bands above and below the ink,
    // and an uninterrupted sample of fibres to the right of the list.
    auto smooth = [](const QImage &image, QSize size) {
        return image.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    };
    QImage levels(12, 2, QImage::Format_RGB32);
    QPainter paint(&levels);
    for (int j = 0; j < 2; ++j) {
        int top = j == 0 ? a.sheet.top() + 28 : a.lastBlankRow - 18;
        auto band = img.copy(a.sheet.x() + 8, top, a.sheet.width() - 16, 18);
        paint.drawImage(0, j, smooth(band, {levels.width(), 1}));
    }
    paint.end();
    const QImage tone = smooth(levels, a.sheet.size());
    const QImage fibres = img.copy(561, 900, 224, 195);
    const QImage localTone = smooth(smooth(fibres, {12, 10}), fibres.size());
    // Stable non-periodic patches preserve the fibre direction without
    // producing stripes, mirrored lettering or a visible centre seam.
    constexpr int patch = 23;
    QRandomGenerator random(1729 + skin);
    QList<QPoint> samples((a.sheet.width() + patch - 1) / patch);
    QImage sheet(a.sheet.size(), QImage::Format_RGB32);
    for (int y = a.sheet.top(); y <= a.sheet.bottom(); ++y) {
        const int v = y - a.sheet.top();
        if (v % patch == 0)
            for (auto &pos : samples)
                pos = {random.bounded(fibres.width() - patch), random.bounded(fibres.height() - patch)};
        auto dst = reinterpret_cast<QRgb *>(sheet.scanLine(v));
        for (int x = a.sheet.left(); x <= a.sheet.right(); ++x) {
            const int u = x - a.sheet.left();
            const int edge = qMin(u, a.sheet.right() - x);
            const QPoint pos = samples[u / patch] + QPoint(u % patch, v % patch);
            QRgb grain = fibres.pixel(pos), mean = localTone.pixel(pos), base = tone.pixel(u, v);
            // Keep the slot's real contact shadow and the unprinted margins.
            // The outside few pixels taper on the original artwork.
            int sx = x;
            if (edge < 7)
                sx += (x < a.sheet.center().x() ? 1 : -1) * (13 - 2 * edge);
            const int sy = y <= a.lastBlankRow ? y : 2 * a.lastBlankRow - y;
            const int mix = qBound(0, qMin(v - 20, edge - 10), 16);
            const QRgb rim = mix < 16 ? img.pixel(sx, sy) : 0;
            const int light = edge == 0 ? 8 : edge == 1 ? 3 : 0;
            auto channel = [&](int shift) {
                auto part = [shift](QRgb c) { return int((c >> shift) & 255); };
                int value = part(base) + part(grain) - part(mean);
                return qBound(0, (mix * value + (16 - mix) * part(rim) + 8) / 16 + light, 255);
            };
            dst[u] = qRgb(channel(16), channel(8), channel(0));
        }
    }
    return sheet.save(QString("skins/paper%1.png").arg(skin), "PNG", 0) &&
           title.save(QString("skins/title%1.png").arg(skin), "PNG", 0);
}

bool bake(const QDir &source, int skin) {
    const auto files = source.entryList({QString("0%1-*.png").arg(skin + 1)}, QDir::Files);
    if (files.size() != 1)
        return false;
    const auto &a = art[skin];
    auto img = QImage(source.filePath(files.first())).convertToFormat(QImage::Format_RGB32);
    if (!img.rect().contains(a.shell) || !img.rect().contains(receipt[skin].sheet) || !bakePaper(img, skin))
        return false;
    const int h = SkinArt::rowHeight;
    QImage keys(a.shell.width(), h * 3, QImage::Format_ARGB32_Premultiplied);
    keys.fill(Qt::transparent);
    QPainter k(&keys);
    k.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < 7; ++i) {
        const auto b = a.key[i];
        QRect dst(b.x() - a.shell.x(), i >= 5 ? 2 * h : 0, b.width(), b.height());
        k.drawImage(dst, img, b);
        cleanLegend(img, skin, i);
        if (i < 5)
            k.drawImage(dst.translated(0, h), img, b);
    }
    QPainterPath clip;
    const int radii[] = {10, 24, 13, 9};
    clip.addRoundedRect(QRectF(0, 2 * h, a.blade.width(), a.blade.height()), radii[skin], radii[skin]);
    k.setClipPath(clip);
    k.drawImage(QPoint(0, 2 * h), img, a.blade);
    k.end();
    blankPanel(img, skin);

    QImage body(a.shell.size(), QImage::Format_ARGB32_Premultiplied);
    body.fill(Qt::transparent);
    QPainter p(&body);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(-a.shell.topLeft());
    p.setClipPath(silhouette(skin));
    p.drawImage(0, 0, img);
    p.end();
    return body.save(QString("skins/body%1.png").arg(skin), "PNG", 0) &&
           keys.save(QString("skins/keys%1.png").arg(skin), "PNG", 0);
}
} // namespace
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc == 3) {
        const auto image = QImage(app.arguments().at(1)).convertToFormat(QImage::Format_RGBA8888);
        if (image.size() != QSize(1440, 720))
            return 1;
        uint8_t *encoded = nullptr;
        const auto size = WebPEncodeRGBA(image.constBits(), image.width(), image.height(), image.bytesPerLine(),
                                         85.f, &encoded);
        QFile out(app.arguments().at(2));
        const bool ok = size && out.open(QIODevice::WriteOnly) &&
                        out.write(reinterpret_cast<const char *>(encoded), size) == qint64(size) && out.flush();
        WebPFree(encoded);
        return ok ? 0 : 1;
    }
    QDir source(app.arguments().at(1));
    QDir().mkpath("skins");
    for (int i = 0; i < 4; ++i)
        if (!bake(source, i)) {
            qCritical() << "Cannot build skin" << i << source.path();
            return 1;
        }
}
