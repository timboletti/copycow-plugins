#pragma once
#include <juce_core/juce_core.h>
// A fresh, silly name for every roll of the dice.
inline juce::String rollName (juce::Random& r)
{
    static const char* const how[] = { "Drunken", "Holy", "Cosmic", "Moody", "Nervous", "Sleepy", "Fermented", "Haunted", "Illegal", "Sweaty", "Velvet", "Lactose", "Unpasteurized", "Electric", "Confused", "Wobbly", "Sacred", "Grumpy", "Liquid", "Forbidden", "Jetlagged", "Homemade", "Tiny", "Gigantic", "Melted", "Psychedelic", "Suspicious", "Emotional", "Turbo", "Lonely", "Barefoot", "Radioactive", "Polite", "Feral", "Budget", "Medieval", "Quantum", "Greasy", "Underwater", "Retired", "Glittering", "Soggy", "Stolen", "Hypnotic", "Organic", "Clumsy", "Caffeinated", "Vintage" };
    static const char* const what[] = { "Heifer", "Udder", "Pasture", "Milkshake", "Cowbell", "Calf", "Bull", "Haystack", "Butter", "Yoghurt", "Tractor", "Barn", "Hoof", "Cheese Wheel", "Meadow", "Moo", "Cud", "Buttermilk", "Fondue", "Pitchfork", "Dung Beetle", "Farmhand", "Milkman", "Stampede", "Clover", "Horsefly", "Salt Lick", "Silo", "Gouda", "Cream Puff", "Rodeo", "Scarecrow", "Manure", "Milk Tooth", "Cow Lick", "Rumen", "Buffalo", "Mozzarella", "Wheelbarrow", "Kefir" };
    static const char* const place[] = { "in Space", "at 4 AM", "on the Dancefloor", "in the Fog", "on the Moon", "behind the Barn", "without a Licence", "in Slow Motion", "on Holiday", "at the Afterhour", "in a Blender", "under the Sofa", "from Outer Essen", "with Extra Cream", "in the Rain", "on a Unicycle", "after Sunday Lunch", "in Zero Gravity", "at the Dentist", "with a Moustache" };
    static const char* const verb[] = { "Chewing", "Milking", "Tickling", "Chasing", "Whispering to", "Kissing", "Painting", "Borrowing", "Teleporting", "Marrying", "Ironing", "Interviewing", "Juggling", "Microwaving", "Tuning", "Losing" };
    static const char* const who[] = { "Berta", "Elsa", "Gerda", "Hildegard", "Rosi", "Resi", "Lieselotte", "Uschi", "Heidi", "Trude", "Wilma", "Erna", "Gisela", "Olga" };
    static const char* const job[] = { "Overdose", "Therapy", "Conspiracy", "Disco", "Breakdown", "Ritual", "Karaoke", "Tax Return", "Escape", "Reunion", "Incident", "Yoga", "Symphony", "Emergency", "Honeymoon", "Paradox" };
    auto pick = [&r] (const auto& list) { return juce::String (list[r.nextInt ((int) std::size (list))]); };
    switch (r.nextInt (9))
    {
        case 0: case 1: case 2: return pick (how) + " " + pick (what);
        case 3: return pick (what) + " " + pick (place);
        case 4: return pick (verb) + " the " + pick (what);
        case 5: return pick (what) + " " + pick (job);
        case 6: return pick (how) + " " + pick (who);
        case 7: return pick (who) + " " + pick (place);
        default: return pick (who) + "'s " + pick (how) + " " + pick (what);
    }
}
