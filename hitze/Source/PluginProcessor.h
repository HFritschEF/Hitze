#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "HeatDSP.h"
#include "Presets.h"

namespace ids {
    static const juce::String bypass { "bypass" }, circuit { "circuit" }, drive { "drive" }, mix { "mix" }, volume { "volume" },
        analog { "analog" }, levelComp { "levelComp" }, filterType { "filterType" }, cutoff { "cutoff" }, resonance { "resonance" },
        freqPan { "freqPan" }, bass { "bass" }, bassFreq { "bassFreq" }, treble { "treble" }, trebleFreq { "trebleFreq" },
        envAttack { "envAttack" }, envRelease { "envRelease" }, envToFilter { "envToFilter" }, envToDrive { "envToDrive" },
        lfoRate { "lfoRate" }, lfoShape { "lfoShape" }, lfoToFilter { "lfoToFilter" }, oversampling { "oversampling" };
}

class HitzeProcessor : public juce::AudioProcessor {
public:
    HitzeProcessor();
    ~HitzeProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Hitze"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return hitze::kNumPresets; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter(ids::bypass); }

    // aktuelle Parameter als Klangparameter (für die Anzeige im Editor)
    hitze::Params currentParams() const;
    static juce::StringArray circuitNames();
    static juce::StringArray filterNames();

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float get(const juce::String& id) const { return apvts.getRawParameterValue(id)->load(); }

    hitze::HeatDSP dsp;
    int currentProgram = 1;
    double bypassGain = 1.0; // 1 = Effekt hörbar
    std::vector<float> scratch;          // zweiter Kanal bei Mono
    std::vector<float> dryDelay[2];      // trockener Weg, um die Latenz verzögert
    std::vector<float> dryTmp[2];
    int dryPos = 0, latency = 100;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HitzeProcessor)
};
