# PUMP-HOUSE: DSP-Architektur

Lautstärke = (1 - Amount x (1 - Kurve)) hoch (1 + 2 x Amount). Bis 0.5 galt der einfache lineare Wert, das klang auf echten Spuren zu schwach. Die Kurve wird über die Songposition ausgelesen, nicht über das Signal. Darum gibt es keine Latenz.

| Thema | Wahl | Grund |
|---|---|---|
| Zeitbasis | Songposition des Hosts, in jedem Block neu gelesen | Kein Wegdriften, Loops und Sprünge stimmen, Einstieg mitten im Song klingt wie durchgespielt |
| Stopp, stehende oder fehlende Songposition | Eigener Zähler im Host-Tempo übernimmt | Sync ist immer hörbar und sichtbar. Beim Start springt der Takt sofort auf die Songposition |
| Freier Modus | Eigener Zähler, beginnt bei jedem Start vorn | Jeder Export klingt gleich |
| Glättung | Zwei Tiefpässe hintereinander, Verzögerung wird vorgezogen | Kanten klicken nicht, und ihre Mitte sitzt trotzdem genau auf dem Raster |
| Frequenzbereich | Linkwitz-Riley-Weichen, 24 dB/Oktave | Steile Trennung ohne Buckel. Solange ein Cut aktiv ist, dreht sich die Phase im Bereich der Trennfrequenz leicht. Sind beide offen, liegt kein Filter im Signal |
| Kurve | Bis 32 Punkte mit krümmbaren Strecken, als Tabelle mit 2048 atomaren Werten | Die Oberfläche kann während der Wiedergabe zeichnen, ohne den Audio-Thread zu blockieren |
| Skew | Verbiegt die Zeitachse | Wirkt auf jede Form, auch auf gezeichnete |
