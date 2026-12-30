// Platine unter der Plakette: Klang, Speichern, Bedienung. Bilder nur mit Ordner
#pragma once
#include "CowTests.h"
inline void hoodTests (HerdProcessor& p, Host& h, const File& dir)
{
    const double sr = 48000; p.look = 1; p.loadPreset (0); p.random.setSeed (3);
    Sound x (2, (int) (12 * sr)); x.clear(); Random q (5);
    for (int c = 0; c < 24; ++c) for (double f : { 220.0, 277.18, 329.63 }) { const double f2 = f * (c % 4 == 3 ? 1.122 : 1); for (int i = 0; i < (int) (0.3 * sr); ++i) { const int at = (int) (c * 0.375 * sr) + i; if (at < x.getNumSamples()) for (int s = 0; s < 2; ++s) for (int k = 1; k < 9; ++k) x.addSample (s, at, (float) (0.12 / k * std::sin (2 * cow::pi * f2 * k * i / sr) * std::exp (-i / (0.08 * sr)) * jmin (1.0, i / 90.0))); } }
    auto go = [&] (int mode, float noise) { p.hood.mode = mode; p.hood.noise = noise; h.ppq = 0; return run (p, h, x, sr, 256, true); };
    auto level = [&] (const Sound& a) { return Decibels::gainToDecibels (a.getRMSLevel (0, (int) sr, a.getNumSamples() - (int) sr)); };
    const auto clean = go (0, 0); { const auto again = go (0, 0); float d = 0; for (int i = 0; i < clean.getNumSamples(); ++i) d = jmax (d, std::abs (clean.getSample (0, i) - again.getSample (0, i))); CHECK (d == 0, "CLEAN ist jedes Mal gleich"); }
    for (int m : { 1, 2 }) { const auto y = go (m, 0); const float d = level (y) - level (clean); CHECK (std::abs (d) < 2.5f, copycow::Hood::modeName (m) << " bleibt etwa gleich laut (" << d << " dB)"); CHECK (y.getMagnitude (0, y.getNumSamples()) < 1.5f, copycow::Hood::modeName (m) << " uebersteuert nicht"); }
    { auto s = x; s.clear(); std::swap (x, s); const auto y = go (2, 1); std::swap (x, s); CHECK (y.getMagnitude (0, y.getNumSamples()) < 1.0e-5f, "NOISE schweigt ohne Musik (" << y.getMagnitude (0, y.getNumSamples()) << ")"); }
    { p.setParam ("on", 0); const auto y = go (2, 1); float d = 0; for (int i = (int) sr; i < y.getNumSamples(); ++i) d = jmax (d, std::abs (y.getSample (0, i) - x.getSample (0, i))); CHECK (d < 1.0e-6f, "ON aus: auch die Platine ist aus (" << d << ")"); p.setParam ("on", 1); }
    { p.hood.mode = 2; p.hood.noise = 0.4f; MemoryBlock b; p.getStateInformation (b); p.loadPreset (3); p.randomise(); CHECK (p.hood.mode == 2 && p.hood.noise > 0.39f, "Presets und RANDOM lassen die Platine in Ruhe"); p.hood.mode = 0; p.hood.noise = 0; p.setStateInformation (b.getData(), (int) b.getSize()); CHECK (p.hood.mode == 2 && std::abs (p.hood.noise - 0.4f) < 1.0e-4f, "Platine kommt aus dem Projekt zurueck");
      auto xml = AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); xml->removeAttribute ("hoodMode"); xml->removeAttribute ("hoodNoise"); MemoryBlock old; AudioProcessor::copyXmlToBinary (*xml, old); p.setStateInformation (old.getData(), (int) old.getSize()); CHECK (p.hood.mode == 0 && p.hood.noise == 0, "Alte Projekte bleiben CLEAN"); }

    p.loadPreset (0); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& he = static_cast<HerdEditor&> (*e); auto& b = he.hood; CHECK (! b.isVisible(), "Platine ist zu"); b.open(); CHECK (b.isVisible() && b.getBounds() == he.badge->getBounds(), "Platine geht auf, genau so gross wie die Plakette");
    const float kx = (float) b.getWidth() / b.width, ky = (float) b.getHeight() / b.height; auto at = [&] (float x_, float y_) { return Point<float> (x_ * kx, y_ * ky); };
    for (int m : { 1, 2, 0 }) { click (&b, at (64.0f + 105.0f * (float) m, 95), at (64.0f + 105.0f * (float) m, 95)); CHECK (p.hood.mode == m, "Klick auf " << copycow::Hood::modeName (m)); if (! dir.getFullPathName().isEmpty()) { b.setNoise ((float) m * 0.5f); save (dir.getChildFile ("platine" + String (m) + ".png"), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f)); } }
    b.setNoise (0); click (&b, at (388, 50), at (388, 50).translated (0, -85), true); CHECK (std::abs (p.hood.noise - 0.5f) < 0.03f, "NOISE laesst sich ziehen (" << p.hood.noise.load() << ")");
    he.updates.read (R"({"plugins":{"herd-again":{"version":"99.0.0","changes":[{"version":"99.0.0","new":["Test"]}]}}})"); click (&b, at (100, 20), at (100, 20)); CHECK (! he.updates.isPanelShowing(), "Klick auf die Platine oeffnet nicht die Neuerungen"); he.updates.showPanel (true); CHECK (he.updates.isPanelShowing(), "Die Lampe zeigt sie weiter");
    b.close(); CHECK (! b.isVisible(), "Platine geht wieder zu"); p.hood.mode = 0; p.hood.noise = 0;
}
