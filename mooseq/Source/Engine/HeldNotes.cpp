#include "HeldNotes.h"

namespace copycow
{
void HeldNotes::handle (const MidiIn& e) noexcept
{
    const auto bit = (uint16_t) (1u << ((e.channel - 1) & 15));
    const auto n = (size_t) (e.note & 127);

    switch (e.type)
    {
        case MidiIn::Type::noteOn:
            if (latch)
            {
                if (! anyKeyDown())
                    latched.fill (false);
                latched[n] = true;
            }
            down[n] |= bit;
            sustained[n] &= (uint16_t) ~bit;
            pressedAt[n] = ++presses;
            velocities[n] = (uint8_t) e.value;
            break;

        case MidiIn::Type::noteOff:
            if ((down[n] & bit) != 0 && (pedal & bit) != 0)
                sustained[n] |= bit;
            down[n] &= (uint16_t) ~bit;
            break;

        case MidiIn::Type::sustain:
            if (e.value >= 64)
            {
                pedal |= bit;
            }
            else
            {
                pedal &= (uint16_t) ~bit;
                for (auto& s : sustained)
                    s &= (uint16_t) ~bit;
            }
            break;

        case MidiIn::Type::allNotesOff:
            for (auto& d : down)      d &= (uint16_t) ~bit;
            for (auto& s : sustained) s &= (uint16_t) ~bit;
            break;
    }

    rebuild();
}

void HeldNotes::clear() noexcept
{
    down.fill (0);
    sustained.fill (0);
    latched.fill (false);
    pedal = 0;
    count = 0;
}

bool HeldNotes::anyKeyDown() const noexcept
{
    for (auto d : down)
        if (d != 0)
            return true;
    return false;
}

void HeldNotes::setLatch (bool on) noexcept
{
    if (on == latch)
        return;
    latch = on;
    // Switching on catches what is playing now, switching off lets go of it.
    for (size_t n = 0; n < 128; ++n)
        latched[n] = on && (down[n] != 0 || sustained[n] != 0);
    rebuild();
}

void HeldNotes::rebuild() noexcept
{
    count = 0;
    for (int i = 0; i < 128; ++i)
        if (contains (i))
            sorted[(size_t) count++] = (uint8_t) i;

    for (int i = 0; i < count; ++i)
    {
        int j = i;
        for (; j > 0 && pressedAt[sorted[byTime[(size_t) j - 1]]] > pressedAt[sorted[(size_t) i]]; --j)
            byTime[(size_t) j] = byTime[(size_t) j - 1];
        byTime[(size_t) j] = (uint8_t) i;
    }
}
}
