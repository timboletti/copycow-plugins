#pragma once
/** Masse des Geraets, passend zu design/layouts.py. Jedes Plugin hat seine eigene Datei mit diesem Namen. */
namespace ducks::device
{
    inline constexpr int width = 960, height = 852;
    inline constexpr int row1 = 504, row2 = 702;       // Mitten der beiden Reglerreihen
    inline constexpr int footer = 823;                 // Mitte der Fusszeile
    inline constexpr int duckX = 538, duckY = 228;     // DUCK im Display, bei den anderen Werten
}
