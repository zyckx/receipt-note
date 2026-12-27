#include "sound.h"
#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <algorithm>
#include <cmath>
#include <cstdio>

#define CHECK(expr)                                                                                          \
    do {                                                                                                     \
        if (!(expr)) {                                                                                       \
            std::fprintf(stderr, "sound_test:%d: %s\n", __LINE__, #expr);                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)

static bool writeWave(const QString &path, const QVector<qint16> &pcm) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    QDataStream wav(&file);
    wav.setByteOrder(QDataStream::LittleEndian);
    const quint32 bytes = quint32(pcm.size() * 2);
    wav.writeRawData("RIFF", 4);
    wav << quint32(bytes + 36);
    wav.writeRawData("WAVEfmt ", 8);
    wav << quint32(16) << quint16(1) << quint16(1) << quint32(cueSampleRate) << quint32(cueSampleRate * 2)
        << quint16(2) << quint16(16);
    wav.writeRawData("data", 4);
    wav << bytes;
    wav.writeRawData(reinterpret_cast<const char *>(pcm.constData()), bytes);
    return wav.status() == QDataStream::Ok && file.flush();
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QDir dir(QCoreApplication::applicationDirPath() + "/sounds");
    CHECK(dir.mkpath("."));
    // Random noise varies. The reference envelopes and Q=.5 bandpass fix the expected
    // RMS, one-sample autocorrelation and energy centroid as a fraction of duration.
    const struct {
        QString name;
        int frames;
        double rms, correlation, center;
    } reference[] = {{"print", 32641, 73.17, .799, .445},
                     {"cutter", 4320, 19.75, .906, .145},
                     {"tear", 13441, 156.35, .707, .400}};
    for (const auto &cue : reference) {
        const auto pcm = synthesizeCue(cue.name, false);
        const auto cold = synthesizeCue(cue.name, true);
        constexpr int delay = cueSampleRate * 60 / 1000;
        CHECK(pcm.size() == cue.frames && cold.size() == cue.frames + delay);
        CHECK(cueDelayFrames(cue.name, true, 12'500'000) == delay - 600);
        CHECK(cueDelayFrames(cue.name, true, 85'000'000) == 0);
        CHECK(cueDelayFrames(cue.name, false, 100'000) == 0);
        CHECK(std::all_of(cold.cbegin(), cold.cbegin() + delay, [](qint16 v) { return v == 0; }));
        double energy = 0, lag = 0, moment = 0;
        for (int i = 1; i < cue.frames; ++i) {
            const double s = pcm[i];
            energy += s * s;
            lag += s * pcm[i - 1];
            moment += s * s * i;
        }
        const double rms = std::sqrt(energy / cue.frames);
        CHECK(std::abs(rms / cue.rms - 1.) < .25);
        CHECK(std::abs(lag / energy - cue.correlation) < .065);
        CHECK(std::abs(moment / energy / cue.frames - cue.center) < .05);
        CHECK(writeWave(dir.filePath(cue.name + ".wav"), pcm));
    }
    for (const QString name : {"crumple", "plane", "stardust"}) {
        const auto pcm = synthesizeCue(name, false);
        CHECK(!pcm.isEmpty() && pcm.size() < cueSampleRate * 1.4);
        CHECK(std::any_of(pcm.cbegin(), pcm.cend(), [](qint16 sample) { return sample != 0; }));
        CHECK(writeWave(dir.filePath(name + ".wav"), pcm));
    }
    CHECK(cueDelayFrames("pull", false, 2'000'000) == 288);
    CHECK(cueDelayFrames("open", false, 2'000'000) == 192);
    CHECK(cueDelayFrames("open", true, 2'000'000) == 2304);
    CHECK(synthesizeCue("spring", false).isEmpty());
    return 0;
}
