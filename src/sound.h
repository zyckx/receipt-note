#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QString>
#include <QVector>

constexpr int cueSampleRate = 48000;
constexpr int laughPrintMs = 4000;
constexpr int laughAgainMs = 3600;
constexpr int laughCutMs = 2480;
constexpr int nailongEatMs = 2080;
int cueDelayFrames(const QString &name, bool cold, qint64 elapsedNs = 0);
QVector<qint16> synthesizeCue(const QString &name, bool cold, int profile = 0);
QVector<qint16> renderPrinterSound(int profile, const QString &name);
// Each original renderer has its own audio clock. The device and mixer are shared.
class CueContext {
  public:
    void play(const QString &name, int profile = 0, bool preview = false);

  private:
    QElapsedTimer clock;
    QHash<QString, qint64> last;
};
void stopSoundPreview();
void stopCues();
