#include "Styles.h"
#include <algorithm>

namespace copycow
{
void applyStyle (Steps& steps, Style style, const HeldNotes& chord, const std::array<float, numSteps>& dice) noexcept
{
    if (style == Style::drawn)
        return;

    const int size = chord.size() > 0 ? chord.size() : 3;
    const int top = size == 1 ? 3 : size > numDegrees ? numDegrees : size * (numDegrees / size);

    std::array<int, 2 * numDegrees> run {};
    int length = 0;
    const auto add = [&] (int degree) { run[(size_t) length++] = degree; };

    switch (style)
    {
        case Style::down:   for (int i = top; --i >= 0;) add (i); break;
        case Style::upDown: for (int i = 0; i < top; ++i) add (i); for (int i = top - 1; --i > 0;) add (i); break;
        case Style::downUp: for (int i = top; --i >= 0;) add (i); for (int i = 1; i < top - 1; ++i) add (i); break;
        case Style::outIn:  for (int i = 0; i < top; ++i) add (i % 2 ? top - 1 - i / 2 : i / 2); break;
        case Style::inOut:  for (int i = top; --i >= 0;) add (i % 2 ? top - 1 - i / 2 : i / 2); break;
        case Style::thumb:  for (int i = 1; i < top; ++i) { add (0); add (i); } break;
        case Style::pinky:  for (int i = 0; i < top - 1; ++i) { add (i); add (top - 1); } break;
        case Style::played:
            if (chord.size() > 1)
            {
                for (int octave = 0; octave < top; octave += size)
                    for (int i = 0; i < size; ++i)
                        if (const int d = chord.pressed (i) + octave; d < numDegrees && length < numDegrees)
                            add (d);
                break;
            }
            [[fallthrough]];
        case Style::drawn: case Style::up: case Style::dice: case Style::count:
            for (int i = 0; i < top; ++i) add (i);
            break;
    }

    int n = 0;
    for (size_t i = 0; i < steps.size(); ++i)
        if (steps[i].degree >= 0)
        {
            const int pick = style == Style::dice ? std::min (length - 1, (int) (dice[i] * (float) length)) : n++ % length;
            steps[i].degree = run[(size_t) pick];
        }
}
}
