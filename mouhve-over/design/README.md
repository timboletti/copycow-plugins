# Gerätebilder neu bauen

Quelle des Looks: COPYCOW-Designkit. Nur nötig, wenn sich Regler, Farbe, Titel oder Beschriftung ändern.

    pip install bpy pillow numpy cairosvg cairocffi
    python3 layouts.py                                    # Positionen, Lack und Holz
    python3 render_device.py layout_space.json a f_space_a.png 100 48
    python3 render_device.py layout_space.json b f_space_b.png 100 48
    python3 render_device.py layout_space.json a f_space_holz_a.png 100 48 holz
    python3 render_device.py layout_space.json b f_space_holz_b.png 100 48 holz
    python3 render_device.py layout_space.json a f_space_fell_a.png 100 48 fell
    python3 render_device.py layout_space.json b f_space_fell_b.png 100 48 fell
    python3 bake.py                                       # schreibt moove_*, nach Resources kopieren

- `*_off.jpg`: Gerät mit allem aus, Kippschalter oben, samt Titel, Beschriftung und Plakette
- `*_on.png`: Taster an, Schalter unten, sonst durchsichtig
- Fußzeile: SIZE und LOOKS samt Zeichen auf den Tastern sind Teil der Bilder, der gewählte Look ist schon rot. `Heavitas.ttf` muss dafür neben `bake.py` liegen
- `band` in `layouts.py`: Bei `b` wird nur der Streifen mit Tastern und Schaltern gerechnet
- Positionen und Reglergrößen in `layouts.py` müssen zu den Editoren in `Source/` passen. Groß 54, mittel 40, klein 29
- Die schwarzen Schilder auf den Platten zeichnet das Plugin selbst (`addSign`), sie sind nicht im Bild
- Titel: fertige Pfade (`titel_space.svg`)
- Rechenzeit: knapp 5 Minuten je Bild auf 2 Kernen
