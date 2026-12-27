#pragma once
#include "Interpolation.h"
#include <memory>

namespace pitchfork
{
constexpr int kChunk = 64; // groesste Teilblocklaenge aller Engines

/** Daten eines Teilblocks. "now"-Werte gehoeren zum Eingang, "out"-Werte sind um die Latenz verzoegert. */
struct EngineBlock
{
    const float* const* in;
    float* const* out;
    const float* const* ratioNow;
    const float* const* ratioOut;
    const uint8_t* resyncOut;
    int n;
};

/** Gemeinsame Schnittstelle. Der Inhalt am Ausgang gehoert im Mittel zu (Eingang - latency()). */
class PitchEngine
{
public:
    virtual ~PitchEngine() = default;
    virtual void prepare (double sampleRate) = 0;
    /** Neustart ohne Allokation; darf im Audio-Thread laufen. */
    virtual void start() = 0;
    virtual int latency() const = 0;
    virtual void process (const EngineBlock&) = 0;
};

/** Zeitbereich: ein sample-genauer Lesekopf im Verzoegerungsspeicher.
    CLEAN: haelt die Verzoegerung um die Nominallatenz, indem er per Korrelationssuche periodengerecht
    springt (WSOLA-Prinzip). TAPE: springt nicht, solange das Band reicht, und setzt am Zyklusanfang neu an. */
class TimeDomainEngine final : public PitchEngine
{
public:
    struct Config { double minMs, maxMs, fadeMs; bool tape; };
    explicit TimeDomainEngine (Config c) : cfg (c) {}
    void prepare (double) override;
    void start() override;
    int latency() const override { return nominal; }
    void process (const EngineBlock&) override;

private:
    struct Head { double d = 0, dOld = 0; int fade = 0, fadeLen = 1, neutral = 0; bool operator== (const Head&) const = default; };
    void advance (Head&, float ratio, bool resync, int channelMask);
    void jump (Head&, double target, int length);
    double search (double from, double lo, double hi, int channelMask) const;
    double similarity (double a, double b, int step, int channelMask) const;
    float read (const Head&, int ch, float ratio) const;

    Config cfg;
    double fs = 48000, lo = 0, hi = 0, hiSearch = 0;
    int nominal = 0, fadeLen = 1, corr = 0, minJump = 0, stride = 4, neutralWait = 0;
    int64_t w = 0;
    Ring<float> ring[2];
    Head head[2];
};

/** HIGH QUALITY / CLEAN: Phase-Vocoder (Signalsmith Stretch) dehnt nur die Zeit, die Tonhoehe
    entsteht sample-genau durch einen Sinc-Lesekopf dahinter. linked = ein Stereo-Vocoder,
    sonst zwei unabhaengige Mono-Vocoder. */
class HybridEngine final : public PitchEngine
{
public:
    explicit HybridEngine (bool linkedStereo);
    ~HybridEngine() override;
    void prepare (double) override;
    void start() override;
    int latency() const override;
    void process (const EngineBlock&) override;
private:
    struct Path;
    std::unique_ptr<Path> paths[2];
    bool linked;
};
} // namespace pitchfork
