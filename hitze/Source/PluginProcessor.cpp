#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;

namespace {
juce::String fmtDb(float v, int = 0) { return (v > 0 ? "+" : "") + juce::String(v, 1) + " dB"; }
juce::String fmtPct(float v, int = 0) { return juce::String(juce::roundToInt(v * 100)) + " %"; }
juce::String fmtSgn(float v, int = 0) { return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v * 100)) + " %"; }
juce::String fmtHz(double v) { return v >= 1000 ? juce::String(v / 1000, v >= 10000 ? 0 : 1) + " kHz" : juce::String(juce::roundToInt(v)) + " Hz"; }
juce::String fmtSec(float v) { return v < 1 ? juce::String(juce::roundToInt(v * 1000)) + " ms" : juce::String(v, 2) + " s"; }
// logarithmischer Bereich
juce::NormalisableRange<float> logRange(float lo, float hi) {
    return { lo, hi,
             [](float a, float b, float t) { return a * std::pow(b / a, t); },
             [](float a, float b, float v) { return std::log(v / a) / std::log(b / a); },
             [](float a, float b, float v) { return juce::jlimit(a, b, v); } };
}
juce::AudioParameterFloatAttributes txt(std::function<juce::String(float, int)> f) { return juce::AudioParameterFloatAttributes().withStringFromValueFunction(std::move(f)); }
} // namespace

juce::StringArray HitzeProcessor::circuitNames() { return { "Clean Boost", "Band", juce::String::fromUTF8("R\xc3\xb6hre"), "Mid Drive", "Crunch", "Distortion", "Fuzz", "High Gain" }; }
juce::StringArray HitzeProcessor::filterNames() { return { "Aus", "Tiefpass 4", "Tiefpass 2", "Bandpass", "Hochpass 2", "Hochpass 4", "Kerbe", "Glocke" }; }

juce::AudioProcessorValueTreeState::ParameterLayout HitzeProcessor::createLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto id = [](const juce::String& s) { return juce::ParameterID { s, 1 }; };
    p.push_back(std::make_unique<APB>(id(ids::bypass), "Bypass", false));
    p.push_back(std::make_unique<APC>(id(ids::circuit), "Schaltung", circuitNames(), 1));
    p.push_back(std::make_unique<APF>(id(ids::drive), "Drive", juce::NormalisableRange<float>(0, 1), 0.35f, txt(fmtPct)));
    p.push_back(std::make_unique<APF>(id(ids::mix), "Mix", juce::NormalisableRange<float>(0, 1), 1.0f, txt(fmtPct)));
    p.push_back(std::make_unique<APF>(id(ids::volume), juce::String::fromUTF8("Lautst\xc3\xa4rke"), juce::NormalisableRange<float>(-24, 12), 0.0f, txt([](float v, int) { return fmtDb(v); })));
    p.push_back(std::make_unique<APF>(id(ids::analog), "Analog", juce::NormalisableRange<float>(0, 1), 0.5f, txt(fmtPct)));
    p.push_back(std::make_unique<APB>(id(ids::levelComp), "Pegelausgleich", true));
    p.push_back(std::make_unique<APC>(id(ids::filterType), "Filtertyp", filterNames(), 0));
    p.push_back(std::make_unique<APF>(id(ids::cutoff), "Frequenz", juce::NormalisableRange<float>(0, 1), 0.7f, txt([](float v, int) { return fmtHz(20 * std::pow(1000.0, v)); })));
    p.push_back(std::make_unique<APF>(id(ids::resonance), "Resonanz", juce::NormalisableRange<float>(0, 1), 0.2f, txt(fmtPct)));
    p.push_back(std::make_unique<APF>(id(ids::freqPan), "Frequenz-Pan", juce::NormalisableRange<float>(0, 1), 0.0f, txt([](float v, int) { return v < 0.005f ? juce::String("aus") : juce::String::fromUTF8("\xc2\xb1") + juce::String(v * 1.5f, 1) + " Okt"; })));
    p.push_back(std::make_unique<APF>(id(ids::bass), "Bass", juce::NormalisableRange<float>(-15, 15), 0.0f, txt([](float v, int) { return fmtDb(v); })));
    p.push_back(std::make_unique<APF>(id(ids::bassFreq), "Bass-Frequenz", juce::NormalisableRange<float>(0, 1), 0.35f, txt([](float v, int) { return fmtHz(30 * std::pow(800.0 / 30, v)); })));
    p.push_back(std::make_unique<APF>(id(ids::treble), juce::String::fromUTF8("H\xc3\xb6hen"), juce::NormalisableRange<float>(-15, 15), 0.0f, txt([](float v, int) { return fmtDb(v); })));
    p.push_back(std::make_unique<APF>(id(ids::trebleFreq), juce::String::fromUTF8("H\xc3\xb6hen-Frequenz"), juce::NormalisableRange<float>(0, 1), 0.55f, txt([](float v, int) { return fmtHz(1000 * std::pow(16.0, v)); })));
    p.push_back(std::make_unique<APF>(id(ids::envAttack), "Folger Attack", logRange(0.0005f, 0.2f), 0.01f, txt([](float v, int) { return fmtSec(v); })));
    p.push_back(std::make_unique<APF>(id(ids::envRelease), "Folger Release", logRange(0.02f, 2.0f), 0.25f, txt([](float v, int) { return fmtSec(v); })));
    p.push_back(std::make_unique<APF>(id(ids::envToFilter), juce::String::fromUTF8("Folger \xe2\x86\x92 Filter"), juce::NormalisableRange<float>(-1, 1), 0.0f, txt(fmtSgn)));
    p.push_back(std::make_unique<APF>(id(ids::envToDrive), juce::String::fromUTF8("Folger \xe2\x86\x92 Drive"), juce::NormalisableRange<float>(-1, 1), 0.0f, txt(fmtSgn)));
    p.push_back(std::make_unique<APF>(id(ids::lfoRate), "LFO Tempo", logRange(0.05f, 20.0f), 0.5f, txt([](float v, int) { return juce::String(v, v < 1 ? 2 : 1) + " Hz"; })));
    p.push_back(std::make_unique<APC>(id(ids::lfoShape), "LFO Form", juce::StringArray { "Sinus", "Dreieck", juce::String::fromUTF8("S\xc3\xa4ge"), "Rechteck", "Zufall" }, 0));
    p.push_back(std::make_unique<APF>(id(ids::lfoToFilter), juce::String::fromUTF8("LFO \xe2\x86\x92 Filter"), juce::NormalisableRange<float>(0, 1), 0.0f, txt(fmtPct)));
    p.push_back(std::make_unique<APC>(id(ids::oversampling), juce::String::fromUTF8("\xc3\x9c" "berabtastung"), juce::StringArray { "2x", "4x", "8x" }, 1));
    return { p.begin(), p.end() };
}

HitzeProcessor::HitzeProcessor()
    : AudioProcessor(BusesProperties().withInput("Eingang", juce::AudioChannelSet::stereo(), true).withOutput("Ausgang", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "HITZE", createLayout()) {}

bool HitzeProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

hitze::Params HitzeProcessor::currentParams() const {
    hitze::Params q;
    q.circ = juce::jlimit(0, 7, (int) get(ids::circuit));
    q.drive = get(ids::drive); q.mix = get(ids::mix); q.vol = get(ids::volume); q.analog = get(ids::analog); q.comp = get(ids::levelComp) > 0.5f;
    q.ftype = juce::jlimit(0, 7, (int) get(ids::filterType)); q.cut = get(ids::cutoff); q.res = get(ids::resonance); q.fpan = get(ids::freqPan);
    q.bass = get(ids::bass); q.bassF = get(ids::bassFreq); q.treb = get(ids::treble); q.trebF = get(ids::trebleFreq);
    q.eAtk = get(ids::envAttack); q.eRel = get(ids::envRelease); q.eCut = get(ids::envToFilter); q.eDrv = get(ids::envToDrive);
    q.lRate = get(ids::lfoRate); q.lShape = juce::jlimit(0, 4, (int) get(ids::lfoShape)); q.lCut = get(ids::lfoToFilter);
    return q;
}

static int osFactor(float choice) { const int c = (int) choice; return c <= 0 ? 2 : c == 1 ? 4 : 8; }

void HitzeProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    const int os = osFactor(get(ids::oversampling));
    dsp.prepare(sampleRate, os);
    latency = hitze::HeatDSP::latencyFor(os);
    setLatencySamples(latency);
    const auto n = (size_t) juce::jmax(64, samplesPerBlock);
    scratch.assign(n, 0.0f);
    for (int c = 0; c < 2; ++c) { dryDelay[c].assign(256, 0.0f); dryTmp[c].assign(n, 0.0f); }
    dryPos = 0;
    bypassGain = get(ids::bypass) > 0.5f ? 0.0 : 1.0;
}

void HitzeProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin(2, buffer.getNumChannels());
    const int total = buffer.getNumSamples();
    if (numCh == 0 || total == 0) return;

    dsp.p = currentParams();
    const int os = osFactor(get(ids::oversampling));
    if (os != dsp.getOversampling()) { dsp.setOversampling(os); latency = hitze::HeatDSP::latencyFor(os); setLatencySamples(latency); }

    const double target = get(ids::bypass) > 0.5f ? 0.0 : 1.0;
    const double step = 1.0 / (0.012 * getSampleRate());
    const int chunkMax = (int) scratch.size();

    for (int start = 0; start < total; start += chunkMax) {
        const int n = juce::jmin(chunkMax, total - start);
        float* L = buffer.getWritePointer(0, start);
        float* R = numCh > 1 ? buffer.getWritePointer(1, start) : scratch.data();
        if (numCh == 1) std::copy(L, L + n, R);

        // trockenen Weg um die Latenz verzögern, damit Bypass und Mix zeitgleich bleiben
        for (int c = 0; c < 2; ++c) {
            const float* src = c ? R : L; auto& dl = dryDelay[c]; auto& out = dryTmp[c];
            int pos = dryPos;
            for (int i = 0; i < n; ++i) {
                dl[(size_t) pos] = src[i];
                out[(size_t) i] = dl[(size_t) ((pos - latency + 256) & 255)];
                pos = (pos + 1) & 255;
            }
        }
        dryPos = (dryPos + n) & 255;

        if (bypassGain <= 0.0 && target <= 0.0) {
            std::copy(dryTmp[0].begin(), dryTmp[0].begin() + n, L);
            if (numCh > 1) std::copy(dryTmp[1].begin(), dryTmp[1].begin() + n, R);
            continue;
        }
        dsp.process(L, R, n);
        if (bypassGain < 1.0 || target < 1.0) {
            for (int i = 0; i < n; ++i) {
                const float g = (float) bypassGain;
                L[i] = g * L[i] + (1 - g) * dryTmp[0][(size_t) i];
                R[i] = g * R[i] + (1 - g) * dryTmp[1][(size_t) i];
                bypassGain = juce::jlimit(0.0, 1.0, bypassGain + (target > 0.5 ? step : -step));
            }
        }
    }
    for (int c = numCh; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, total);
}

void HitzeProcessor::setCurrentProgram(int index) {
    if (index < 0 || index >= 10) return;
    currentProgram = index;
    const auto q = hitze::presetParams(index);
    auto set = [this](const juce::String& id, float v) {
        if (auto* prm = apvts.getParameter(id)) prm->setValueNotifyingHost(prm->convertTo0to1(v));
    };
    set(ids::circuit, (float) q.circ); set(ids::drive, (float) q.drive); set(ids::mix, (float) q.mix); set(ids::volume, (float) q.vol);
    set(ids::analog, (float) q.analog); set(ids::levelComp, q.comp ? 1.0f : 0.0f);
    set(ids::filterType, (float) q.ftype); set(ids::cutoff, (float) q.cut); set(ids::resonance, (float) q.res); set(ids::freqPan, (float) q.fpan);
    set(ids::bass, (float) q.bass); set(ids::bassFreq, (float) q.bassF); set(ids::treble, (float) q.treb); set(ids::trebleFreq, (float) q.trebF);
    set(ids::envAttack, (float) q.eAtk); set(ids::envRelease, (float) q.eRel); set(ids::envToFilter, (float) q.eCut); set(ids::envToDrive, (float) q.eDrv);
    set(ids::lfoRate, (float) q.lRate); set(ids::lfoShape, (float) q.lShape); set(ids::lfoToFilter, (float) q.lCut);
}

const juce::String HitzeProcessor::getProgramName(int index) {
    static const char* names[10] = { "Sanfter Glanz", "Bandw\xc3\xa4rme", "R\xc3\xb6hrenglanz", "Mid-Drive-Kante", "Crunch-Bus", "Zerrbrett", "Fuzz-Gitter", "High-Gain-Wand", "Atmendes Filter", "Wandernder Bandpass" };
    return (index >= 0 && index < 10) ? juce::String::fromUTF8(names[index]) : juce::String();
}

void HitzeProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    state.setProperty("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, destData);
}

void HitzeProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType())) {
            auto vt = juce::ValueTree::fromXml(*xml);
            currentProgram = vt.getProperty("program", 1);
            apvts.replaceState(vt);
        }
}

juce::AudioProcessorEditor* HitzeProcessor::createEditor() { return new HitzeEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HitzeProcessor(); }
