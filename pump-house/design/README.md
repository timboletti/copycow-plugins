# Gerätebilder neu bauen

Quelle des Looks: COPYCOW-Designkit. Nur nötig, wenn sich Regler, Farbe, Titel oder Beschriftung ändern.

    pip install bpy pillow numpy cairosvg cairocffi
    python3 layouts.py                                    # Positionen, Lack und Holz
    python3 render_device.py layout_time.json a f_time_a.png 100 48
    python3 render_device.py layout_time.json b f_time_b.png 100 48
    python3 render_device.py layout_time.json a f_time_holz_a.png 100 48 holz
    python3 render_device.py layout_time.json b f_time_holz_b.png 100 48 holz
    python3 render_device.py layout_time.json a f_time_fell_a.png 100 48 fell
    python3 render_device.py layout_time.json b f_time_fell_b.png 100 48 fell
    python3 bake.py                                       # schreibt pump_*, nach Resources kopieren

- `*_off.jpg`: Gerät mit allem aus, Kippschalter oben, samt Titel, Beschriftung und Plakette
- `*_on.png`: Taster und LEDs an, Schalter unten, sonst durchsichtig
- Fußzeile: SIZE und LOOKS samt Zeichen auf den Tastern sind Teil der Bilder, der gewählte Look ist schon rot. `Heavitas.ttf` muss dafür neben `bake.py` liegen
- Die schwarzen Schilder auf den Platten zeichnet das Plugin selbst (`addSign`), sie sind nicht im Bild
- `band` in `layouts.py`: Bei `b` wird nur der Streifen mit LEDs, Tastern und Schaltern gerechnet
- Positionen und Reglergrößen in `layouts.py` müssen zu `Source/time/DeviceSize.h` und `TimeEditor.cpp` passen. Groß 54, mittel 40, klein 29
- Titel: fertige Pfade (`titel_time.svg`)
- Rechenzeit: knapp 5 Minuten je Bild auf 2 Kernen
