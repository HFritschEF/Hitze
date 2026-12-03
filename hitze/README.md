# Hitze – Sättiger als Plugin

Die Hitze aus dem Kontakte-Synth als Audio-Plugin für Ableton Live und andere DAWs:
acht analoge Schaltungen (Clean Boost, Band, Röhre, Mid Drive, Crunch, Distortion, Fuzz, High Gain),
Multimode-Filter mit 7 Typen, 2-Band-EQ, Hüllkurvenfolger, LFO, Frequenz-Pan, Analog-Charakter,
Pegelausgleich, 2×/4×/8× Überabtastung und 10 Presets. Angelehnt an Elektrons Analog Heat.

Formate: **VST3** (macOS, Windows, Linux), **AU** (macOS) und ein **Standalone**-Programm.
Der Klang ist Abtastwert für Abtastwert derselbe wie im Browser.

## Fertige Plugins bekommen, ohne selbst zu kompilieren (empfohlen)

GitHub baut das Plugin für dich in der Cloud:

1. Kostenloses Konto auf github.com anlegen (falls noch nicht vorhanden).
2. Neues Repository anlegen („New repository“, Name z. B. `hitze`, privat ist in Ordnung).
3. Den Inhalt dieses Ordners hochladen: „uploading an existing file“ → alle Dateien und Ordner hineinziehen,
   **auch den versteckten Ordner `.github`**. Am einfachsten geht das mit GitHub Desktop oder per Terminal:
   ```
   cd hitze
   git init && git add . && git commit -m "Hitze"
   git branch -M main
   git remote add origin https://github.com/DEINNAME/hitze.git
   git push -u origin main
   ```
4. Auf GitHub: Reiter **Actions** → „Hitze bauen“ → **Run workflow**. Nach etwa 10 Minuten liegen unten unter
   **Artifacts** die ZIP-Dateien `Hitze-macOS` und `Hitze-Windows`.

## Installieren

**macOS** (Apple Silicon und Intel):
- `Hitze.vst3` nach `~/Library/Audio/Plug-Ins/VST3/`
- `Hitze.component` nach `~/Library/Audio/Plug-Ins/Components/`
- Weil das Plugin nicht bei Apple notarisiert ist, einmal im Terminal die Quarantäne entfernen:
  ```
  xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Hitze.vst3 ~/Library/Audio/Plug-Ins/Components/Hitze.component
  ```

**Windows**:
- `Hitze.vst3` nach `C:\Program Files\Common Files\VST3\`

**Ableton Live**: Einstellungen → Plug-Ins → „Plug-In-Quellen“: VST3 (und auf dem Mac Audio Units) einschalten,
dann „Neu scannen“. Hitze erscheint unter Kontakte → Hitze.

## Selbst bauen

Voraussetzungen: CMake ab 3.22 und Git, dazu auf dem Mac die Xcode Command Line Tools
(`xcode-select --install`), unter Windows Visual Studio 2022 mit „Desktopentwicklung mit C++“.
JUCE wird beim ersten Konfigurieren automatisch heruntergeladen.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Die Plugins liegen danach unter `build/Hitze_artefacts/Release/`.

## Bedienung

- **Schaltung** wählt die Verzerrerstufe, **Drive** treibt sie an. Mit **Pegelausgleich** ändert Drive nur den Klang, nicht die Lautstärke.
- **Analog**: leicht unterschiedliche Bauteilwerte links/rechts, langsame Drift, etwas Grundrauschen.
- **Filter**: Typ wählen, dann Frequenz, Resonanz und Frequenz-Pan (spreizt die Filterfrequenz zwischen links und rechts).
- **Hüllkurvenfolger** und **LFO** bewegen Filter bzw. Drive mit dem Eingangspegel oder periodisch.
- **2× / 4× / 8×**: Überabtastung. 4× ist ein guter Standard; 8× ist die höchste Qualität und braucht etwa doppelt so viel Rechenleistung.
- Doppelklick auf einen Regler setzt ihn auf den Grundwert zurück.
- Die Latenz (rund 2 ms) wird der DAW gemeldet und ausgeglichen, auch im Bypass.

## Projektaufbau

- `Source/HeatDSP.h` – die Klangberechnung, ohne JUCE, 1:1 aus der Browser-Version
- `Source/HeatTables.h` – Halbbandfilter (Stufe 1: 191 Taps, 136 dB Sperrdämpfung) und Pegelausgleichstabelle
- `Source/PluginProcessor.*` – Parameter, Presets, Bypass mit Latenzausgleich, Mono und Stereo
- `Source/PluginEditor.*` – Oberfläche mit Kennlinie und Obertonanzeige
- `tests/` – Vergleich mit der Browser-Version und ein Testhost (`-DHITZE_BUILD_TESTS=ON`)

## Lizenz

Das Plugin nutzt das JUCE-Framework. Für eigene Nutzung ist das frei; wer das Plugin weitergeben
oder verkaufen will, muss die JUCE-Lizenzbedingungen (AGPLv3 oder JUCE-Lizenz) beachten.
