// Eine Stimme: der Plaits-Klangkern (Emilie Gillet, MIT) in der Host-Samplerate.
// Der Kern laeuft wie im Original mit 48 kHz in Bloecken zu 12 Samples, danach wird sauber umgerechnet.
#pragma once
#include <cstdint>
#include <memory>

namespace trimoo {

struct VoiceControls
{
    int engine = 8;                         // Reihenfolge der Plaits-Baenke: 0-7 orange, 8-15 gruen, 16-23 rot
    float note = 48, harmonics = 0.5f, timbre = 0.5f, morph = 0.5f, decay = 0.4f, colour = 0.5f, aux = 0, attack = 0;   // attack 0 = aus
};

class PlaitsVoice
{
public:
    PlaitsVoice(); ~PlaitsVoice();
    void prepare (double hostRate);
    static int latency (double hostRate);
    void trigger (float accent, bool held);     // held: Taste liegt, bei DECAY ganz rechts klingt der Ton so lange
    void release();
    void render (const VoiceControls&, float* out, int n);
    void setBank (int bank, const uint8_t* data);   // drei DX7-Baenke zu 32 x 128 Bytes, nullptr = eingebaute
    static const uint8_t* builtInBank (int bank);
    // Bild: eine stehende Welle fuer die Anzeige, laeuft in einer eigenen Stimme
    void picture (const VoiceControls&, float* out, int n);
    static float attackSeconds (float a) { return a <= 0.004f ? 0.0f : 0.004f + 3.0f * a * a; }
    static constexpr float hold = 0.985f;       // ab hier haelt DECAY den Ton
private:
    struct Core; std::unique_ptr<Core> core;
};

} // namespace trimoo
