// Werks-Presets (erzeugt aus gen/presets.py). Nicht genannte Werte = Grundeinstellung.
#pragma once
#include "HeatDSP.h"

namespace hitze {

struct PresetDef { int cat; const char* name; void (*set)(Params&); };
static constexpr const char* kPresetCategories[] = { "Allround", "Vocals", "Drums", "Bass", "Mix", "Mastering" };
static constexpr int kNumPresetCategories = 6;

inline const PresetDef kPresets[] = {
    { 0, "Sanfter Glanz", [](Params& q) { q.circ = 0; q.drive = 0.35; q.treb = 2.5; } },
    { 0, "Bandw\xc3\xa4rme", [](Params& q) { q.circ = 1; q.drive = 0.45; q.bass = 1.5; } },
    { 0, "R\xc3\xb6hrenglanz", [](Params& q) { q.circ = 2; q.drive = 0.5; q.treb = 2; } },
    { 0, "Mid-Drive-Kante", [](Params& q) { q.circ = 3; q.drive = 0.55; } },
    { 0, "Crunch-Bus", [](Params& q) { q.circ = 4; q.drive = 0.5; q.mix = 0.7; } },
    { 0, "Zerrbrett", [](Params& q) { q.circ = 5; q.drive = 0.7; q.ftype = 2; q.cut = 0.72; q.res = 0.2; } },
    { 0, "Fuzz-Gitter", [](Params& q) { q.circ = 6; q.drive = 0.6; q.ftype = 2; q.cut = 0.65; } },
    { 0, "High-Gain-Wand", [](Params& q) { q.circ = 7; q.drive = 0.5; q.bass = -3; q.treb = 2; } },
    { 0, "Atmendes Filter", [](Params& q) { q.circ = 2; q.drive = 0.4; q.ftype = 2; q.cut = 0.5; q.res = 0.5; q.eCut = 0.6; q.eRel = 0.2; } },
    { 0, "Wandernder Bandpass", [](Params& q) { q.circ = 4; q.drive = 0.45; q.ftype = 3; q.cut = 0.55; q.res = 0.55; q.lRate = 0.25; q.lCut = 0.6; q.fpan = 0.4; } },
    { 1, "Stimmglanz", [](Params& q) { q.circ = 2; q.drive = 0.3; q.treb = 3; q.trebF = 0.8; q.bass = -1.5; q.bassF = 0.3; q.mix = 0.8; } },
    { 1, "Nahbesprechung", [](Params& q) { q.circ = 1; q.drive = 0.35; q.bass = 2; q.bassF = 0.4; q.treb = -1; q.trebF = 0.75; q.vol = -1.5; } },
    { 1, "Rap-Pr\xc3\xa4senz", [](Params& q) { q.circ = 4; q.drive = 0.35; q.mix = 0.5; q.treb = 2; q.trebF = 0.6; } },
    { 1, "Fl\xc3\xbcsterluft", [](Params& q) { q.circ = 0; q.drive = 0.3; q.treb = 4; q.trebF = 0.9; q.ftype = 4; q.cut = 0.25; q.res = 0.1; q.vol = 3.5; } },
    { 1, "Parallel-Biss", [](Params& q) { q.circ = 5; q.drive = 0.55; q.mix = 0.25; q.ftype = 4; q.cut = 0.38; q.res = 0.15; q.vol = -1.5; } },
    { 1, "Atmende Stimme", [](Params& q) { q.circ = 2; q.drive = 0.4; q.eDrv = 0.5; q.eAtk = 0.005; q.eRel = 0.15; q.mix = 0.7; q.vol = -2; } },
    { 1, "Telefon", [](Params& q) { q.circ = 3; q.drive = 0.45; q.ftype = 3; q.cut = 0.63; q.res = 0.2; q.vol = 4.5; } },
    { 1, "Megafon", [](Params& q) { q.circ = 5; q.drive = 0.6; q.ftype = 3; q.cut = 0.66; q.res = 0.45; q.vol = 6; } },
    { 1, "Lo-Fi-Stimme", [](Params& q) { q.circ = 6; q.drive = 0.35; q.mix = 0.5; q.ftype = 2; q.cut = 0.72; q.res = 0.2; q.bass = -4; q.bassF = 0.5; q.analog = 0.8; q.vol = -1.5; } },
    { 1, "Schrei", [](Params& q) { q.circ = 7; q.drive = 0.45; q.mix = 0.6; q.treb = 1.5; q.trebF = 0.6; q.ftype = 4; q.cut = 0.3; q.res = 0.1; q.vol = -3.5; } },
    { 2, "Bus-Kleber", [](Params& q) { q.circ = 1; q.drive = 0.4; q.mix = 0.7; q.bass = 1; q.bassF = 0.3; q.treb = 1.5; q.trebF = 0.75; q.vol = -2.5; } },
    { 2, "Knallige Snare", [](Params& q) { q.circ = 4; q.drive = 0.5; q.eDrv = 0.4; q.eAtk = 0.001; q.eRel = 0.08; q.treb = 2; q.trebF = 0.6; q.vol = -2; } },
    { 2, "Kick-Druck", [](Params& q) { q.circ = 2; q.drive = 0.45; q.bass = 3; q.bassF = 0.25; q.mix = 0.8; q.vol = -1; } },
    { 2, "Raum zerdr\xc3\xbc""cken", [](Params& q) { q.circ = 5; q.drive = 0.65; q.mix = 0.35; q.ftype = 4; q.cut = 0.3; q.res = 0.1; q.vol = -3.5; } },
    { 2, "Breakbeat-Staub", [](Params& q) { q.circ = 6; q.drive = 0.4; q.ftype = 2; q.cut = 0.76; q.res = 0.15; q.bass = 2; q.bassF = 0.3; q.mix = 0.6; q.analog = 0.8; q.vol = -3.5; } },
    { 2, "Becken z\xc3\xa4hmen", [](Params& q) { q.circ = 1; q.drive = 0.5; q.treb = -3; q.trebF = 0.7; q.vol = -1.5; } },
    { 2, "Hihat-Funkeln", [](Params& q) { q.circ = 0; q.drive = 0.4; q.treb = 3; q.trebF = 0.85; } },
    { 2, "Pumpender Filter", [](Params& q) { q.circ = 4; q.drive = 0.4; q.ftype = 1; q.cut = 0.6; q.res = 0.35; q.eCut = 0.7; q.eAtk = 0.002; q.eRel = 0.2; q.vol = 1; } },
    { 2, "Industrie", [](Params& q) { q.circ = 7; q.drive = 0.6; q.ftype = 7; q.cut = 0.55; q.res = 0.5; q.mix = 0.7; q.vol = -10; } },
    { 2, "Parallel-Zerst\xc3\xb6rung", [](Params& q) { q.circ = 6; q.drive = 0.7; q.mix = 0.3; q.bass = -2; q.bassF = 0.4; q.vol = -4.5; } },
    { 3, "R\xc3\xb6hrenbass", [](Params& q) { q.circ = 2; q.drive = 0.45; q.ftype = 2; q.cut = 0.82; q.res = 0.1; q.vol = 1; } },
    { 3, "Bandbass", [](Params& q) { q.circ = 1; q.drive = 0.55; q.bass = 1.5; q.bassF = 0.2; q.vol = -2; } },
    { 3, "Knurren", [](Params& q) { q.circ = 3; q.drive = 0.6; q.ftype = 7; q.cut = 0.5; q.res = 0.4; q.mix = 0.8; q.vol = -5; } },
    { 3, "Synthbass-Fuzz", [](Params& q) { q.circ = 6; q.drive = 0.55; q.mix = 0.5; q.ftype = 2; q.cut = 0.75; q.res = 0.1; q.vol = -4.5; } },
    { 3, "Sauberer Sub, dreckige Mitten", [](Params& q) { q.circ = 5; q.drive = 0.6; q.mix = 0.35; q.ftype = 4; q.cut = 0.38; q.res = 0.15; q.vol = -2; } },
    { 3, "Fingerbass-Glanz", [](Params& q) { q.circ = 0; q.drive = 0.3; q.treb = 2; q.trebF = 0.45; q.bass = 1; q.bassF = 0.25; } },
    { 3, "Acid-Biss", [](Params& q) { q.circ = 4; q.drive = 0.55; q.ftype = 2; q.cut = 0.55; q.res = 0.65; q.eCut = 0.6; q.eAtk = 0.002; q.eRel = 0.15; } },
    { 3, "Reese-Wand", [](Params& q) { q.circ = 7; q.drive = 0.4; q.ftype = 1; q.cut = 0.7; q.res = 0.2; q.lRate = 0.3; q.lCut = 0.25; q.mix = 0.7; } },
    { 3, "Dub-Druck", [](Params& q) { q.circ = 1; q.drive = 0.45; q.ftype = 1; q.cut = 0.62; q.res = 0.25; q.bass = 3; q.bassF = 0.3; q.vol = -1; } },
    { 3, "Mittenbass", [](Params& q) { q.circ = 3; q.drive = 0.5; q.bass = -2; q.bassF = 0.3; q.treb = 1.5; q.trebF = 0.3; } },
    { 4, "Mischpult-Summe", [](Params& q) { q.circ = 1; q.drive = 0.3; q.mix = 0.6; q.analog = 0.6; q.vol = -1.5; } },
    { 4, "R\xc3\xb6hren-Kleber", [](Params& q) { q.circ = 2; q.drive = 0.3; q.mix = 0.5; } },
    { 4, "Gruppen-Glanz", [](Params& q) { q.circ = 0; q.drive = 0.25; q.treb = 2; q.trebF = 0.8; q.bass = 0.5; } },
    { 4, "Synth-Biss", [](Params& q) { q.circ = 4; q.drive = 0.35; q.mix = 0.4; } },
    { 4, "Gitarren-Kante", [](Params& q) { q.circ = 3; q.drive = 0.4; q.ftype = 4; q.cut = 0.3; q.res = 0.1; q.treb = 1; q.trebF = 0.5; q.vol = 3.5; } },
    { 4, "Mitten aufr\xc3\xa4umen", [](Params& q) { q.circ = 1; q.drive = 0.3; q.ftype = 6; q.cut = 0.5; q.res = 0.3; } },
    { 4, "W\xc3\xa4rmer", [](Params& q) { q.circ = 2; q.drive = 0.35; q.treb = -2; q.trebF = 0.6; q.bass = 1.5; q.bassF = 0.35; } },
    { 4, "Stereo-Bewegung", [](Params& q) { q.circ = 2; q.drive = 0.3; q.ftype = 2; q.cut = 0.85; q.res = 0.1; q.fpan = 0.3; q.lRate = 0.15; q.lCut = 0.15; q.vol = 1.5; } },
    { 4, "Effekt-Dreck", [](Params& q) { q.circ = 6; q.drive = 0.5; q.ftype = 3; q.cut = 0.6; q.res = 0.3; q.vol = 4; } },
    { 4, "Analog-Konsole", [](Params& q) { q.circ = 0; q.drive = 0.2; q.analog = 0.8; q.bass = 0.5; q.treb = 0.5; } },
    { 5, "Sanfte S\xc3\xa4ttigung", [](Params& q) { q.circ = 1; q.drive = 0.2; q.mix = 0.5; q.analog = 0.2; q.vol = -0.5; } },
    { 5, "R\xc3\xb6hrenglanz Master", [](Params& q) { q.circ = 2; q.drive = 0.18; q.treb = 1; q.trebF = 0.85; q.mix = 0.6; q.analog = 0.2; } },
    { 5, "Bandmaschine Master", [](Params& q) { q.circ = 1; q.drive = 0.3; q.mix = 0.4; q.bass = 0.8; q.bassF = 0.2; q.treb = -0.5; q.trebF = 0.9; q.analog = 0.25; q.vol = -1.5; } },
    { 5, "Luftband", [](Params& q) { q.circ = 0; q.drive = 0.12; q.treb = 1.5; q.trebF = 0.95; q.analog = 0.1; } },
    { 5, "Sanft lauter", [](Params& q) { q.circ = 4; q.drive = 0.25; q.mix = 0.25; q.analog = 0.15; q.vol = 0.5; } },
    { 5, "Tiefen straffen", [](Params& q) { q.circ = 2; q.drive = 0.2; q.bass = 1; q.bassF = 0.15; q.mix = 0.5; q.analog = 0.15; } },
    { 5, "W\xc3\xa4rmerer Master", [](Params& q) { q.circ = 1; q.drive = 0.25; q.treb = -1; q.trebF = 0.75; q.mix = 0.6; q.analog = 0.2; q.vol = -1; } },
    { 5, "Vintage-Master", [](Params& q) { q.circ = 1; q.drive = 0.35; q.analog = 0.5; q.treb = -1.5; q.trebF = 0.9; q.bass = 1; q.bassF = 0.25; q.vol = -0.5; } },
    { 5, "Laut und dicht", [](Params& q) { q.circ = 3; q.drive = 0.2; q.mix = 0.3; q.analog = 0.15; } },
    { 5, "Transparent", [](Params& q) { q.circ = 0; q.drive = 0.15; q.mix = 0.4; q.analog = 0.05; q.vol = -0.5; } },
};
static constexpr int kNumPresets = (int) (sizeof(kPresets) / sizeof(kPresets[0]));

inline Params presetParams(int i) {
    Params q;
    if (i >= 0 && i < kNumPresets) kPresets[i].set(q);
    return q;
}

} // namespace hitze
