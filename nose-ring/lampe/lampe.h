#pragma once
#include <cstddef>
// Verbindung zwischen Plugin (ohne JUCE) und updatelamp.h (mit JUCE). Alles nur im Oberflaechen-Thread aufrufen.
// Masse in den Einheiten des Fensters, Nullpunkt unten links wie bei NSView.
struct LampRect { float x, y, w, h; };
typedef void* (*LampCreate)(void* nsView, const void* font, size_t fontBytes, const char* version, LampRect badge, LampRect display);
typedef void (*LampLayout)(void* lamp, LampRect badge, LampRect display);
typedef void (*LampDestroy)(void* lamp);
typedef void (*LampMenu)(void* lamp);      // Rechtsklick auf die Plakette: Menue fuers Nachschauen
