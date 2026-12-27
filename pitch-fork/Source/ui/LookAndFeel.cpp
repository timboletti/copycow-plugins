#include "LookAndFeel.h"
#include "BinaryData.h"
using namespace juce;

CopycowLook::CopycowLook()
{
    using namespace colours;
    setColour (ResizableWindow::backgroundColourId, bg);
    setColour (Label::textColourId, value);
    setColour (TextEditor::backgroundColourId, display); setColour (TextEditor::textColourId, value);
    setColour (TextEditor::outlineColourId, grid); setColour (TextEditor::focusedOutlineColourId, active);
    setColour (TextEditor::highlightColourId, active.withAlpha (.5f)); setColour (TextEditor::highlightedTextColourId, Colours::white); setColour (CaretComponent::caretColourId, dot);
    setColour (PopupMenu::backgroundColourId, display); setColour (PopupMenu::textColourId, value);
    setColour (PopupMenu::highlightedBackgroundColourId, active); setColour (PopupMenu::highlightedTextColourId, Colours::white); setColour (PopupMenu::headerTextColourId, name);
    setColour (TooltipWindow::backgroundColourId, display); setColour (TooltipWindow::textColourId, value); setColour (TooltipWindow::outlineColourId, zero);
    setColour (AlertWindow::backgroundColourId, display); setColour (AlertWindow::textColourId, value); setColour (AlertWindow::outlineColourId, zero);
}

Font CopycowLook::font (float h)
{
    static const auto face = Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize);
    return Font (FontOptions (face).withPointHeight (h));
}

// Alle Textschalter sitzen im Display: aktiv = invertiert
void CopycowLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0, 2);
    if (b.getToggleState() || down) { g.setColour (down ? colours::active : colours::value); g.fillRect (r); }
}
void CopycowLook::drawButtonText (Graphics& g, TextButton& b, bool over, bool down)
{
    using namespace colours;
    const auto base = b.getComponentID() == "value" ? value : b.getComponentID() == "arrow" ? name : violet;
    const float tw = GlyphArrangement::getStringWidth (font (19), b.getButtonText()), room = (float) b.getWidth();
    g.setFont (font (tw > room ? jmax (13.0f, std::floor (19 * room / tw)) : 19.0f)); g.setColour (down ? Colours::white : b.getToggleState() ? display : (over ? Colours::white : base).withMultipliedAlpha (b.isEnabled() ? 1.0f : .4f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred, true);
}
