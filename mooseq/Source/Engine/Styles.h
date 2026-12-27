#pragma once
#include "HeldNotes.h"

namespace copycow
{
/** The ARP knob. Saved with automation: only ever append. */
enum class Style { drawn, up, down, upDown, downUp, outIn, inOut, thumb, pinky, played, dice, count };
inline constexpr std::array<const char*, (size_t) Style::count> styleNames
    { "DRAWN", "UP", "DOWN", "UP DOWN", "DOWN UP", "OUT IN", "IN OUT", "THUMB", "PINKY", "PLAYED", "DICE" };

/** Gives every sounding step the note the style wants, over whole octaves as far as
    the six rows reach. Rhythm, accents, lengths and chances stay as drawn.
    dice: one random number 0..1 per step. */
void applyStyle (Steps&, Style, const HeldNotes&, const std::array<float, numSteps>& dice) noexcept;
}
