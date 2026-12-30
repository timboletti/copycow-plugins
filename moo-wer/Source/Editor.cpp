#include "Panel.h"

//==============================================================================
Rectangle<int> MowerEditor::TipLook::getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area) { AttributedString a; a.append (t, pixel (18), milk); TextLayout l; l.createLayout (a, 320); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12; return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area); }
void MowerEditor::TipLook::drawTooltip (Graphics& g, const String& t, int w, int h) { AttributedString a; a.append (t, pixel (18), milk); TextLayout l; l.createLayout (a, (float) w - 16); g.fillAll (sky); g.setColour (ac); g.drawRect (0, 0, w, h, 1); l.draw (g, { 9, 5, (float) w - 16, (float) h - 8 }); }
PropertiesFile::Options MowerEditor::prefs() const { PropertiesFile::Options o; o.applicationName = "MOO-WER"; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o; }
int MowerEditor::pref (const String& k, int def) const { ApplicationProperties a; a.setStorageParameters (prefs()); return a.getUserSettings()->getIntValue (k, def); }
void MowerEditor::pref (const String& k, int v, bool) { ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue (k, v); a.saveIfNeeded(); }

MowerEditor::MowerEditor (MowerProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    if (p.look == 0) p.look = jlimit (1, 3, pref ("look", 1)); if (p.cows < 0) p.cows = pref ("cows", 1) ? 1 : 0;
    device = std::make_unique<Device> (*this); auto& d = *device; addAndMakeVisible (d); d.setBounds (0, 0, W, H); d.stage = std::make_unique<Stage> (*this); stage = d.stage.get(); d.addAndMakeVisible (*stage); stage->setBounds (SX, SY, SW, SH); d.list = std::make_unique<List> (*this); d.addChildComponent (*d.list); d.list->setBounds (SX, SY, SW, SH);
    for (int k = 0; k < MP::kKnobs; ++k) { auto* b = d.dials.add (new Knob (*this, k)); d.addAndMakeVisible (b); b->setBounds (Rectangle<float> (knobs[k].x - knobs[k].r, 650 - knobs[k].r, 2 * knobs[k].r, 2 * knobs[k].r).expanded (8).toNearestInt()); }
    d.press ({ 424, 38, 32, 42 }, "Previous preset", "Previous preset.", [this] { preset (-1); }); d.press ({ 592, 38, 32, 42 }, "Next preset", "Next preset.", [this] { preset (1); }); d.press ({ 456, 38, 136, 42 }, "Presets", "Opens all presets. A star means you changed something.", [this] { showList (! device->list->isVisible()); });
    d.press ({ 532, 612, 74, 38 }, "SOFT", "SOFT listens to what sticks out. Loud or quiet makes no difference.", [this] { proc.setHard (false); changed(); say ("SOFT: LISTENS TO WHAT STICKS OUT. LOUD OR QUIET MAKES NO DIFFERENCE"); });
    d.press ({ 532, 651, 74, 38 }, "HARD", "HARD only presses what rises above a line, like a compressor. Drag the line in the picture.", [this] { proc.setHard (true); changed(); say ("HARD: PRESSES WHAT RISES ABOVE THE LINE. DRAG THE LINE"); });
    const std::tuple<const char*, int, const char*, const char*> taps[] = { { "ruffle", 652, "RUFFLE", "Turns it around: resonances get pulled up instead of down." }, { "delta", 760, "DELTA", "Hear only what is taken away." }, { "bypass", 868, "BYPASS", "The original at the same loudness, for a fair comparison." } };
    for (auto& [id, x, n, tip] : taps) { const String i (id); d.press ({ x - 35, 615, 70, 70 }, n, tip, [this, i] { proc.setParam (i, proc.flag (i) ? 0.0f : 1.0f); if (i == "ruffle") changed(); stage->hintUntil = -1; }); }
    d.press ({ 30, 770, 60, 34 }, "90 %", "Back to the standard size, 90 %.", [this] { proc.sizePercent = 90; applySize(); say ("SIZE 90%"); }); d.press ({ 92, 770, 32, 34 }, "Smaller", "Smaller window.", [this] { stepSize (-1); }); d.press ({ 124, 770, 32, 34 }, "Bigger", "Bigger window.", [this] { stepSize (1); });
    const char* const look[] = { "metal", "wood", "cowhide" }; for (int i = 0; i < 3; ++i) d.press ({ 467 + 32 * i, 770, 32, 34 }, look[i], String ("Look: ") + look[i] + ". The sound stays the same.", [this, i] { setLook (i + 1); }); for (int i = 0; i < 3; ++i) d.press (Device::qualityBox (i).expanded (1, 3), qualityName[i], qualityTip, [this, i] { setQuality (i); });
    auto* badge = d.press ({ W - 270, 26, 230, 66 }, "MOO-WER " JucePlugin_VersionString, {}, {}); badge->setMouseCursor (MouseCursor::NormalCursor); tooltips.setLookAndFeel (&tipLook); arrows.attach (*this);
    updates.attach (d, *badge, stage->getBounds(), pixelFace(), "moo-wer", "MOO-WER", JucePlugin_VersionString); hood.attach (d, *badge, pixelFace(), "MOO-WER", JucePlugin_VersionString, p.hood, [this] (const String& a, const String& b) { say (a + "   " + b); proc.history.poke(); hostChanged(); }); updates.useHood (hood);
    setResizable (true, true); applySize(); startTimerHz (30);
}
MowerEditor::~MowerEditor() { stopTimer(); proc.solo = -1; tooltips.setLookAndFeel (nullptr); }
void MowerEditor::say (const String& t) { if (stage) stage->say (t); }
void MowerEditor::preset (int step) { proc.loadPreset (proc.presetIndex + step); showList (false); }
void MowerEditor::showList (bool b) { device->list->setVisible (b); if (b) device->list->toFront (false); }
void MowerEditor::hostChanged() { proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }
void MowerEditor::setCows (bool b) { proc.cows = b ? 1 : 0; pref ("cows", proc.cows, true); say (b ? "COW: ONE PER RESONANCE, SHE EATS IT" : "NO COW, JUST THE CURVES"); }
void MowerEditor::setLive (bool b) { proc.setLive (b); proc.history.poke(); hostChanged(); say (b ? "LIVE: NO DELAY, FOR PLAYING. GRABS A TOUCH LATER" : "LIVE OFF: BEST TIMING, 1024 SAMPLES OF DELAY"); }
void MowerEditor::setQuality (int q) { proc.setQuality (q); proc.history.poke(); hostChanged(); say (qualitySay[q]); }
void MowerEditor::setLook (int l) { proc.look = l; pref ("look", l, true); device->repaint(); }
void MowerEditor::stepSize (int d) { int i = 0; const int n = numElementsInArray (sizes); while (i < n - 1 && sizes[i] < proc.sizePercent) ++i; proc.sizePercent = sizes[jlimit (0, n - 1, i + d)]; applySize(); say ("SIZE " + String (proc.sizePercent) + "%"); }
void MowerEditor::applySize() { ++fitting; getConstrainer()->setFixedAspectRatio (0); setResizeLimits (W / 2, H / 2, W * 3 / 2, H * 3 / 2); getConstrainer()->setFixedAspectRatio ((double) W / H); setSize (roundToInt (W * proc.sizePercent / 100.0), roundToInt (H * proc.sizePercent / 100.0)); --fitting; resized(); }
void MowerEditor::resized() { if (fitting || ! device || getWidth() <= 0) return; const float z = (float) getWidth() / W; proc.sizePercent = jlimit (50, 150, roundToInt (z * 100)); device->setTransform (AffineTransform::scale (z)); }
void MowerEditor::timerCallback()
{
    stage->tick(); for (auto* k : device->dials) k->tick(); String h; h << proc.presetName << (int) proc.dirty << (int) proc.flag ("mode") << (int) proc.flag ("ruffle") << (int) proc.flag ("delta") << (int) proc.flag ("bypass") << proc.quality.load() << proc.look; if (const auto n = h.hashCode64(); n != state) { state = n; device->repaint(); }
}
