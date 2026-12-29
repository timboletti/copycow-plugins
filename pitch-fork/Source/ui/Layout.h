#pragma once
// Automatisch erzeugt von design/geraet.py (Hauptgeraet) und design/schublade.py. Koordinaten in Fensterpixeln bei 100 %.
namespace layout
{
inline constexpr int width = 1200, height = 962, shakeWidth = 424, shakeGap = 6, footerY = 933, spriteScale = 2;
struct Rect { float x, y, w, h; };
struct Control { const char* id; float x, y, r; };
struct Sprite { const char* id; float x, y, w, h; int atlasX; };
inline constexpr Rect screen { 40.0f, 130.0f, 1024.0f, 320.0f }, shakeScreen { 24.0f, 74.0f, 230.0f, 813.0f };
inline constexpr Rect badge { 930.0f, 26.0f, 230.0f, 66.0f };
// Schublade: Zeile n beginnt bei shakeTop + n * shakeRow, y-Werte zaehlen von dort
inline constexpr float shakeTop = 102.0f, shakeRow = 97.625f, shakeRateX = 295.0f, shakeRateY = 51.812f, shakeRateR = 15.5f, shakeDepthX = 349.0f, shakeDepthY = 41.812f, shakeDepthR = 22.5f, shakeRangeX = 393.0f, shakeRangeY = 54.812f;
inline constexpr Rect strips[] = {
    { 1106.0f, 130.0f, 54.0f, 320.0f },
};
inline constexpr Control controls[] = {
    { "range", 110.0f, 586.0f, 54.0f },
    { "formant", 318.0f, 586.0f, 54.0f },
    { "drive", 604.0f, 586.0f, 42.0f },
    { "rate", 812.0f, 586.0f, 54.0f },
    { "smoothing", 1064.0f, 586.0f, 42.0f },
    { "drunk", 90.0f, 800.0f, 38.0f },
    { "stoned", 206.0f, 800.0f, 38.0f },
    { "spaced", 326.0f, 800.0f, 38.0f },
    { "mutate", 614.0f, 800.0f, 38.0f },
    { "stereoOffset", 747.0f, 800.0f, 34.0f },
    { "stereoSpread", 844.0f, 800.0f, 34.0f },
    { "mix", 969.0f, 800.0f, 38.0f },
    { "gain", 1052.0f, 800.0f, 30.0f },
};
// Hauptgeraet; Eintraege mit "shake" zaehlen ab der linken oberen Ecke der Schublade
inline constexpr Sprite sprites[] = {
    { "randomize", 444.0f, 754.0f, 92.0f, 92.0f, 0 },
    { "bypass", 1087.0f, 759.0f, 82.0f, 82.0f, 184 },
    { "formantLink", 184.0f, 554.0f, 60.0f, 76.0f, 348 },
    { "character", 458.0f, 554.0f, 60.0f, 76.0f, 468 },
    { "sync", 908.0f, 554.0f, 60.0f, 76.0f, 588 },
    { "shakeRandom", 138.0f, 905.0f, 40.0f, 40.0f, 708 },
    { "shakeClear", 336.0f, 905.0f, 40.0f, 40.0f, 788 },
    { "shakeLed0", 282.0f, 116.0f, 16.0f, 16.0f, 868 },
    { "shakeLed1", 282.0f, 213.5f, 16.0f, 16.0f, 900 },
    { "shakeLed2", 282.0f, 311.0f, 16.0f, 16.0f, 932 },
    { "shakeLed3", 282.0f, 409.0f, 16.0f, 16.0f, 964 },
    { "shakeLed4", 282.0f, 506.5f, 16.0f, 16.0f, 996 },
    { "shakeLed5", 282.0f, 604.0f, 16.0f, 16.0f, 1028 },
    { "shakeLed6", 282.0f, 701.5f, 16.0f, 16.0f, 1060 },
    { "shakeLed7", 282.0f, 799.5f, 16.0f, 16.0f, 1092 },
    { "modRight", 1099.0f, 897.0f, 82.0f, 72.0f, 1124 },
    { "modLeft", 1099.0f, 897.0f, 82.0f, 72.0f, 1288 },
};
}
