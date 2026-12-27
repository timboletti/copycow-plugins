#include "NoteOutput.h"

namespace copycow
{
void NoteOutput::noteOn (int sample, int note, int velocity, double release) noexcept
{
    // Always keep room to release all 128 pitches; drop the new note, never an off.
    if (note < 0 || note > 127 || numEvents + 2 > capacity - 128)
        return;

    noteOff (sample, note);
    events[(size_t) numEvents++] = { sample, true, note, velocity };
    releaseAt[(size_t) note] = release;
    sounding[(size_t) note] = true;
    ++soundingCount;
}

void NoteOutput::noteOff (int sample, int note) noexcept
{
    if (! sounding[(size_t) note])
        return;

    events[(size_t) numEvents++] = { sample, false, note, 0 };
    sounding[(size_t) note] = false;
    --soundingCount;
}

void NoteOutput::releaseAll (int sample) noexcept
{
    for (int n = 0; n < 128 && soundingCount > 0; ++n)
        noteOff (sample, n);
}

int NoteOutput::nextRelease() const noexcept
{
    if (soundingCount == 0)
        return -1;

    int best = -1;
    for (int n = 0; n < 128; ++n)
        if (sounding[(size_t) n] && (best < 0 || releaseAt[(size_t) n] < releaseAt[(size_t) best]))
            best = n;
    return best;
}
}
