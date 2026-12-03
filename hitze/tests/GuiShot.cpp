// Zeichnet die Oberfläche direkt (ohne Host) in eine PNG-Datei, für eine Sichtprüfung des Layouts.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
using namespace juce;
int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI init;
    HitzeProcessor p; p.setPlayConfigDetails(2, 2, 48000, 256); p.prepareToPlay(48000, 256);
    if (argc > 2) p.setCurrentProgram(String(argv[2]).getIntValue());
    std::unique_ptr<AudioProcessorEditor> ed(p.createEditor());
    ed->setSize(1000, 640);
    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
    File f { String(argv[1]) }; f.deleteFile(); FileOutputStream os { f }; PNGImageFormat().writeImageToStream(img, os);
    ed = nullptr;
    return 0;
}
