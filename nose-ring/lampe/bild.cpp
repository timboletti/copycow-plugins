// Pruefbild auf Linux: legt Lampe und Liste an ihre Stellen im fertigen Bild der Oberflaeche. bild <bild.png> <font.ttf> <version> <aus1.png> <aus2.png>
#include "updatelamp.h"
#include <cstdio>
struct Badge : juce::Component, juce::SettableTooltipClient {};
int main (int, char** a)
{
    juce::ScopedJuceInitialiser_GUI init; juce::MemoryBlock f; juce::File (a[2]).loadFileAsData (f);
    juce::Component content; content.setSize (960, 816); Badge badge; badge.setBounds (690, 26, 230, 66); content.addAndMakeVisible (badge);
    copycow::UpdateLamp u; u.attach (content, badge, { 40, 130, 804, 182 }, juce::Typeface::createSystemTypefaceFor (f.getData(), f.getSize()), "nose-ring", "NOSE-RING", a[3]); badge.setVisible (false);
    printf ("Update: %d, Hinweis: %s\n", u.hasUpdate(), badge.getTooltip().toRawUTF8());
    for (int i = 0; i < 2; ++i)
    {
        u.showPanel (i == 1); auto im = juce::ImageFileFormat::loadFrom (juce::File (a[1])).convertedToFormat (juce::Image::ARGB);
        { juce::Graphics g (im); g.drawImageAt (content.createComponentSnapshot (content.getLocalBounds(), false, 2.0f), 0, 0); }
        juce::File out (a[4 + i]); out.deleteFile(); juce::FileOutputStream s (out); juce::PNGImageFormat().writeImageToStream (im, s);
    }
    return u.hasUpdate() ? 0 : 1;
}
