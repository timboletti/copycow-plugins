#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace pitchfork
{
/** Reelle FFT mit halber Laenge, Real- und Imaginaerteil getrennt, damit der Compiler sie vektorisiert. size = Zweierpotenz >= 16.
    Spektren haben size / 2 + 1 Werte. Allokiert nur in prepare(). */
class RealFft
{
public:
    void prepare (int size);
    void forward (const float* x, float* re, float* im);
    void inverse (const float* re, const float* im, float* x);   // mit 1 / size
private:
    void run();                                // re, im sind schon umsortiert
    int half = 0; std::vector<int> order;
    std::vector<float> zr, zi, cosine, sine, turnR, turnI;   // cosine und sine: je Stufe am Stueck, turn: Drehung fuer das Auftrennen
};

/** Verschiebt die Formanten (spektrale Huellkurve) des bereits gepitchten Signals, ohne die Tonhoehe zu aendern.

    Arbeitsweise: Alle 5 ms wird aus den letzten 21 ms die Huellkurve per Cepstrum geschaetzt. Daraus entsteht ein
    Filter G(f) = E(f / warp) / E(f), das als minimalphasige Impulsantwort im Zeitbereich angewendet wird.
    Dadurch kommt keine Latenz hinzu und das Verfahren funktioniert mit allen Pitch-Engines und auch mehrstimmig.
    L und R teilen sich ein Filter, das Stereobild bleibt stehen. Bei warp = 1 laeuft das Signal bitgenau durch. */
class FormantShifter
{
public:
    void prepare (double sampleRate);
    void reset();
    /** warp > 1: Formanten hoeher. n <= 64. */
    void process (float* const* io, int n, float warp);
private:
    void design (float warp);

    int size = 1024, hop = 256, taps = 256, lifter = 77;
    RealFft fft;
    std::vector<float> window, env, logGain, frame, re, im, smoothed;
    std::vector<float> hist[2];     // doppelt geschrieben, damit jedes Fenster am Stueck liegt
    std::vector<float> now, next, mixed;   // Impulsantworten, zeitlich umgedreht
    int pos = 0, count = 0, quiet = 0; // quiet: so viele Samples ist schon Ruhe
    float order = 1, active = 0, fadeInc = 0.001f, lastWarp = 1;
};

/** Verstaerkung vor der Kennlinie und der Ausgleich danach, gemerkt fuer den Reglerstand at. */
struct DriveGain { double at = -1, gain = 1, level = 1; void update (double value); };

/** Roehrenartige Saettigung: asymmetrische tanh-Kennlinie mit Antiderivative-Antialiasing.
    Nur der verzerrte Anteil laeuft durch das Antialiasing, leise Hoehen bleiben deshalb unveraendert.
    Lautheit wird ausgeglichen. drive = 0 ist bitgenau neutral, keine Latenz. */
class TubeDrive
{
public:
    void prepare (double sampleRate);
    void reset();
    /** fast = kuerzere Glaettung, solange der Regler moduliert wird. */
    void process (float* const* io, int n, float drive, bool fast = false);
    /** Stand des Reglers uebernehmen, z. B. beim Wechsel der Qualitaet. */
    double current() const { return value; }
    void jumpTo (double v) { reset(); value = v; }
private:
    double smooth = 1, smoothFast = 1, value = 0, dcCoef = 0.999; DriveGain gain;
    struct Channel { double x = 0, F = 0, dcIn = 0, dcOut = 0; } ch[2];
};

/** Halbband-FIR, linearphasig, fuer Faktor 2 hoch und runter. Laenge 4 A + 3, hoch und runter zusammen 2 A + 1 Samples der unteren Rate. */
template <int A> class Halfband
{
public:
    static constexpr int taps = 2 * A + 2;
    void prepare();
    void reset();
    void up (double x, double* two);
    double down (const double* two);
private:
    std::array<double, (size_t) taps> h {};                               // nur die Koeffizienten ungleich 0, symmetrisch
    std::array<double, (size_t) (2 * taps)> upHist {}, evenHist {}, oddHist {};  // doppelt geschrieben, damit jedes Fenster am Stueck liegt
    int pu = 0, pd = 0;
};

/** TubeDrive fuer High Quality: gleiche Kennlinie, Lautheit und Glaettung, aber mit 4-fachem Oversampling plus ADAA.
    Nur der verzerrte Anteil laeuft durch die Filter, das Original wird passend verzoegert. Latenz fest, auch bei drive = 0;
    dort kommt das Signal bitgenau verzoegert heraus. */
class TubeDriveHQ
{
public:
    static constexpr int stageA = 31, stageB = 6, latency = 2 * stageA + stageB + 2; // 70 Samples
    void prepare (double sampleRate);
    void reset();
    void process (float* const* io, int n, float drive, bool fast = false);
    double current() const { return value; }
    void jumpTo (double v) { value = v; }
private:
    double smooth = 1, smoothFast = 1, value = 0, dcCoef = 0.999; DriveGain gain;
    int pos = 0, idle = 0;                              // idle: so viele Samples ist schon Ruhe
    std::array<double, latency> level {}, wet {};
    struct Channel
    {
        Halfband<stageA> outer; Halfband<stageB> inner;
        std::array<float, latency> dry {}; std::array<double, latency> driven {};
        double x = 0, F = 0, hold = 0, dcIn = 0, dcOut = 0;
    } ch[2];
};
} // namespace pitchfork
