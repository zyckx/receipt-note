#include "sound.h"
#include "skinart.h"
#include <QFile>
#include <QRandomGenerator>
#include <cmath>

QVector<qint16> renderPrinterSound(int profile, const QString &name) {
    if (profile == 0)
        return synthesizeCue(name, false);

    if (profile == Naiwa) {
        QFile clip(":/naiwa/" + name + ".pcm");
        if (!clip.open(QIODevice::ReadOnly))
            return {};
        // Embedded mono PCM matches the Windows output format (48 kHz, signed 16-bit).
        QVector<qint16> pcm(clip.size() / sizeof(qint16));
        clip.read(reinterpret_cast<char *>(pcm.data()), clip.size());
        return pcm;
    }

    constexpr int ms = cueSampleRate / 1000;
    constexpr double pi = 3.141592653589793;
    QRandomGenerator random(QRandomGenerator::global()->generate());
    QVector<double> mix;
    // A zero end frequency selects band-limited friction instead of a motor sweep.
    auto layer = [&](int at, int length, int hz, int endHz, double gain, bool impact = false) {
        const int start = at * ms, n = length * ms;
        if (mix.size() < start + n)
            mix.resize(start + n);
        const double fast = 1 - std::exp(-4 * pi * hz / cueSampleRate);
        const double slow = 1 - std::exp(-pi * hz / cueSampleRate);
        double upper = 0, lower = 0, phase = 0;
        for (int i = 0; i < n; ++i) {
            const double t = double(i) / (n - 1);
            const double envelope = impact ? qMin(1., i / 24.) * std::exp(-6 * t) * (1 - t) : std::sin(pi * t);
            double source;
            if (endHz) {
                source = std::sin(phase) + .24 * std::sin(phase * 2);
                phase += 2 * pi * (hz + (endHz - hz) * t) / cueSampleRate;
            } else {
                upper += fast * (random.generateDouble() * 2 - 1 - upper);
                lower += slow * (upper - lower);
                source = (upper - lower) * 2;
            }
            mix[start + i] += gain * envelope * source;
        }
    };
    auto strike = [&](int at, int hz, double gain, int length = 54) {
        layer(at, length, hz, hz * 3 / 4, gain, true);
        layer(at, length / 2, 3200, 0, gain * 1.4, true);
    };

    const bool feed = name == "print", latch = name == "cutter";
    switch (profile) {
    case 1: // Soft rubber rollers
        if (latch) {
            strike(0, 310, 1, 86);
        } else if (feed) {
            layer(0, 805, 850, 0, .8);
            for (int at = 0; at < 700; at += 114)
                layer(at, 145, 162, 134, .25);
        } else {
            layer(0, 230, 1600, 0, .8);
            strike(160, 280, .6, 106);
        }
        break;
    case 2: // Servo spin-up, steady travel and brake
        if (latch) {
            strike(0, 1540, .8, 48);
            strike(38, 820, 1);
        } else if (feed) {
            layer(0, 765, 2220, 0, .55);
            layer(0, 168, 240, 805, .27);
            layer(78, 574, 805, 815, .21);
            layer(585, 177, 810, 175, .25);
        } else {
            layer(0, 164, 3900, 0, .7);
            layer(21, 143, 1250, 385, .26);
            strike(148, 1190, .8, 72);
        }
        break;
    case 3: // Dot matrix head, short passes with gaps for line feeds
        if (latch) {
            for (int at : {0, 14, 28, 42})
                strike(at, 940, .9, 48);
        } else if (feed) {
            for (int at : {0, 218, 432, 645}) {
                layer(at, 187, 390, 470, .23);
                for (int j = 0; j < 17; ++j)
                    strike(at + j * 10, 1840 + (j % 3) * 65, 1, 18);
            }
        } else {
            for (int i = 0; i < 11; ++i)
                layer(i * 18, 34, 2500, 0, 1, true);
            strike(215, 440, .8, 85);
        }
        break;
    case 4: // Tape deck transport, capstan hiss and two-stage stop
        if (latch) {
            strike(0, 425, 1);
            strike(55, 225, .75);
        } else if (feed) {
            strike(0, 410, .9);
            layer(20, 743, 3800, 0, .28);
            layer(16, 735, 115, 178, .22);
            layer(85, 620, 960, 0, .36);
            strike(751, 255, .9, 86);
        } else {
            layer(0, 290, 2450, 0, .45);
            layer(0, 245, 350, 78, .21);
            strike(221, 405, .9);
            strike(273, 212, 1, 76);
        }
        break;
    case 5: // Gated pulses with a short digital retrace
        if (latch) {
            layer(0, 83, 1630, 480, .6, true);
        } else if (feed) {
            for (int at = 0; at < 760; at += 80) {
                layer(at, 46, 745, 490, .6);
                layer(at, 46, 2235, 1470, .19);
                layer(at + 41, 31, 2800, 0, .5, true);
            }
        } else {
            layer(0, 114, 1550, 180, .6);
            layer(43, 176, 3200, 0, .55);
            layer(133, 110, 355, 95, .35);
        }
        break;
    case 6: // Ratchet drive and heavy blade
        if (latch) {
            strike(0, 198, 1, 98);
            strike(23, 365, .7, 78);
        } else if (feed) {
            layer(0, 815, 580, 0, .65);
            for (int at = 0; at < 760; at += 92) {
                strike(at, 128, 1, 99);
                strike(at + 29, 420, .53, 42);
            }
        } else {
            layer(0, 190, 1100, 0, .8);
            strike(122, 108, 1, 200);
            strike(180, 330, .65);
        }
        break;
    case 7: // Staggered typebar hits, return springs and carriage stop
        if (latch) {
            strike(0, 795, .9);
            layer(8, 102, 2390, 2280, .55, true);
        } else if (feed) {
            for (int at : {0, 84, 176, 254, 400, 510, 592, 694, 772}) {
                strike(at, 600 + random.bounded(240), 1, 69);
                strike(at + 31, 335, .48, 39);
            }
        } else {
            layer(0, 260, 1750, 0, .42);
            for (int i = 0; i < 14; ++i)
                strike(12 * i + i * i / 2, 675, .35, 22);
            strike(258, 218, 1, 90);
            layer(252, 108, 2120, 2100, .67, true);
        }
        break;
    }
    // Keep levels stable across sparse impacts and sustained motor sounds.
    double energy = 0;
    for (double sample : mix)
        energy += sample * sample;
    const double scale = (feed ? 105 : latch ? 82 : 165) / std::sqrt(energy / mix.size());
    QVector<qint16> pcm(mix.size());
    for (int i = 0; i < pcm.size(); ++i)
        pcm[i] = qint16(std::lround(mix[i] * scale));
    return pcm;
}
