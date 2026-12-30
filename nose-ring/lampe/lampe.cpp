// Setzt die Update-Lampe aus dem Design-Kit in das Fenster eines Plugins, das selbst ohne JUCE gebaut ist.
// Lampe und Liste werden kleine Unteransichten, der Rest des Fensters bleibt unberuehrt. Die Plakette gehoert der Platine (src/board.h), hier
// gibt es sie nur unsichtbar, damit das Menue bei ihr aufgeht.
#include "updatelamp.h"
#include "lampe.h"
#define EXPORT extern "C" __attribute__((visibility("default")))
namespace {
struct Badge : juce::Component, juce::SettableTooltipClient {};
struct Lampe
{
    juce::SharedResourcePointer<juce::ScopedJuceInitialiser_GUI> juceLebt;
    juce::Component content; Badge badge;
    juce::TooltipWindow tips { nullptr, 600 };
    copycow::UpdateLamp updates;   // zuletzt, damit sie zuerst abgebaut wird
};
juce::Rectangle<int> rect (LampRect r) { return juce::Rectangle<float> (r.x, r.y, r.w, r.h).toNearestInt(); }
}
EXPORT void* lampCreate (void* view, const void* font, size_t bytes, const char* version, LampRect badge, LampRect display)
{
    auto* l = new Lampe;
    l->badge.setBounds (rect (badge));
    l->updates.attach (l->content, l->badge, rect (display), juce::Typeface::createSystemTypefaceFor (font, bytes), "nose-ring", "NOSE-RING", version);
    const auto flags = juce::ComponentPeer::windowIsSemiTransparent | juce::ComponentPeer::windowIgnoresKeyPresses;
    l->updates.useHood (l->badge); l->badge.addToDesktop (flags, view); l->badge.setVisible (false);
    while (auto* c = l->content.getChildComponent (0)) c->addToDesktop (flags, view);   // Lampe, dann Liste
    return l;
}
EXPORT void lampLayout (void* lamp, LampRect badge, LampRect display)
{
    auto* l = static_cast<Lampe*> (lamp); l->badge.setBounds (rect (badge)); l->updates.setLayout (rect (badge), rect (display));
}
EXPORT void lampMenu (void* lamp)
{
    auto* l = static_cast<Lampe*> (lamp); const auto now = juce::Time::getCurrentTime();
    const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), {}, juce::ModifierKeys::rightButtonModifier, juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation, juce::MouseInputSource::defaultRotation,
                              juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY, &l->badge, &l->badge, now, {}, now, 1, false);
    ((juce::MouseListener*) &l->updates)->mouseUp (e);      // updatelamp.h bleibt unveraendert, dort ist die Basisklasse privat
}
EXPORT void lampDestroy (void* lamp) { delete static_cast<Lampe*> (lamp); }
