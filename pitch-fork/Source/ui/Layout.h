#pragma once
// Automatisch erzeugt von design/bake.py (Hauptgeraet) und design/schublade.py. Koordinaten in Fensterpixeln bei 100 %.
namespace layout
{
inline constexpr int width = 1200, height = 962, shakeWidth = 424, shakeGap = 6, footerY = 933, spriteScale = 2;
struct Rect { float x, y, w, h; };
struct Control { const char* id; float x, y, r, valueX, valueY, valueW; };
struct Sprite { const char* id; float x, y, w, h; int atlasX; };
inline constexpr Rect screen { 40.0f, 130.0f, 1120.0f, 258.0f }, shakeScreen { 24.0f, 74.0f, 230.0f, 813.0f };
inline constexpr Rect badge { 930.0f, 26.0f, 230.0f, 66.0f };
// Schublade: Zeile n beginnt bei shakeTop + n * shakeRow, y-Werte zaehlen von dort
inline constexpr float shakeTop = 102.0f, shakeRow = 97.625f, shakeRateX = 295.0f, shakeRateY = 51.812f, shakeRateR = 15.5f, shakeDepthX = 349.0f, shakeDepthY = 41.812f, shakeDepthR = 22.5f, shakeRangeX = 393.0f, shakeRangeY = 54.812f;
inline constexpr Rect strips[] = {
    { 54.0f, 457.0f, 191.6f, 34.0f },
    { 265.6f, 457.0f, 199.4f, 34.0f },
    { 484.9f, 457.0f, 232.6f, 34.0f },
    { 737.6f, 457.0f, 192.9f, 34.0f },
    { 950.4f, 457.0f, 195.6f, 34.0f },
    { 54.0f, 653.0f, 234.2f, 34.0f },
    { 308.2f, 653.0f, 589.3f, 34.0f },
    { 917.5f, 653.0f, 228.5f, 34.0f },
    { 54.0f, 781.0f, 379.7f, 34.0f },
    { 447.7f, 781.0f, 123.6f, 34.0f },
    { 585.3f, 781.0f, 238.2f, 34.0f },
    { 837.5f, 781.0f, 59.5f, 34.0f },
    { 911.1f, 781.0f, 161.4f, 34.0f },
    { 1086.5f, 781.0f, 59.5f, 34.0f },
};
inline constexpr Control controls[] = {
    { "range", 108.4f, 561.0f, 50.0f, 108.4f, 481.0f, 108.8f },
    { "depth", 204.2f, 561.0f, 37.0f, 204.2f, 481.0f, 82.8f },
    { "rate", 320.0f, 561.0f, 50.0f, 320.0f, 481.0f, 108.8f },
    { "smoothing", 419.7f, 561.0f, 37.0f, 419.7f, 481.0f, 90.6f },
    { "randomize", 546.9f, 561.0f, 36.0f, 546.9f, 481.0f, 123.8f },
    { "mutate", 663.2f, 561.0f, 50.0f, 663.2f, 481.0f, 108.8f },
    { "formant", 792.6f, 561.0f, 37.0f, 792.6f, 481.0f, 110.1f },
    { "drive", 889.0f, 561.0f, 37.0f, 889.0f, 481.0f, 82.8f },
    { "mix", 1004.8f, 561.0f, 50.0f, 1004.8f, 481.0f, 108.8f },
    { "bypass", 1102.6f, 561.0f, 33.0f, 1102.6f, 481.0f, 86.8f },
    { "fine", 87.8f, 726.0f, 26.0f, 87.8f, 677.0f, 67.6f },
    { "motion", 155.3f, 726.0f, 26.0f, 155.3f, 677.0f, 67.6f },
    { "scale", 238.7f, 726.0f, 26.0f, 238.7f, 677.0f, 99.1f },
    { "sync", 342.0f, 726.0f, 26.0f, 342.0f, 677.0f, 67.6f },
    { "feel", 413.2f, 726.0f, 26.0f, 413.2f, 677.0f, 74.8f },
    { "length", 487.7f, 726.0f, 26.0f, 487.7f, 677.0f, 74.4f },
    { "phase", 558.7f, 726.0f, 26.0f, 558.7f, 677.0f, 67.6f },
    { "trigger", 640.1f, 726.0f, 26.0f, 640.1f, 677.0f, 95.1f },
    { "threshold", 725.0f, 726.0f, 26.0f, 725.0f, 677.0f, 74.8f },
    { "every", 796.2f, 726.0f, 26.0f, 796.2f, 677.0f, 67.6f },
    { "loop", 863.7f, 726.0f, 26.0f, 863.7f, 677.0f, 67.6f },
    { "attack", 955.0f, 726.0f, 26.0f, 955.0f, 677.0f, 74.9f },
    { "release", 1033.0f, 726.0f, 26.0f, 1033.0f, 677.0f, 81.0f },
    { "freeze", 1109.7f, 726.0f, 23.0f, 1109.7f, 677.0f, 72.5f },
    { "randomAmount", 86.4f, 854.0f, 26.0f, 86.4f, 805.0f, 64.7f },
    { "humanize", 157.1f, 854.0f, 26.0f, 157.1f, 805.0f, 76.7f },
    { "drift", 225.2f, 854.0f, 26.0f, 225.2f, 805.0f, 59.5f },
    { "stepChance", 284.8f, 854.0f, 26.0f, 284.8f, 805.0f, 59.5f },
    { "seed", 344.3f, 854.0f, 26.0f, 344.3f, 805.0f, 59.5f },
    { "seedLock", 403.9f, 854.0f, 26.0f, 403.9f, 805.0f, 59.5f },
    { "stereoOffset", 479.7f, 854.0f, 26.0f, 479.7f, 805.0f, 64.1f },
    { "stereoSpread", 541.5f, 854.0f, 26.0f, 541.5f, 805.0f, 59.5f },
    { "lfoDepth", 615.1f, 854.0f, 26.0f, 615.1f, 805.0f, 59.5f },
    { "lfoShape", 674.6f, 854.0f, 26.0f, 674.6f, 805.0f, 59.5f },
    { "lfoSync", 734.2f, 854.0f, 26.0f, 734.2f, 805.0f, 59.5f },
    { "lfoRate", 793.7f, 854.0f, 26.0f, 793.7f, 805.0f, 59.5f },
    { "formantLink", 867.3f, 854.0f, 26.0f, 867.3f, 805.0f, 59.5f },
    { "character", 957.5f, 854.0f, 26.0f, 957.5f, 805.0f, 93.0f },
    { "quality", 1038.2f, 854.0f, 26.0f, 1038.2f, 805.0f, 68.4f },
    { "gain", 1116.2f, 854.0f, 26.0f, 1116.2f, 805.0f, 59.5f },
};
// Hauptgeraet; Eintraege mit "shake" zaehlen ab der linken oberen Ecke der Schublade
inline constexpr Sprite sprites[] = {
    { "randomize", 503.0f, 517.0f, 88.0f, 88.0f, 0 },
    { "bypass", 1062.5f, 521.0f, 80.0f, 80.0f, 176 },
    { "sync", 312.0f, 688.0f, 60.0f, 76.0f, 336 },
    { "trigger", 610.0f, 688.0f, 60.0f, 76.0f, 456 },
    { "loop", 833.5f, 688.0f, 60.0f, 76.0f, 576 },
    { "freeze", 1081.5f, 698.0f, 56.0f, 56.0f, 696 },
    { "seedLock", 374.0f, 816.0f, 60.0f, 76.0f, 808 },
    { "lfoSync", 704.0f, 816.0f, 60.0f, 76.0f, 928 },
    { "formantLink", 837.5f, 816.0f, 60.0f, 76.0f, 1048 },
    { "character", 927.5f, 816.0f, 60.0f, 76.0f, 1168 },
    { "led0", 472.0f, 429.0f, 18.0f, 18.0f, 1288 },
    { "led1", 506.0f, 429.0f, 18.0f, 18.0f, 1324 },
    { "led2", 540.0f, 429.0f, 18.0f, 18.0f, 1360 },
    { "led3", 574.0f, 429.0f, 18.0f, 18.0f, 1396 },
    { "led4", 608.0f, 429.0f, 18.0f, 18.0f, 1432 },
    { "led5", 642.0f, 429.0f, 18.0f, 18.0f, 1468 },
    { "led6", 676.0f, 429.0f, 18.0f, 18.0f, 1504 },
    { "led7", 710.0f, 429.0f, 18.0f, 18.0f, 1540 },
    { "shakeRandom", 138.0f, 905.0f, 40.0f, 40.0f, 1576 },
    { "shakeClear", 336.0f, 905.0f, 40.0f, 40.0f, 1656 },
    { "shakeLed0", 282.0f, 116.0f, 16.0f, 16.0f, 1736 },
    { "shakeLed1", 282.0f, 213.5f, 16.0f, 16.0f, 1768 },
    { "shakeLed2", 282.0f, 311.0f, 16.0f, 16.0f, 1800 },
    { "shakeLed3", 282.0f, 409.0f, 16.0f, 16.0f, 1832 },
    { "shakeLed4", 282.0f, 506.5f, 16.0f, 16.0f, 1864 },
    { "shakeLed5", 282.0f, 604.0f, 16.0f, 16.0f, 1896 },
    { "shakeLed6", 282.0f, 701.5f, 16.0f, 16.0f, 1928 },
    { "shakeLed7", 282.0f, 799.5f, 16.0f, 16.0f, 1960 },
    { "modRight", 1099.0f, 897.0f, 82.0f, 72.0f, 1992 },
    { "modLeft", 1099.0f, 897.0f, 82.0f, 72.0f, 2156 },
};
}
