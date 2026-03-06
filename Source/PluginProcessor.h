#pragma once

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

struct FactoryPreset
{
    const char* name;
    float gain, bass, mid, treble, presence, depth, master;
    float gateThreshold, gateRatio, gateAttack, gateRelease;
    float reverbSize, reverbDamping, reverbMix;
    bool gateOn, tight, cabSim, studio, reverbOn;
};

class LostSoulAudioProcessor : public juce::AudioProcessor
{
public:
    LostSoulAudioProcessor();
    ~LostSoulAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    static const std::array<FactoryPreset, 3> factoryPresets;

private:
    int currentProgram = 0;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    double currentSampleRate = 44100.0;

    // ============================================================
    // DSP Components
    // ============================================================

    // Noise Gate
    juce::dsp::NoiseGate<float> noiseGate;

    // Pre-EQ (before distortion, always on)
    // 48 dB/oct low cut @ 220Hz (4 cascaded 12dB/oct biquads, Q 0.264)
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> preHpf1;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> preHpf2;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> preHpf3;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> preHpf4;
    // Bell +2.5dB @ 920Hz, Q 0.1
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> preBell1;
    // Bell -5dB @ 5646Hz, Q 1.0
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> preBell2;

    // Tight filter (extra 12 dB/oct HPF @ 200 Hz)
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> tightFilter;

    // Oversampling (4x for distortion)
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    // 3-band EQ
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> bassFilter;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> midFilter;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> trebleFilter;

    // Presence & Depth
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> presenceFilter;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> depthFilter;

    // Master volume
    juce::dsp::Gain<float> masterGain;

    // Parameter smoothing
    juce::SmoothedValue<float> smoothedGain;
    juce::SmoothedValue<float> smoothedBass;
    juce::SmoothedValue<float> smoothedMid;
    juce::SmoothedValue<float> smoothedTreble;
    juce::SmoothedValue<float> smoothedPresence;
    juce::SmoothedValue<float> smoothedDepth;
    juce::SmoothedValue<float> smoothedMaster;

    // Pre IR convolution (hidden, always on)
    juce::dsp::Convolution preIR;

    // Post IR convolution (cab sim, toggleable)
    juce::dsp::Convolution postIR;

    // Studio EQ (4 bands, toggleable)
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> studioBell1;  // 4000Hz -5.5dB
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> studioBell2;  // 6000Hz -4dB
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> studioBell3;  // 400Hz -2dB
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                    juce::dsp::IIR::Coefficients<float>> studioHpf;    // 110Hz low cut

    // Reverb (plate-style, after cab)
    juce::dsp::Reverb reverb;

    // Helper: update EQ filter coefficients
    void updateFilters();

    // Helper: process distortion (3-stage waveshaper)
    void processDistortion (juce::dsp::AudioBlock<float>& block, float gainNorm);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LostSoulAudioProcessor)
};
