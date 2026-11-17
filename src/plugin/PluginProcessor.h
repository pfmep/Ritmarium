#pragma once

#include "core/Sequencer.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <vector>

class RitmarijumProcessor : public juce::AudioProcessor {
public:
    RitmarijumProcessor();
    ~RitmarijumProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override { return true; }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    struct LayerParams {
        std::atomic<float>* on = nullptr;
        std::atomic<float>* hits = nullptr;
        std::atomic<float>* steps = nullptr; // samo poliritmički slojevi
        std::atomic<float>* rot = nullptr;
        std::atomic<float>* note = nullptr;
        std::atomic<float>* vel = nullptr;
        std::atomic<float>* prob = nullptr;
    };

    struct PendingOff {
        int note;
        juce::int64 samplePos; // relativno na početak trenutnog bloka
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    rit::Settings readSettings() const;

    void flushOffsUntil(juce::MidiBuffer& out, juce::int64 untilExclusive, int clampTo);
    void flushAllOffs(juce::MidiBuffer& out);
    void addNote(juce::MidiBuffer& out, int note, int velocity, int sample, int lengthSamples);

    std::atomic<float>* pCycle = nullptr;
    std::atomic<float>* pPulseUnit = nullptr;
    std::atomic<float>* pDumAksak = nullptr;
    std::atomic<float>* pAksakVariant = nullptr;
    std::atomic<float>* pSeed = nullptr;
    std::atomic<float>* pPassThrough = nullptr;
    std::array<LayerParams, rit::NumRoles> layerParams{};

    rit::Sequencer sequencer;
    std::vector<rit::NoteEvent> events;
    std::vector<PendingOff> pendingOffs;
    juce::MidiBuffer outBuffer;

    double sampleRate = 44100.0;
    bool wasPlaying = false;
    double expectedPpq = 0.0;

    static constexpr int kMidiChannel = 1;
    static constexpr double kJumpThresholdQuarters = 0.05;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RitmarijumProcessor)
};
