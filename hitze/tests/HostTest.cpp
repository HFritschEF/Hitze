// Lädt die gebaute Hitze.vst3 wie ein DAW-Host und prüft Klang, Latenz, Bypass, Mono, Presets, Zustand und Oberfläche.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/HeatDSP.h"
using namespace juce;

static int fails = 0;
static void check(bool ok, const String& what) { std::printf("%s %s\n", ok ? "OK  " : "FEHL", what.toRawUTF8()); if (!ok) ++fails; }

static void setParam(AudioPluginInstance& p, const String& id, float plain) {
    for (auto* prm : p.getParameters())
        if (prm->getName(100) == id) { prm->setValue(plain); return; }
    std::printf("Parameter %s nicht gefunden\n", id.toRawUTF8()); ++fails; for (auto* q : p.getParameters()) std::printf("  vorhanden: %s\n", q->getName(100).toRawUTF8());
}
static float getParamNorm(AudioPluginInstance& p, const String& id) {
    for (auto* prm : p.getParameters()) if (prm->getName(100) == id) return prm->getValue();
    return -1;
}

int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI init;
    const String path = argc > 1 ? String(argv[1]) : String("build/Hitze_artefacts/Release/VST3/Hitze.vst3");
    AudioPluginFormatManager fm; fm.addFormat(new VST3PluginFormat());
    OwnedArray<PluginDescription> found; VST3PluginFormat vst3;
    vst3.findAllTypesForFile(found, File::getCurrentWorkingDirectory().getChildFile(path).getFullPathName());
    check(found.size() == 1, "VST3 gefunden: " + (found.isEmpty() ? String("-") : found[0]->name + " / " + found[0]->manufacturerName));
    if (found.isEmpty()) return 1;
    String err;
    const double sr = 48000; const int bs = 256;
    auto inst = fm.createPluginInstance(*found[0], sr, bs, err);
    check(inst != nullptr, "Plugin instanziert " + err);
    if (!inst) return 1;
    inst->setPlayConfigDetails(2, 2, sr, bs);
    inst->prepareToPlay(sr, bs);
    check(inst->getLatencySamples() == 100, "Latenz bei 4x = 100, gemeldet: " + String(inst->getLatencySamples()));
    check(inst->getNumPrograms() == 10, "10 Presets, Name 2: " + inst->getProgramName(1));

    // Klangvergleich mit der Referenz-DSP (Grundeinstellung: Band, Drive 0,35)
    const int N = 24000;
    AudioBuffer<float> buf(2, N);
    std::vector<double> rl(N), rr(N);
    for (int i = 0; i < N; ++i) { const double t = i / sr; rl[i] = 0.3 * std::sin(2 * hitze::kPi * 110 * t) + 0.15 * std::sin(2 * hitze::kPi * 1234.5 * t); rr[i] = 0.25 * std::sin(2 * hitze::kPi * 220.3 * t); buf.setSample(0, i, (float) rl[i]); buf.setSample(1, i, (float) rr[i]); }
    MidiBuffer midi;
    for (int s = 0; s < N; s += bs) { AudioBuffer<float> sub(buf.getArrayOfWritePointers(), 2, s, jmin(bs, N - s)); inst->processBlock(sub, midi); }
    hitze::HeatDSP ref; ref.prepare(sr, 4); ref.p = hitze::Params();
    std::vector<float> fl(N), fr(N); for (int i = 0; i < N; ++i) { fl[i] = (float) rl[i]; fr[i] = (float) rr[i]; }
    for (int s = 0; s < N; s += bs) ref.process(fl.data() + s, fr.data() + s, jmin(bs, N - s));
    double md = 0, pk = 0; for (int i = 0; i < N; ++i) { md = jmax(md, (double) std::abs(buf.getSample(0, i) - fl[i])); pk = jmax(pk, (double) std::abs(fl[i])); }
    check(md / pk < 1e-5, "Klang identisch mit Referenz (Abweichung " + String(20 * std::log10(md / pk + 1e-30), 0) + " dB)");
    bool finite = true; for (int i = 0; i < N; ++i) if (!std::isfinite(buf.getSample(0, i))) finite = false;
    check(finite, "keine ungültigen Werte");

    // Bypass: trockenes Signal kommt latenzrichtig durch
    setParam(*inst, "Bypass", 1.0f);
    AudioBuffer<float> b2(2, N); b2.clear();
    for (int i = 0; i < N; ++i) { b2.setSample(0, i, (float) rl[i]); b2.setSample(1, i, (float) rr[i]); }
    for (int s = 0; s < N; s += bs) { AudioBuffer<float> sub(b2.getArrayOfWritePointers(), 2, s, jmin(bs, N - s)); inst->processBlock(sub, midi); }
    double bd = 0; for (int i = 4800; i < N; ++i) bd = jmax(bd, (double) std::abs(b2.getSample(0, i) - (float) rl[i - 100]));
    check(bd < 1e-6, "Bypass gibt das Original um 100 Abtastwerte verzögert aus (Abweichung " + String(bd, 8) + ")");
    setParam(*inst, "Bypass", 0.0f);

    // Presets und Zustand
    inst->setCurrentProgram(6);
    const float circNorm = getParamNorm(*inst, "Schaltung");
    check(std::abs(circNorm - 6.0f / 7.0f) < 1e-3, "Preset 7 (Fuzz-Gitter) setzt Schaltung Fuzz");
    MemoryBlock state; inst->getStateInformation(state);
    inst->setCurrentProgram(0);
    inst->setStateInformation(state.getData(), (int) state.getSize());
    check(std::abs(getParamNorm(*inst, "Schaltung") - circNorm) < 1e-3, "Zustand speichern und laden");

    // Überabtastung 8x → Latenz 102
    setParam(*inst, String::fromUTF8("\xc3\x9c" "berabtastung"), 1.0f);
    for (int s = 0; s < 4 * bs; s += bs) { AudioBuffer<float> sub(buf.getArrayOfWritePointers(), 2, 0, bs); inst->processBlock(sub, midi); }
    check(inst->getLatencySamples() == 102, "Latenz bei 8x = 102, gemeldet: " + String(inst->getLatencySamples()));

    // Mono
    inst->releaseResources();
    auto layout = inst->getBusesLayout(); layout.inputBuses.getReference(0) = AudioChannelSet::mono(); layout.outputBuses.getReference(0) = AudioChannelSet::mono();
    const bool monoOk = inst->setBusesLayout(layout);
    check(monoOk, "Mono-Spur wird unterstützt");
    if (monoOk) { inst->prepareToPlay(sr, bs); AudioBuffer<float> m(1, bs); for (int i = 0; i < bs; ++i) m.setSample(0, i, 0.3f * std::sin(i * 0.05f)); inst->processBlock(m, midi); bool ok = true; for (int i = 0; i < bs; ++i) if (!std::isfinite(m.getSample(0, i))) ok = false; check(ok, "Mono verarbeitet"); }

    // Rechenzeit: 10 s Stereo bei 4x, Schaltung High Gain mit Filter
    inst->releaseResources(); layout.inputBuses.getReference(0) = AudioChannelSet::stereo(); layout.outputBuses.getReference(0) = AudioChannelSet::stereo(); inst->setBusesLayout(layout);
    inst->prepareToPlay(sr, bs); setParam(*inst, String::fromUTF8("\xc3\x9c" "berabtastung"), 0.5f); setParam(*inst, "Schaltung", 1.0f); setParam(*inst, "Filtertyp", 2.0f / 7.0f);
    const auto t0 = Time::getMillisecondCounterHiRes();
    for (int s = 0; s < (int) sr * 10; s += bs) { AudioBuffer<float> sub(buf.getArrayOfWritePointers(), 2, 0, bs); inst->processBlock(sub, midi); }
    const double ms = Time::getMillisecondCounterHiRes() - t0;
    std::printf("INFO Rechenzeit 4x High Gain + Filter: %.1f %% eines Kerns\n", ms / 10000.0 * 100.0);

    // Oberfläche als Bild
    if (argc > 2) {
        std::unique_ptr<AudioProcessorEditor> ed(inst->createEditorIfNeeded());
        check(ed != nullptr, "Oberfläche erzeugt (" + String(ed ? ed->getWidth() : 0) + "x" + String(ed ? ed->getHeight() : 0) + ")");
        if (ed) {
            
            auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
            File outFile { String(argv[2]) }; outFile.deleteFile(); FileOutputStream os { outFile }; PNGImageFormat().writeImageToStream(img, os);
            std::printf("INFO Bild gespeichert: %s\n", argv[2]);
        }
    }
    inst = nullptr;
    std::printf(fails ? "\n%d Prüfung(en) fehlgeschlagen\n" : "\nAlle Prüfungen bestanden\n", fails);
    return fails ? 1 : 0;
}
