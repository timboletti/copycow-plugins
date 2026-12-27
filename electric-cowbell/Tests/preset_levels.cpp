// Level-matches the factory presets: prints name|output1|output2 (panel units) for make_presets.py
#include "Render.h"
#include "../Source/FactoryPresets.h"
#include "../Source/Randomizer.h"
using namespace zap;
int main() {
    for (auto& f : factoryPresets()) {
        State s = makeState (f, State()); float o[2];
        for (int c = 0; c < 2; ++c) {
            float save = s.ch (c, pOutput); s.ch (c, pOutput) = 7;
            auto b = renderHit (s, 48000, 1.5, 1, 1 << c); s.ch (c, pOutput) = save;
            float pk = 0; for (size_t i = 0; i < b.L.size(); ++i) pk = std::max ({ pk, std::fabs (b.L[i]), std::fabs (b.R[i]) });
            const float loud = Randomizer::loudness (s, c);
            const float g = std::min (0.20f / loud, 0.72f / pk);           // equal RMS, but leave headroom
            o[c] = std::clamp (7.0f * std::sqrt (g) * (save < 6.9f && save > 0 && std::string (c ? f.c2 : f.c1).find ("output=4") != std::string::npos ? 0.7f : 1.0f), 2.0f, 10.0f);
            std::fprintf (stderr, "%-22s ch%d peak %.2f rms %.3f -> out %.1f\n", f.name, c + 1, pk, loud, o[c]);
        }
        std::printf ("%s|%.1f|%.1f\n", f.name, o[0], o[1]);
    }
}
