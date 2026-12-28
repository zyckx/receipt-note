#include "sound.h"
#include "skinart.h"

#include <QRandomGenerator>
#include <QThreadPool>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <list>
#include <optional>
#include <windows.h>
#include <mmsystem.h>

namespace {
constexpr int rate = cueSampleRate;
constexpr int perMs = rate / 1000;
constexpr double pi = 3.141592653589793;
constexpr WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, rate, rate * 2, 2, 16, 0};

struct Layer {
    int delay, duration, fromHz, toHz; // Milliseconds. Zero end frequency selects filtered noise.
    double gain;
};

const QHash<QString, QVector<Layer>> layers{
    {"crumple", {{30, 165, 2750, 0, .072}, {95, 120, 4200, 0, .06}, {175, 230, 2100, 0, .09},
                 {246, 160, 3700, 0, .078}, {305, 185, 2900, 0, .087}, {391, 165, 1850, 0, .1},
                 {460, 105, 3300, 0, .06}, {643, 300, 1050, 0, .06}, {1105, 125, 230, 85, .053},
                 {1108, 130, 1600, 0, .08}, {1145, 100, 3200, 0, .05}}},
    {"plane", {{55, 175, 2300, 0, .07}, {169, 160, 2500, 0, .065}, {359, 180, 1550, 0, .06},
               {765, 335, 720, 0, .06}, {856, 260, 1400, 0, .075}, {925, 185, 2600, 0, .055}}},
    {"stardust", {{43, 515, 1280, 0, .047}, {156, 365, 1410, 1450, .018},
                  {349, 338, 2080, 2050, .013}, {532, 400, 2860, 2900, .009}}},
    {"collect", {{0, 70, 1900, 0, .12}, {49, 75, 1450, 0, .10}, {101, 90, 1000, 0, .085}}},
    {"collapse", {{0, 85, 295, 160, .06}, {52, 45, 670, 0, .085}}},
    {"expand", {{46, 80, 330, 590, .052}, {0, 65, 2100, 0, .075}}},
    {"check", {{0, 42, 640, 640, .047}, {29, 63, 850, 800, .061}}},
    {"uncheck", {{0, 64, 580, 420, .046}}},
    {"archive", {{37, 88, 410, 305, .049}, {0, 95, 1120, 0, .077}}},
    {"restore", {{0, 58, 400, 470, .045}, {43, 75, 625, 625, .055}}},
    {"open", {{0, 56, 420, 560, .035}}},
    {"close", {{0, 53, 475, 340, .035}}},
    {"pull", {{0, 82, 690, 910, .066}}},
    {"returnToStack", {{0, 85, 620, 425, .063}}}};

struct BandPass {
    double b, a1, a2, z1 = 0, z2 = 0;
    BandPass(int frequency, double q) {
        const double omega = 2 * pi * frequency / rate;
        const double alpha = std::sin(omega) / (2 * q);
        b = alpha / (1 + alpha);
        a1 = -2 * std::cos(omega) / (1 + alpha);
        a2 = (1 - alpha) / (1 + alpha);
    }
    double filter(double x) {
        const double y = b * x + z1;
        z1 = z2 - a1 * y;
        z2 = -b * x - a2 * y;
        return y;
    }
};

} // namespace

int cueDelayFrames(const QString &name, bool cold, qint64 elapsedNs) {
    const int ms = name == "pull" || name == "returnToStack" ? (cold ? 60 : 8)
                   : layers.contains(name)                   ? (cold ? 50 : 6)
                                                             : (cold ? 60 : 0);
    return qMax(0, ms * perMs - qRound(elapsedNs * (rate / 1.e9)));
}

QVector<qint16> synthesizeCue(const QString &name, bool cold, int profile) {
    const int lead = cueDelayFrames(name, cold);
    if (name == "nailong")
        return QVector<qint16>(lead) + renderPrinterSound(Naiwa, "eat");
    if (name == "printerPreview") {
        QVector<qint16> pcm(lead);
        pcm += renderPrinterSound(profile, "print");
        if (profile == Naiwa)
            return pcm + renderPrinterSound(profile, "cutter");
        pcm.resize(lead + 930 * perMs);
        pcm += renderPrinterSound(profile, "cutter");
        pcm.resize(lead + 1280 * perMs);
        pcm += renderPrinterSound(profile, "tear");
        return pcm;
    }
    if (profile == Naiwa && name == "tear")
        return {}; // The cut clip includes the falling paper.
    if (profile && (name == "print" || name == "cutter" || name == "tear" ||
                    (profile == Naiwa && name == "laughAgain")))
        return QVector<qint16>(lead) + renderPrinterSound(profile, name);
    QRandomGenerator random(QRandomGenerator::global()->generate());
    auto noise = [&] { return random.generateDouble() * 2 - 1; };
    const auto parts = layers.value(name);
    QVector<double> samples;
    if (!parts.isEmpty()) {
        const bool paper = name == "pull" || name == "returnToStack";
        for (const auto &layer : parts) {
            const int start = perMs * layer.delay;
            const int frames = perMs * layer.duration;
            const int tail = paper ? 0 : 3 * perMs;
            if (samples.size() < start + frames + tail)
                samples.resize(start + frames + tail);
            const int attack = perMs * (paper ? 7 : layer.toHz ? 5 : 9);
            const int sweep = paper ? frames * 7 / 10 : frames;
            const double ratio = layer.toHz ? std::pow(double(layer.toHz) / layer.fromHz, 1.0 / sweep) : 1;
            double phase = 0, step = 2 * pi * layer.fromHz / rate;
            BandPass filter(layer.fromHz, .65);
            for (int i = 0; i < frames + tail; ++i) {
                double gain;
                if (i < attack) {
                    const double t = double(i) / attack;
                    gain = paper ? .0001 * std::pow(layer.gain / .0001, t) : layer.gain * t;
                } else if (i < frames) {
                    gain = layer.gain * std::pow(.0001 / layer.gain, double(i - attack) / (frames - attack));
                } else {
                    gain = .0001 * (frames + tail - i) / tail;
                }
                samples[start + i] += gain * (layer.toHz ? std::sin(phase) : filter.filter(noise()));
                phase += step;
                if (i < sweep)
                    step *= ratio;
            }
        }
    } else {
        const bool printing = name == "print", cutter = name == "cutter";
        const bool stack = name == "stack", unstack = name == "unstack";
        if (!printing && !cutter && !stack && !unstack && name != "tear")
            return {};
        const double duration = printing ? .68 : cutter ? .09 : stack ? .25 : unstack ? .24 : .28;
        const int hz = printing ? 1700 : cutter ? 750 : stack ? 1250 : unstack ? 1750 : 2600;
        const double gain = stack ? .36 : unstack ? .34 : .20;
        BandPass filter(hz, .5);
        // Match AudioBuffer's Math.ceil(sampleRate * duration) before normalizing time.
        samples.resize(int(std::ceil(rate * duration)));
        for (int i = 0; i < samples.size(); ++i) {
            const double t = double(i) / samples.size();
            double x;
            if (stack || unstack) {
                const double ticks = std::pow(qMax(0., std::cos(6 * pi * t)), 8);
                const double phase = ((stack ? 220 : 145) * t + (stack ? -70 : 115) * t * t * .5) * duration;
                x = (noise() * (.13 + .18 * ticks) + std::sin(2 * pi * phase) * .16) * std::pow(1 - t, .75);
            } else {
                const double envelope = printing ? (std::sin(t * 170) > .1 ? .13 : .025)
                                        : cutter
                                            ? .35 * std::exp(-t * 9)
                                            : (.13 + .12 * std::abs(std::sin(t * 47))) * std::pow(1 - t, .4);
                x = noise() * envelope * (1 - .6 * t);
            }
            samples[i] = gain * filter.filter(float(x * std::sin(pi * t)));
        }
    }
    QVector<qint16> pcm(lead + samples.size());
    for (int i = 0; i < samples.size(); ++i)
        pcm[lead + i] = qint16(std::lround(qBound(-1., samples[i], 1.) * 32767));
    return pcm;
}

namespace {
struct Voice {
    HWAVEOUT device = nullptr;
    WAVEHDR header{};
    QVector<qint16> pcm;

    bool play(const QString &name, bool cold, const QElapsedTimer &trigger, int profile) {
        auto data = synthesizeCue(name, cold, profile);
        if (data.isEmpty())
            return false;
        if (!device && waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
            return false;
        if (header.dwFlags & WHDR_PREPARED) {
            if (waveOutUnprepareHeader(device, &header, sizeof(header)) != MMSYSERR_NOERROR)
                return false;
            header = {};
        }
        pcm = std::move(data);
        // The lead-in starts at the gesture. Only silence can be spent on queuing, synthesis and device
        // setup.
        const int skip = cueDelayFrames(name, cold) - cueDelayFrames(name, cold, trigger.nsecsElapsed());
        header.lpData = reinterpret_cast<char *>(pcm.data() + skip);
        header.dwBufferLength = DWORD((pcm.size() - skip) * sizeof(qint16));
        return waveOutPrepareHeader(device, &header, sizeof(header)) == MMSYSERR_NOERROR &&
               waveOutWrite(device, &header, sizeof(header)) == MMSYSERR_NOERROR;
    }

    ~Voice() {
        if (!device)
            return;
        if (header.dwFlags & WHDR_INQUEUE)
            waveOutReset(device);
        if (header.dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(device, &header, sizeof(header));
        waveOutClose(device);
    }
};

struct Player {
    std::list<Voice> voices; // waveOut keeps pointers to each buffer and its header until completion.
    std::optional<Voice> preview, laugh;
    QTimer cleanup;
    QThreadPool output;

    Player() {
        // One queue keeps device open/close and PCM generation off the animation thread.
        output.setMaxThreadCount(1);
        cleanup.setSingleShot(true);
        QObject::connect(&cleanup, &QTimer::timeout, &cleanup,
                         [this] { output.start([this] { clear(); }); });
    }

    void clear() {
        preview.reset();
        laugh.reset();
        voices.clear();
    }

    void play(const QString &name, bool cold, const QElapsedTimer &trigger, int profile, bool isPreview) {
        if (isPreview) {
            laugh.reset();
            preview.emplace().play(name, cold, trigger, profile);
            return;
        }
        if (name == "print" || name == "cutter" || name == "laughAgain") {
            preview.reset();
            laugh.reset();
            if (profile == Naiwa) {
                laugh.emplace().play(name, cold, trigger, profile);
                return;
            }
        }
        auto voice = std::find_if(voices.begin(), voices.end(),
                                  [](const Voice &v) { return v.header.dwFlags & WHDR_DONE; });
        if (voice == voices.end())
            voice = voices.emplace(voices.end());
        if (!voice->play(name, cold, trigger, profile))
            voices.erase(voice);
    }
};

Player &player() {
    static Player instance;
    return instance;
}
} // namespace

void CueContext::play(const QString &name, int profile, bool preview) {
    QElapsedTimer trigger;
    trigger.start();
    auto &p = player();
    const bool cold = !clock.isValid();
    if (cold)
        clock.start();
    if (layers.contains(name) && name != "pull" && name != "returnToStack") {
        const auto start = clock.elapsed() + cueDelayFrames(name, cold) / perMs;
        if (start - last.value(name, -55) < 55)
            return;
        last.insert(name, start);
    }
    p.output.start([&p, name, cold, trigger, profile, preview] {
        p.play(name, cold, trigger, profile, preview || name == "printerPreview");
    });
    // A short UI cue must not shorten the lifetime of an in-flight laugh or its preview.
    const int hold = profile == Naiwa ? laughPrintMs + laughCutMs : name == "nailong" ? nailongEatMs : 0;
    p.cleanup.start(qMax(p.cleanup.remainingTime(), hold + 2000));
}

void stopSoundPreview() {
    auto &p = player();
    p.output.start([&p] { p.preview.reset(); });
}

void stopCues() {
    auto &p = player();
    p.cleanup.stop();
    p.output.clear();
    p.output.waitForDone();
    p.clear();
}
