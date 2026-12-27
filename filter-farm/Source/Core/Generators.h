#pragma once
#include <string>
#include "Pattern.h"

/*  Pattern generators. Pure functions: same arguments + same seed = same result.
    They run on the message thread and never touch the audio engine directly. */
namespace fs
{
enum class RandomStyle : int { Subtle = 0, Rhythmic, Chaotic, Acid, Experimental };
enum class CharacterStyle : int { Groove = 0, Acid, Liquid, Minimal, Broken, Industrial, Hypnotic, Chaos };

Pattern randomize (RandomStyle, uint64_t seed);
Pattern generateCharacter (CharacterStyle, uint64_t seed);

/** Varies steps [first, last] of a pattern. amount 0 returns it unchanged, 1 is the boldest variation. */
Pattern stitch (const Pattern& source, float amount, int first, int last, uint64_t seed);

//==== What the interface uses: one button, one style, one amount ================
inline const char* const kStyleNames[] = { "Surprise Me", "Subtle", "Groove", "Rhythmic", "Minimal", "Hypnotic", "Liquid",
                                           "Acid", "Broken", "Industrial", "Experimental", "Chaos" };
constexpr int kNumStyles = 12;

/** amount 1 builds a new pattern in the style. Less keeps more of `source`: up to 0.5 it is only varied,
    above that new steps are mixed in. */
Pattern grow (const Pattern& source, int style, float amount, uint64_t seed);

/** A funky name for a pattern. The same seed and style always give the same name. */
std::string funkyName (int style, uint64_t seed);
} // namespace fs
