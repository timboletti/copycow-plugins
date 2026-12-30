#pragma once
/** Masse des Geraets, passend zu design/layouts.py. Jedes Plugin hat seine eigene Datei mit diesem Namen. */
namespace ducks::device
{
    inline constexpr int width = 960, height = 874;
    inline constexpr int row1 = 526, row2 = 724;       // Mitten der beiden Reglerreihen
    inline constexpr int footer = 845;                 // Mitte der Fusszeile
    inline constexpr int turnRight = 602;              // Pfeile fuer Rueckgaengig enden hier, am Ende des Spektrums
}
