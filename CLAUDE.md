# COPYCOW Plugins

Vor jeder Arbeit `README.md` lesen, vor allem "Jede neue Version, immer alle Schritte".

- Vor jedem Update in `OFFEN.md` nachsehen, welche neuen Regeln diesem Plugin noch fehlen. Mit erledigen, dann dort austragen.
- **Immer VST3 und AU zusammen bauen**, bei jeder Version und bei jedem neuen Plugin, ohne dass Tim extra danach fragt. Ohne AU ist eine Version nicht fertig.
- Nie bei GitHub kompilieren und keinen Bau-Workflow anlegen. Gebaut wird nur auf Tims Mac.
- Eine Version ist erst fertig, wenn Changelog, `main`, Google Drive, Release und Homepage dieselbe Nummer haben.
- Am Ende `python3 werkzeug/abgleich.py pruefen` und den letzten Lauf von Actions > Abgleich ansehen.
- Das Projekt nie auf Tims Mac entpacken oder klonen (335 MB, dort sind fuer alle Chats zusammen nur 10 GB). Siehe README "Regel fuer Tims Mac".
