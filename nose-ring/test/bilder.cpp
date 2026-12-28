// zeichnet die echte Oberflaeche in doppelter Groesse: je Look das geschlossene Geraet, dazu die offene Schublade
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
struct H : EditorHost {
  float v[kNumParams]; Engine* e; char n[32] = "Milkshake"; bool o = false; float sc = 1; int cs = 0;
  float get(int i) override { return v[i]; } void begin(int) override {} void end(int) override {} void set(int i, float x) override { v[i] = x; }
  Engine& engine() override { return *e; } bool synth() override { return false; } char* presetName() override { return n; }
  bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; }
};
int main() {
  setenv("HOME", "/tmp", 1); static Engine e; const char* look[4] = {"metall", "holz", "fell", "milkshake"};
  for (int l = 0; l < 4; l++) {
    H h; h.e = &e; h.cs = l % 3; h.o = l == 3; for (int i = 0; i < kNumParams; i++) h.v[i] = kParams[i].defFx;
    for (auto& p : factoryPresets()) if (p.name == "Milkshake") for (int i = 0; i < kNumParams; i++) if (inPreset(i)) h.v[i] = p.v[i];
    e.prepare(48000, false); Editor ed(&h); Transport t; float a[1600], b[1600];
    for (int i = 0; i < 130; i++) { t.playing = true; t.ppq += 1600 / 24000.; e.process(0, 0, a, b, 1600, h.v, t); ed.tick(1 / 30.f); }
    const int W = (h.o ? Editor::WO : Editor::W) * 2, HH = Editor::H * 2; static uint32_t o[2780 * 1640]; memset(o, 0, sizeof o);
    for (auto& x : ed.layers) if (!x.hidden) for (int y = 0; y < x.h * 2 && y + x.y * 2 < HH; y++) memcpy(&o[(y + x.y * 2) * W + x.x * 2], &x.px[y * x.w * 2], x.w * 8);
    char f[40]; snprintf(f, 40, "%s.raw", look[l]); FILE* q = fopen(f, "wb"); fwrite(o, 4, (size_t)W * HH, q); fclose(q);
  }
}
