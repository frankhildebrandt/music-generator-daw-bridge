# Music Generator DAW Bridge

Ein VST3-Plug-in, das die laufende Desktop-App [Music Generator](https://github.com/rabbitfiremediacreation/music-generator-desktop) aus der DAW bedient. Es ist das Gegenstück zum [DaVinci-Resolve-Plug-in](https://github.com/rabbitfiremediacreation/music-generator-davinci-resolve-plugin): Die Musik entsteht in der App, das Plug-in liest den Zusammenhang aus der DAW und bringt das Ergebnis zurück.

**Stand:** Version 0.1.0 für macOS auf Apple Silicon. Geprüft mit ARATestHost, dem VST3-Validator und einem nachgebauten Music Generator. **In einer echten DAW wurde es noch nicht ausprobiert.**

## Was es kann

- Song aus Beschreibung und Stil generieren, mit Fortschritt und Abbrechen
- Tempo, Taktart, Tonart und Länge aus der DAW übernehmen, soweit die DAW sie teilt und das aktive Modell sie annimmt
- mit ARA: den fertigen Song anstelle des gewählten Clip-Abschnitts abspielen. Das Original bleibt und ist jederzeit wieder wählbar
- mit und ohne ARA: fertige Songs aus dem Fenster in die Timeline ziehen oder im Finder zeigen
- unter „Was teilt diese DAW?“ auflisten, was die DAW wirklich liefert, zum Kopieren

## Ausprobieren

Das gebaute Plug-in ist nur für den Rechner signiert, auf dem es gebaut wurde.

1. Einen eigenen Ordner für Plug-ins anlegen und `Music Generator Bridge.vst3` hineinlegen.
2. Die DAW auf diesen Ordner zeigen lassen (siehe unten) und neu nach Plug-ins suchen.
3. In Music Generator unter **Einstellungen → MCP** den Dienst für **diesen Rechner** einschalten und die HTTP-Client-Konfiguration kopieren.
4. Im Plug-in auf **Kopierte Verbindung einfügen** klicken.
5. Beschreiben, was entstehen soll, und **Generieren**.

**Ableton Live 13 (Beta):** Unter *Settings → Plug-Ins* die VST3-Quellen einschalten und den eigenen VST3-Ordner angeben. ARA gibt es laut [Release Notes](https://www.ableton.com/en/release-notes/live-13-beta/) nur für Audio-Clips in der Arrangement-Ansicht und wird je Clip zugewiesen. Auf einer Spur funktioniert die Bridge als normaler Effekt.

**Bitwig Studio 6.2 (Beta):** Unter *Settings → Locations* den eigenen Ordner als Plug-in-Ort hinzufügen. ARA wird laut [Release Notes](https://downloads.bitwig.com/6.2%20Beta%201/Release-Notes-6.2-Beta-1.html) je Audio-Clip über den Clip-Typ gewählt. Auf einer Spur funktioniert die Bridge als normaler Effekt.

Die genauen Menünamen der Beta-Versionen sind nicht nachgeprüft.

### Mit ARA

Die Bridge zeigt den in der DAW gewählten Clip. Teilt die DAW ihre Auswahl nicht, wechselt **Nächster Clip** durch die Clips. Ein neuer Song spielt sofort anstelle des gewählten Abschnitts. In der Liste schaltet ein Klick zwischen **Original** und den Songs um. Ist ein Song kürzer als der Abschnitt, folgt Stille. Ist er länger, spielt nur der passende Teil.

### Ohne ARA

Das Audio der Spur läuft unverändert durch. Tempo und Taktart kommen aus dem Transport der DAW, meist erst nach dem ersten Start der Wiedergabe. Ist ein Loop-Bereich aktiv, bestimmt er die Länge, sonst sind es 30 Sekunden. Der Wert unter „Länge in Sekunden“ hat Vorrang.

## Was ARA erlaubt und was nicht

ARA gibt einem Plug-in Zugriff auf das, was die DAW von sich aus teilt. Mehr gibt es nicht. Die Zeilen beziehen sich auf `ARA_API/ARAInterface.h` aus dem ARA SDK 2.3.0.

| | |
| --- | --- |
| Audio der geteilten Clips lesen | ja, Zeilen 1790–1816 |
| Tempo, Taktart, Tonart, Akkorde lesen | ja, jeweils nur, wenn die DAW sie anbietet, Zeilen 1981–2026 |
| Namen von Spuren und Clips, Lage der Clips | ja, Namen sind freiwillig |
| Auswahl der DAW | ja, solange das Fenster offen ist, ein Zeitbereich ist freiwillig, Zeilen 3576–3628 |
| Klang eines vorhandenen Clips ersetzen | ja |
| Wiedergabe starten und stoppen | möglich, von der Bridge nicht genutzt, Zeilen 2179–2194 |
| Clips, Spuren oder Regionen anlegen oder ändern | **nein**. Die Schnittstelle der DAW enthält keinen solchen Aufruf, Zeilen 2217–2262. Deshalb gibt es das Ziehen |
| Das ganze Projekt sehen | **nicht garantiert**. Sichtbar sind nur Objekte, die die DAW in das ARA-Dokument legt |
| MIDI, Mixer, andere Plug-ins, Automation | **nein** |

## Daten und Sicherheit

- Das Plug-in spricht ausschließlich mit der App auf demselben Rechner (`127.0.0.1`, `localhost`, `[::1]`). Andere Adressen lehnt es ab. Es gibt keine Telemetrie.
- Adresse und Zugangsschlüssel liegen in `~/Library/Application Support/MusicGeneratorDAW/connection.json`, nur für den eigenen Benutzer lesbar. Der Schlüssel wird weder angezeigt noch protokolliert noch im DAW-Projekt gespeichert.
- Fertige Songs kopiert das Plug-in nach `~/Musik/Music Generator DAW Bridge` und überschreibt dort nichts. Das DAW-Projekt merkt sich diese Dateien. Fehlt eine, steht sie rot in der Liste, und der Clip spielt das Original.
- Beim Schließen des Projekts läuft ein begonnener Song in Music Generator weiter und liegt danach in dessen Bibliothek.

## Grenzen

- macOS schützt die Daten von Apps voreinander. Fragt die DAW beim ersten Song, ob sie auf Daten von Music Generator zugreifen darf, muss das erlaubt werden. Sonst hilft es, in der App den Bibliotheksort in einen normalen Ordner zu verlegen.
- Audio aus der DAW an die App zu geben (Remix, Spurentrennung) geht noch nicht, weil die App über MCP keine Aufnahmen annimmt.
- Tonarten gehen nur als Dur oder Moll an die App. Andere Skalen zeigt das Plug-in an, sendet sie aber nicht.
- Bei Tempowechseln im Abschnitt gilt das durchschnittliche Tempo.
- Das Plug-in lädt das Audio der ihm zugeordneten Clips in den Arbeitsspeicher, etwa 23 MB je Minute Stereo bei 48 kHz. Bei sehr langen Aufnahmen kann das Öffnen kurz dauern.
- Mit ARA ersetzen nur WAV-Dateien einen Clip. Andere Formate lassen sich ziehen.
- Windows ist im Code vorbereitet, aber weder gebaut noch geprüft. AU, CLAP und Linux gibt es nicht.

## Bauen

Nötig sind Xcode Command Line Tools, CMake ab 3.25 und Ninja.

```sh
tools/fetch-sdks.sh
cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release
ninja -C build -j 6
ctest --test-dir build --output-on-failure
```

Das Plug-in liegt danach in `build/VST3/Release`. Der Build legt nichts in den Plug-in-Ordnern des Systems ab.

`ctest` führt sechs Prüfungen aus: Verbindung und Auftragsablauf gegen einen nachgebauten Music Generator, das Verhalten in einem ARA-Projekt, alle Ansichten als Bild in `build/panel-images`, das fertige Plug-in ohne ARA, den VST3-Validator und ARATestHost. Keine davon öffnet ein Fenster, erzeugt Musik oder spricht mit der echten App.

## Aufbau

| Ordner | Aufgabe |
| --- | --- |
| `src/app` | Verbindung, MCP-Client, Songauftrag, Ablauf im eigenen Thread |
| `src/audio` | WAV lesen, Abtastrate wandeln, Wiedergabe ohne Warten im Audio-Thread |
| `src/ara` | ARA-Dokument, Clips mit ihren Songs, Lesen der Musikdaten |
| `src/panel` | Oberfläche und die beiden Arbeitsweisen mit und ohne ARA |
| `src/vst3` | VST3-Hülle |
| `src/platform` | Ordner, private Dateien und Finder je Betriebssystem |

## Lizenz

[MIT](LICENSE). Fremde Bestandteile stehen in [THIRD_PARTY.md](THIRD_PARTY.md).
