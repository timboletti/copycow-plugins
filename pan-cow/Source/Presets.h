// Presets. Projekte finden ihres ueber den Namen, deshalb nichts umbenennen
#pragma once
#include "Engine.h"

namespace pan
{
struct Preset { const char* name; int link; bool split; std::vector<Fly> fly; int drunk = 0, stoned = 0, spaced = 0, sub = 65; };
struct Bank { const char* name; std::vector<Preset> list; };
inline const std::vector<Bank>& banks()
{
    // Zeiten: 0 = 1/16, 1 = 1/8 T, 2 = 1/8, 3 = 1/4, 4 = 1/4 D, 5 = 1/2, 6 = 1 BAR, 7 = 2 BARS, 8 = 4 BARS
    static const std::vector<Bank> b = {
        { "ONE FLY", {
            { "JUST A SWING", Free, false, { { Swing, 7, .8f } } }, { "SLOW DRIFT", Free, false, { { Swing, 8, .45f } } }, { "ONE BAR WALTZ", Free, false, { { Swing, 6, .7f } } }, { "WIPER", Free, false, { { Swing, 5, .85f } } }, { "SHIVER", Free, false, { { Swing, 2, .35f } } },
            { "PING PONG COW", Free, false, { { Hop, 5, 1 } } }, { "TENNIS ELBOW", Free, false, { { Hop, 3, .75f } } }, { "TYPEWRITER", Free, false, { { Sweep, 6, .9f } } }, { "TRACTOR PASSING BY", Free, false, { { Sweep, 8, 1 } } }, { "STAIRWAY TO HAY", Free, false, { { Stairs, 6, .9f } } }, { "LASSO", Free, false, { { Lasso, 8, .9f } } }, { "LOST FLY", Free, false, { { Buzz, 8, .8f } } } } },
        { "TWO FLIES", {
            { "HIGH FLYER", Free, false, { { Swing, 7, 0 }, { Swing, 7, .9f } } }, { "HATS ON THE RUN", Free, false, { { Swing, 7, 0 }, { Hop, 4, .8f } } }, { "SHAKER STAIRS", Free, false, { { Swing, 8, .1f }, { Stairs, 5, .8f } } }, { "TWO SPEEDS", Free, false, { { Swing, 8, .4f }, { Swing, 5, .8f } } },
            { "MIRROR MIRROR", Mirror, false, { { Swing, 7, .5f }, { Swing, 7, .9f } } }, { "SAWN IN HALF", Mirror, false, { { Sweep, 7, .5f }, { Sweep, 7, .9f } } }, { "CRICKET", Free, false, { { Swing, 7, 0 }, { Hop, 1, .55f } } }, { "TOP HEAVY", Free, false, { { Swing, 8, .2f }, { Lasso, 7, 1 } } } } },
        { "MORE FLIES", {
            { "EACH TO THEIR OWN", Free, false, { { Swing, 8, .25f }, { Stairs, 7, .8f }, { Swing, 7, 1 } } }, { "CAROUSEL", Free, false, { { Swing, 7, .2f }, { Swing, 7, .7f }, { Swing, 7, .85f }, { Swing, 7, 1 } } }, { "HOPSCOTCH", Free, false, { { Swing, 8, .15f }, { Hop, 7, .45f }, { Stairs, 6, .8f }, { Hop, 5, 1 } } },
            { "MARKET DAY", Free, false, { { Swing, 8, .15f }, { Buzz, 8, .5f }, { Buzz, 7, .75f }, { Buzz, 6, .95f } } }, { "CLOCK SHOP", Free, false, { { Swing, 8, 0 }, { Hop, 6, .5f }, { Hop, 5, .7f }, { Hop, 3, .85f } } }, { "WIDE PASTURE", Free, false, { { Swing, 8, 0 }, { Swing, 8, .55f }, { Lasso, 8, 1 } } },
            { "MIDS GO FISHING", Free, false, { { Swing, 8, 0 }, { Swing, 6, .85f }, { Swing, 8, .1f } } }, { "RUSH HOUR", Free, false, { { Swing, 7, .1f }, { Sweep, 6, .6f }, { Sweep, 5, .8f }, { Sweep, 4, 1 } } } } },
        { "LINKED", {
            { "FOLLOW THE LEADER", Chase, false, { { Swing, 7, .3f }, { Swing, 7, .6f }, { Swing, 7, .8f }, { Swing, 7, 1 } } }, { "GOOSE STEP", Chase, false, { { Stairs, 6, .2f }, { Stairs, 6, .6f }, { Stairs, 6, .8f }, { Stairs, 6, 1 } } }, { "DOMINO", Chase, false, { { Hop, 6, .2f }, { Hop, 6, .6f }, { Hop, 6, .85f }, { Hop, 6, 1 } } }, { "CONGA LINE", Chase, false, { { Sweep, 7, .2f }, { Sweep, 7, .7f }, { Sweep, 7, 1 } } },
            { "SMALL ONES ARE FASTER", Double, false, { { Swing, 8, .15f }, { Swing, 8, .6f }, { Swing, 8, .9f } } }, { "GEARBOX", Double, false, { { Stairs, 8, .15f }, { Stairs, 8, .5f }, { Stairs, 8, .75f }, { Stairs, 8, 1 } } }, { "FAN BELT", Double, false, { { Hop, 7, .1f }, { Hop, 7, .5f }, { Hop, 7, .7f }, { Hop, 7, .9f } } },
            { "BUTTERFLY", Mirror, false, { { Swing, 8, .2f }, { Swing, 8, .6f }, { Swing, 8, .8f }, { Swing, 8, 1 } } }, { "ZIPPER", Mirror, false, { { Hop, 5, .1f }, { Hop, 5, .6f }, { Hop, 5, .8f }, { Hop, 5, 1 } } }, { "TWO ROPES", Mirror, false, { { Lasso, 8, .2f }, { Lasso, 8, .7f }, { Lasso, 8, 1 } } } } },
        { "L AND R", {
            { "CHANGE SEATS", Free, true, { { Swing, 7, 1 } } }, { "STEREO BREATHES", Free, true, { { Swing, 8, .35f } } }, { "SWAP ON THE ONE", Free, true, { { Hop, 7, 1 } } }, { "LEAN IN", Free, true, { { Swing, 6, .5f } } }, { "TWO DANCERS", Free, true, { { Swing, 8, .2f }, { Swing, 7, .9f } } },
            { "FOUR DANCERS", Chase, true, { { Swing, 7, .15f }, { Swing, 7, .5f }, { Swing, 7, .75f }, { Swing, 7, 1 } } }, { "OPEN GATE", Double, true, { { Swing, 8, .1f }, { Swing, 8, .5f }, { Swing, 8, .8f } } }, { "WANDERING SPEAKERS", Free, true, { { Buzz, 8, .7f } } }, { "SQUARE DANCE", Mirror, true, { { Stairs, 7, .2f }, { Stairs, 7, .7f }, { Stairs, 7, 1 } } } } },
        { "MOODS", {
            { "ONE TOO MANY", Free, false, { { Swing, 7, .7f } }, 60 }, { "RODEO NIGHT", Free, false, { { Swing, 8, .15f }, { Lasso, 8, .8f }, { Swing, 6, .8f } }, 60 }, { "WHO MOVED THE BARN", Chase, false, { { Stairs, 7, .2f }, { Stairs, 7, .7f }, { Stairs, 7, 1 } }, 85 }, { "COUCH FLY", Free, false, { { Swing, 7, .4f }, { Swing, 6, .9f } }, 0, 75 }, { "STICKY TAPE", Free, false, { { Sweep, 6, .85f } }, 0, 90 }, { "NAP TIME", Mirror, false, { { Swing, 8, .3f }, { Swing, 8, .7f }, { Swing, 8, 1 } }, 15, 60 },
            { "ACROSS THE VALLEY", Free, false, { { Swing, 7, .7f } }, 0, 0, 45 }, { "ECHO HOPS", Free, false, { { Hop, 6, .1f }, { Hop, 5, .9f } }, 0, 0, 60 }, { "LOST IN SPACE", Free, false, { { Swing, 8, .2f }, { Buzz, 7, .8f }, { Sweep, 7, 1 }, { Lasso, 8, 1 } }, 0, 0, 75 }, { "THREE DAYS AWAKE", Double, false, { { Buzz, 8, .3f }, { Buzz, 8, .7f }, { Buzz, 8, .9f }, { Buzz, 8, 1 } }, 45, 45, 45 }, { "SWARM ALERT", Free, false, { { Buzz, 7, .2f }, { Buzz, 6, .8f }, { Buzz, 5, .9f }, { Buzz, 4, 1 } }, 70, 0, 50 } } } };
    return b;
}
} // namespace pan
