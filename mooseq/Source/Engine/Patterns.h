#pragma once
#include "Types.h"
#include <string>
#include <vector>

/** Ready-made patterns, the RANDOM generator and its names. Not for the audio thread. */
namespace copycow::patterns
{
struct Named { std::string name; Steps steps; };
struct Group { const char* title; int first, count; };

const std::vector<Named>& factory();
const std::vector<Group>& groups();

/** A new, musical pattern. Same seed, same pattern. Locked steps are kept. */
Steps random (uint32_t seed, const Steps& previous);
std::string randomName (uint32_t seed);
/** "MUDDY HOOF" -> "MUDDY HOOF 2" -> "MUDDY HOOF 3" */
std::string nextName (const std::string&);

std::string toText (const Steps&);
/** Returns false and leaves the steps alone if the text is damaged. */
bool fromText (const std::string&, Steps&);
}
