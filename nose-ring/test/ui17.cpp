// as ui16.cpp, plus the bull on the display and the ON rule of the afternoon of 27.12.2026 (1.7)
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <set>
int bad = 0;
#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); bad++; } } while (0)
struct H : EditorHost {
  float v[kNumParams]; Engine* e; char n[32] = {0}; std::set<int> hit; bool o = false; float sc = kStdScale; int cs = 0;
  float get(int i) override { return v[i]; } void begin(int i) override { hit.insert(i); } void end(int) override {} void set(int i, float x) override { v[i] = x; }
  Engine& engine() override { return *e; } bool synth() override { return false; } char* presetName() override { return n; }
  bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; }
};
struct U : NativeUi {
  std::string t; bool keys = false;
  void openText(float, float, float, float, const char* s) override { t = s; } std::string text() override { return t; }
  void closeText() override {} void showFolder(const char*) override {} void focus(bool b) override { keys = b; }
};
int main() {
  setenv("HOME", "/tmp/nrhome16", 1);
  static Engine e; H h; h.e = &e;
  for (int i = 0; i < kNumParams; i++) h.v[i] = kParams[i].defFx;
  e.prepare(48000, false);
  Editor ed(&h); U u; ed.ui = &u; ed.resize = [](bool) { return true; };
  Transport t; float a[1600], b[1600];
  auto run = [&](int fr) { for (int i = 0; i < fr; i++) { t.playing = true; t.ppq += 1600 / 48000. * 2; e.process(0, 0, a, b, 1600, h.v, t); ed.tick(1 / 30.f); } };
  auto dn = [&](float x, float y) { ed.mouseDown(x, y, 1, false); ed.mouseUp(); };
  auto shift = [&](float x, float y) { ed.mouseDown(x, y, 1, true); ed.mouseUp(); };
  auto dump = [&](const char* f) {
    static uint32_t o[1920 * 2400]; memset(o, 0, sizeof o);
    for (auto& l : ed.layers) if (!l.hidden) for (int y = 0; y < l.h * 2; y++) memcpy(&o[(y + l.y * 2) * 1920 + l.x * 2], &l.px[y * l.w * 2], l.w * 8);
    FILE* q = fopen(f, "wb"); fwrite(o, 4, 1920 * Editor::HO * 2, q); fclose(q);
  };
  // presets are complete, each one has all modulators switched on
  auto& F = factoryPresets(); CHECK(F.size() == 420);
  for (auto& p : F) for (int s = 0; s < kMods; s++) CHECK(p.v[onId(s)] == 1);
  // main controls still drive their parameter
  struct { float x, y; int id; } K[] = {{80,448,pTune},{198,442,pStructure},{328,442,pBright},{458,442,pDamping},{588,442,pPosition},{704,448,pMix},{84,600,pMode},{184,600,pPoly},{284,600,pAuto},{394,594,pDrunk},{506,594,pDrive},{614,600,pLevel}};
  for (auto& k : K) { h.hit.clear(); h.v[k.id] = .5f; ed.mouseDown(k.x, k.y, 1, false); ed.mouseDrag(k.x, k.y - 120, false); ed.mouseUp(); CHECK(h.hit.size() == 1 && *h.hit.begin() == k.id && h.v[k.id] > .5f); }
  h.hit.clear(); dn(792, 442); CHECK(h.hit == std::set<int>{pSource}); h.hit.clear(); dn(878, 446); CHECK(h.hit == std::set<int>{pPluck});
  h.hit.clear(); dn(878, 594); CHECK(h.hit == std::set<int>{pBypass}); dn(878, 594); h.hit.clear(); dn(766, 594); CHECK(h.hit.size() == 7);
  // SIZE
  CHECK(h.sc == .9f);
  for (float s : {.8f, .7f, .6f, .5f, .5f}) { dn(108, 705); CHECK(fabsf(h.sc - s) < 1e-4); }
  for (float s : {.6f, .7f, .8f, .9f, 1.f, 1.15f, 1.3f, 1.5f, 1.5f}) { dn(140, 705); CHECK(fabsf(h.sc - s) < 1e-4); }
  dn(65, 705); CHECK(h.sc == .9f);
  // drawer
  dn(900, 705); CHECK(h.o);
  for (int s = 0; s < kMods; s++) for (int d = 0; d < 2; d++) {
    float x = 155 + 102 * s + (d ? 18 : -25), y = Editor::DY + (d ? 304 : 311); int id = modId(s, d ? mDepth : mRate);
    h.hit.clear(); h.v[id] = .5f; ed.mouseDown(x, y, 1, false); ed.mouseDrag(x, y - 60, false); ed.mouseUp(); CHECK(h.hit.size() == 1 && *h.hit.begin() == id && h.v[id] > .5f);
  }
  auto milkshake = [&] { for (auto& p : F) if (p.name == "Milkshake") { for (int i = 0; i < kNumParams; i++) if (inPreset(i)) h.v[i] = p.v[i]; strcpy(h.n, "Milkshake"); } h.v[pBypass] = 0; h.v[pLevel] = kParams[pLevel].defFx; };
  milkshake();
  // LOOKS change at once: one frame later the picture is final
  char f[32];
  for (int l : {1, 2, 0}) {
    dn(483 + 32 * l, 705); CHECK(h.cs == l && loadCase() == l); run(1); auto first = ed.layers[12].px; uint32_t edge = ed.layers[0].px[1920 * 700 + 6]; run(12);
    int diff = 0; for (int y = 0; y < 60; y++) for (int x = 0; x < 1920; x++) diff += first[y * 1920 + x] != ed.layers[12].px[y * 1920 + x];
    CHECK(diff == 0 && edge == ed.layers[0].px[1920 * 700 + 6]); snprintf(f, 32, "look%d.raw", l); dump(f);
  }
  // ON and MAP
  const float ky = Editor::DY + 76 + 147; auto col = [](int s) { return 104.f + 102 * s; };
  struct XY { float x, y; } at[11] = {{198,442},{328,442},{458,442},{588,442},{80,448},{704,448},{506,594},{394,594},{614,600},{0,0},{0,0}};
  for (int s = 0; s < kMods; s++) for (int tg = 0; tg < kNumTargets; tg++) {
    int nx = (s + 1) % 8; at[9] = {155.f + 102 * nx - 25, Editor::DY + 311.f}; at[10] = {155.f + 102 * nx + 18, Editor::DY + 304.f};
    auto target = [&] { return stepOf(modId(s, mTarget), h.v[modId(s, mTarget)]); };
    for (int k = 0; k < 11; k++) h.v[cellId(s, k)] = .5f; h.v[modId(s, mDepth)] = .5f; h.v[onId(s)] = 0;
    dn(col(s) + 57, ky); CHECK(ed.mapping() && u.keys); dn(at[tg].x, at[tg].y);
    CHECK(!ed.mapping() && !u.keys && target() == tg && fabsf(h.v[modId(s, mDepth)] - .7f) < 1e-4 && h.v[onId(s)] == 1);
    dn(col(s) + 57, ky); int o = (tg + 3) % 11; shift(at[o].x, at[o].y);
    CHECK(ed.mapping() && fabsf(h.v[cellId(s, o)] - .7f) < 1e-4 && target() == tg);
    dn(at[o].x, at[o].y); CHECK(!ed.mapping() && h.v[cellId(s, o)] == .5f && target() == o);
  }
  milkshake(); run(20);
  dn(col(2) + 57, ky); ed.hover(328, 442); run(1); dump("map_a.raw"); shift(588, 442); ed.hover(155 + 102 * 3 + 18, Editor::DY + 304); run(1); dump("map_b.raw");
  ed.endMap(); CHECK(!ed.mapping()); dn(col(2) + 57, ky); dn(col(2) + 57, ky); CHECK(!ed.mapping());
  { dn(col(2) + 57, ky); float m = h.v[pMode]; dn(84, 600); CHECK(!ed.mapping() && h.v[pMode] == m); }           // a click beside it cancels and changes nothing
  dn(col(1) + 20, ky); CHECK(h.v[onId(1)] == 0); run(3); dump("map_c.raw"); dn(col(2) + 85, ky); run(1); dump("map_d.raw"); dn(60, Editor::DY + 88);
  dn(786, Editor::DY + 34); for (int s = 0; s < kMods; s++) CHECK(h.v[onId(s)] == 1);                            // RANDOM switches all on
  h.v[modId(5, mDepth)] = .8f; dn(col(5) + 20, ky); CHECK(h.v[onId(5)] == 0); dn(896, Editor::DY + 34); CHECK(h.v[onId(5)] == 0); for (int s = 0; s < kMods; s++) CHECK(h.v[modId(s, mDepth)] == .5f);   // CLEAR leaves ON alone
  dn(col(5) + 57, ky); dn(900, 705); CHECK(ed.mapping() == false);
  // ON without any effect starts at +40 %, with an effect it only switches
  if (!h.o) dn(900, 705); CHECK(h.o);
  for (int s = 0; s < kMods; s++) for (int was = 0; was < 2; was++) {
    for (int k = 0; k < 11; k++) h.v[cellId(s, k)] = .5f; h.v[modId(s, mDepth)] = .5f; h.v[onId(s)] = was; float sh = h.v[modId(s, mShape)], tr = h.v[modId(s, mTarget)];
    dn(col(s) + 20, ky); CHECK(h.v[onId(s)] == 1 && fabsf(h.v[modId(s, mDepth)] - .7f) < 1e-4);
    dn(col(s) + 20, ky); CHECK(h.v[onId(s)] == 0 && fabsf(h.v[modId(s, mDepth)] - .7f) < 1e-4); dn(col(s) + 20, ky); CHECK(h.v[onId(s)] == 1 && h.v[modId(s, mShape)] == sh && h.v[modId(s, mTarget)] == tr);
    h.v[modId(s, mDepth)] = .5f; h.v[cellId(s, 2)] = .8f; dn(col(s) + 20, ky); CHECK(h.v[onId(s)] == 0 && h.v[modId(s, mDepth)] == .5f); h.v[onId(s)] = 1; h.v[cellId(s, 2)] = .5f;
  }
  // the bull: a click on his ring plucks, the rest of him does nothing
  milkshake(); h.hit.clear(); ed.mouseDown(780, 279, 1, false); CHECK(h.v[pPluck] == 1); ed.mouseUp(); CHECK(h.v[pPluck] == 0 && h.hit == std::set<int>{pPluck}); h.hit.clear(); dn(780, 190); dn(700, 200); CHECK(h.hit.empty());
  { for (int s = 0; s < kMods; s++) h.v[onId(s)] = 0; float base[16] = {0}; base[pTune] = .5f; base[pStructure] = .1f; base[pBright] = .5f; base[pDamping] = .4f; base[pPosition] = .5f; base[pMix] = 1; base[pSource] = 1; base[pLevel] = .667f; base[pBend] = .5f;
    struct { int id; float v; } T[] = {{-1,0},{pTune,0},{pTune,1},{pStructure,1},{pBright,0},{pBright,1},{pDamping,1},{pPosition,0},{pPosition,.9f},{pMix,.1f},{pMode,.2f},{pMode,.4f},{pMode,.6f},{pMode,.8f},{pMode,1},{pPoly,1},{pAuto,.25f},{pAuto,1},{pDrunk,1},{pDrive,1},{pLevel,0},{pLevel,1},{pSource,0},{pBypass,1}};
    int n = 0; for (auto& q : T) { for (int i = 0; i < 16; i++) h.v[i] = base[i]; if (q.id >= 0) h.v[q.id] = q.v; run(30); ed.mouseDown(780, 279, 1, false); run(1); ed.mouseUp(); run(5); snprintf(f, 32, "k%02d.raw", n++); dump(f); } }
  milkshake(); run(3); dn(900, 705);
  // ON/OFF survives in a user preset
  { float v[kNumParams]; memcpy(v, h.v, sizeof v); v[onId(3)] = 0; CHECK(savePreset("OnOff", v)); for (auto& p : userPresets()) if (p.name == "OnOff") { CHECK(p.v[onId(3)] == 0 && p.v[onId(4)] == 1); } deletePreset("OnOff"); }
  // an off modulator sounds exactly like one with depth zero
  { static Engine x, y; x.prepare(48000, true); y.prepare(48000, true); float p[kNumParams], q[kNumParams]; for (int i = 0; i < kNumParams; i++) p[i] = q[i] = kParams[i].defSynth;
    p[modId(0, mDepth)] = .9f; p[cellId(0, tBright)] = .8f; p[onId(0)] = 0; Transport T; T.playing = true; float l1[480], r1[480], l2[480], r2[480]; double d = 0, s = 0;
    for (int i = 0; i < 300; i++) { T.ppq = i * .02; if (i % 50 == 0) { x.noteOn(48, .8f); y.noteOn(48, .8f); } x.process(0, 0, l1, r1, 480, p, T); y.process(0, 0, l2, r2, 480, q, T); for (int k = 0; k < 480; k++) { d += fabs(l1[k] - l2[k]); s += fabs(l2[k]); } }
    CHECK(d == 0 && s > 1); }
  printf(bad ? "%d PROBLEMS\n" : "ui 1.6 ok\n", bad); return bad;
}
