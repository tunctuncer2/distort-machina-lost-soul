#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"

//==============================================================================
// Factory Presets
//==============================================================================
const std::array<FactoryPreset, 3> LostSoulAudioProcessor::factoryPresets = {{
    //              name       gain  bass  mid   treb  pres  depth mstr  gThr   gRat  gAtk  gRel  rSz   rDmp  rMix  gOn    tight  cab    studio rvrb
    { "Reset",      5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f, -40.0f, 10.0f, 1.0f, 100.0f, 0.4f, 0.5f, 0.15f, false, false, true,  false, false },
    { "Default",    3.2f, 4.3f, 3.4f, 4.1f, 10.0f, 7.1f, 5.0f, -66.4f, 5.4f, 28.7f, 100.0f, 0.4f, 0.3f, 0.1f, true,  false, true,  true,  true  },
    { "Tight",      3.2f, 7.0f, 5.1f, 4.6f, 6.8f, 4.5f, 5.0f, -60.8f, 5.4f, 28.7f, 100.0f, 0.3f, 0.3f, 0.1f, true,  true,  true,  true,  true  },
}};

//==============================================================================
LostSoulAudioProcessor::LostSoulAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#endif
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

LostSoulAudioProcessor::~LostSoulAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout LostSoulAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gain", 1 }, "Gain",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "tight", 1 }, "Tight", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bass", 1 }, "Bass",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "mid", 1 }, "Mid",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "treble", 1 }, "Treble",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "presence", 1 }, "Presence",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "depth", 1 }, "Depth",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "master", 1 }, "Master",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "cab_sim", 1 }, "Cab Sim", true));

    // Noise Gate parameters
    params.push_back (std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "gate_on", 1 }, "Gate On", true));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gate_threshold", 1 }, "Gate Threshold",
        juce::NormalisableRange<float> (-80.0f, 0.0f, 0.1f), -40.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gate_ratio", 1 }, "Gate Ratio",
        juce::NormalisableRange<float> (1.0f, 20.0f, 0.1f), 10.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gate_attack", 1 }, "Gate Attack",
        juce::NormalisableRange<float> (0.1f, 50.0f, 0.1f), 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gate_release", 1 }, "Gate Release",
        juce::NormalisableRange<float> (5.0f, 500.0f, 1.0f), 100.0f));

    // Studio EQ (on/off)
    params.push_back (std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "studio", 1 }, "Studio", false));

    // Reverb parameters
    params.push_back (std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "reverb_on", 1 }, "Reverb On", true));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverb_size", 1 }, "Reverb Size",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.4f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverb_damping", 1 }, "Reverb Damping",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverb_mix", 1 }, "Reverb Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.15f));

    return { params.begin(), params.end() };
}

//==============================================================================
void LostSoulAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (getTotalNumOutputChannels());

    // Noise Gate
    noiseGate.prepare (spec);
    noiseGate.setThreshold (-40.0f);
    noiseGate.setRatio (10.0f);
    noiseGate.setAttack (1.0f);
    noiseGate.setRelease (100.0f);

    // Pre-EQ: 48 dB/oct low cut @ 100Hz, Q 0.264 (4 cascaded biquads)
    preHpf1.prepare (spec);
    *preHpf1.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 100.0f, 0.264f);
    preHpf2.prepare (spec);
    *preHpf2.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 100.0f, 0.264f);
    preHpf3.prepare (spec);
    *preHpf3.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 100.0f, 0.264f);
    preHpf4.prepare (spec);
    *preHpf4.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 100.0f, 0.264f);

    // Pre-EQ: Bell +2.5dB @ 920Hz, Q 0.1
    preBell1.prepare (spec);
    *preBell1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 920.0f, 0.1f, juce::Decibels::decibelsToGain (2.5f));

    // Pre-EQ: Bell -5dB @ 5646Hz, Q 1.0
    preBell2.prepare (spec);
    *preBell2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 5646.0f, 1.0f, juce::Decibels::decibelsToGain (-5.0f));

    // Tight filter (12 dB/oct low cut @ 247Hz, Q 0.715)
    tightFilter.prepare (spec);
    *tightFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 247.0f, 0.715f);

    // Oversampling: 4x with IIR half-band filters
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        spec.numChannels, 2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
    oversampling->initProcessing (static_cast<size_t> (samplesPerBlock));

    // EQ filters
    bassFilter.prepare (spec);
    midFilter.prepare (spec);
    trebleFilter.prepare (spec);
    presenceFilter.prepare (spec);
    depthFilter.prepare (spec);

    // Master gain
    masterGain.prepare (spec);

    // Convolution engines
    preIR.prepare (spec);
    postIR.prepare (spec);

    // Load Pre IR from embedded binary data
    preIR.loadImpulseResponse (BinaryData::pre_ir_wav,
        static_cast<size_t> (BinaryData::pre_ir_wavSize),
        juce::dsp::Convolution::Stereo::no,
        juce::dsp::Convolution::Trim::yes,
        0,  // size (0 = use full file)
        juce::dsp::Convolution::Normalise::yes);

    // Load Post IR (cab sim) from embedded binary data
    postIR.loadImpulseResponse (BinaryData::post_ir_wav,
        static_cast<size_t> (BinaryData::post_ir_wavSize),
        juce::dsp::Convolution::Stereo::no,
        juce::dsp::Convolution::Trim::yes,
        0,
        juce::dsp::Convolution::Normalise::yes);

    // Studio EQ
    studioBell1.prepare (spec);
    *studioBell1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 4000.0f, 14.0f, juce::Decibels::decibelsToGain (-5.5f));
    studioBell2.prepare (spec);
    *studioBell2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 6000.0f, 14.0f, juce::Decibels::decibelsToGain (-4.0f));
    studioBell3.prepare (spec);
    *studioBell3.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 400.0f, 1.0f, juce::Decibels::decibelsToGain (-2.0f));
    studioHpf.prepare (spec);
    *studioHpf.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 110.0f, 1.0f);

    // Reverb
    reverb.prepare (spec);

    // Parameter smoothing
    smoothedGain.reset (sampleRate, 0.020);
    smoothedBass.reset (sampleRate, 0.050);
    smoothedMid.reset (sampleRate, 0.050);
    smoothedTreble.reset (sampleRate, 0.050);
    smoothedPresence.reset (sampleRate, 0.050);
    smoothedDepth.reset (sampleRate, 0.050);
    smoothedMaster.reset (sampleRate, 0.020);

    setLatencySamples (static_cast<int> (oversampling->getLatencyInSamples()));
}

void LostSoulAudioProcessor::releaseResources()
{
    oversampling->reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool LostSoulAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

//==============================================================================
// SLO-100 OVERDRIVE: 5-stage cascaded gain structure
// Stage 1 (V1A): ~36dB, 12AX7, partial cathode bypass
// Stage 2 (V1B): ~32dB, 12AX7, partial cathode bypass
// Stage 3 (V2A): ~5dB, "cold clipper" — 39k unbypassed cathode
// Stage 4 (V2B): ~37.8dB, 12AX7, full drive
// Stage 5 (V3):  Recovery stage (compensates tone stack ~20dB loss)
//==============================================================================
void LostSoulAudioProcessor::processDistortion (juce::dsp::AudioBlock<float>& block, float gainNorm)
{
    // Gain control sits between stages 1 and 2 as a voltage divider
    // gainNorm 0.0 = clean (max attenuation), 1.0 = full gain
    const float gainAttenuation = 0.01f + gainNorm * 0.99f; // 1% to 100% signal pass-through

    // Input boost to bring guitar DI level into tube clipping range
    // Guitar DI is ~0.01-0.1 amplitude, needs significant boost for waveshaper saturation
    const float inputBoostDb = 42.0f;
    const float inputBoost = juce::Decibels::decibelsToGain (inputBoostDb);

    // Output compensation — reduced to 70% of previous max
    const float outputLevel = 0.245f;

    const float twoOverPi = 2.0f / juce::MathConstants<float>::pi;

    for (size_t channel = 0; channel < block.getNumChannels(); ++channel)
    {
        auto* samples = block.getChannelPointer (channel);
        const auto numSamples = block.getNumSamples();

        for (size_t i = 0; i < numSamples; ++i)
        {
            float x = samples[i];

            // Input boost
            x *= inputBoost;

            // ── STAGE 1 (V1A): First triode, ~36dB gain ──
            // Hot biased, high gain — drives hard into clipping
            x *= 3.0f;
            x = std::tanh (x);

            // ── GAIN CONTROL (voltage divider between stage 1 & 2) ──
            x *= gainAttenuation;

            // ── STAGE 2 (V1B): Second triode, ~32dB gain ──
            // Cascaded from V1A, signal is already hot
            x *= 6.0f;
            x = std::tanh (x);

            // ── STAGE 3 (V2A): "Cold Clipper" ~5dB gain ──
            // 39k unbypassed cathode = very cold bias, strong asymmetric clipping
            // This is the SLO's signature — low gain but heavy clipping character
            x *= 2.5f;
            if (x >= 0.0f)
                x = std::tanh (x * 1.5f);
            else
                x = std::tanh (x * 0.5f); // Strong asymmetry on negative swing

            // ── STAGE 4 (V2B): Fourth triode, reduced gain ──
            // Full drive stage, heaviest clipping — signal is heavily saturated
            x *= 6.0f;
            x = std::tanh (x);

            // ── STAGE 5 (V3): Recovery / output saturation ──
            // Compensates tone stack insertion loss, adds final compression
            x *= 4.0f;
            x = twoOverPi * std::atan (x);

            samples[i] = x * outputLevel;
        }
    }
}

//==============================================================================
// SLO-100 Tone Stack: Modified Fender/Bassman FMV passive network
// Positioned AFTER distortion stages (shapes clipped signal)
// 47k tone slope resistor (vs Marshall 33k)
//
// Bass:     Low shelf ~90 Hz, ±15 dB
// Mid:      Peak/scoop ~650 Hz, 0 to -15 dB (subtractive only!)
// Treble:   High shelf ~2.5 kHz, ±15 dB
// Presence: NFB modifier ~4 kHz, 0 to +6 dB
// Depth:    NFB modifier ~100 Hz, 0 to +6 dB
//==============================================================================
void LostSoulAudioProcessor::updateFilters()
{
    float bassVal   = smoothedBass.getCurrentValue();
    float midVal    = smoothedMid.getCurrentValue();
    float trebleVal = smoothedTreble.getCurrentValue();
    float presVal   = smoothedPresence.getCurrentValue();
    float depthVal  = smoothedDepth.getCurrentValue();

    // Bass: Low shelf at 90 Hz
    // 0 = -15dB, 5 = 0dB, 10 = +15dB
    float bassDb = (bassVal - 5.0f) * 3.0f;
    *bassFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        currentSampleRate, 90.0f, 0.7f, juce::Decibels::decibelsToGain (bassDb));

    // Mid: Peak filter at 650 Hz — SLO mid is SUBTRACTIVE (scoop)
    // 0 = -15dB (fully scooped), 10 = 0dB (flat/no cut)
    // This matches the real FMV tone stack behavior
    float midDb = (midVal / 10.0f - 1.0f) * 15.0f; // -15 to 0 dB
    *midFilter.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        currentSampleRate, 650.0f, 0.8f, juce::Decibels::decibelsToGain (midDb));

    // Treble: High shelf at 2.5 kHz
    // 0 = -15dB, 5 = 0dB, 10 = +15dB
    float trebleDb = (trebleVal - 5.0f) * 3.0f;
    *trebleFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        currentSampleRate, 2500.0f, 0.7f, juce::Decibels::decibelsToGain (trebleDb));

    // Presence: NFB high shelf at 4 kHz, 0 to +6 dB only
    float presDb = (presVal / 10.0f) * 6.0f; // 0 to +6 dB
    *presenceFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        currentSampleRate, 4000.0f, 0.5f, juce::Decibels::decibelsToGain (presDb));

    // Depth: NFB low shelf at 100 Hz, 0 to +6 dB only
    float depthDb = (depthVal / 10.0f) * 6.0f; // 0 to +6 dB
    *depthFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        currentSampleRate, 100.0f, 0.5f, juce::Decibels::decibelsToGain (depthDb));
}

//==============================================================================
void LostSoulAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused (midiMessages);

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    if (buffer.getNumSamples() == 0)
        return;

    // Read parameters
    float gainVal     = apvts.getRawParameterValue ("gain")->load();
    bool  tightOn     = apvts.getRawParameterValue ("tight")->load() > 0.5f;
    float bassVal     = apvts.getRawParameterValue ("bass")->load();
    float midVal      = apvts.getRawParameterValue ("mid")->load();
    float trebleVal   = apvts.getRawParameterValue ("treble")->load();
    float presenceVal = apvts.getRawParameterValue ("presence")->load();
    float depthVal    = apvts.getRawParameterValue ("depth")->load();
    float masterVal   = apvts.getRawParameterValue ("master")->load();
    bool  cabSimOn    = apvts.getRawParameterValue ("cab_sim")->load() > 0.5f;
    float gateThresh  = apvts.getRawParameterValue ("gate_threshold")->load();
    float gateRatio   = apvts.getRawParameterValue ("gate_ratio")->load();
    float gateAttack  = apvts.getRawParameterValue ("gate_attack")->load();
    float gateRelease = apvts.getRawParameterValue ("gate_release")->load();

    // Update noise gate
    noiseGate.setThreshold (gateThresh);
    noiseGate.setRatio (gateRatio);
    noiseGate.setAttack (gateAttack);
    noiseGate.setRelease (gateRelease);

    // Update smoothed values
    smoothedGain.setTargetValue (gainVal);
    smoothedBass.setTargetValue (bassVal);
    smoothedMid.setTargetValue (midVal);
    smoothedTreble.setTargetValue (trebleVal);
    smoothedPresence.setTargetValue (presenceVal);
    smoothedDepth.setTargetValue (depthVal);
    smoothedMaster.setTargetValue (masterVal);

    // Advance smoothers
    smoothedGain.skip (buffer.getNumSamples());
    smoothedBass.skip (buffer.getNumSamples());
    smoothedMid.skip (buffer.getNumSamples());
    smoothedTreble.skip (buffer.getNumSamples());
    smoothedPresence.skip (buffer.getNumSamples());
    smoothedDepth.skip (buffer.getNumSamples());
    smoothedMaster.skip (buffer.getNumSamples());

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    // === SIGNAL CHAIN ===

    // 0. Noise Gate (first in chain, when enabled)
    bool gateOn = apvts.getRawParameterValue ("gate_on")->load() > 0.5f;
    if (gateOn)
        noiseGate.process (context);

    // 1. Pre-EQ (always on, before distortion)
    preHpf1.process (context);
    preHpf2.process (context);
    preHpf3.process (context);
    preHpf4.process (context);
    preBell1.process (context);
    preBell2.process (context);

    // 2. Tight filter (12 dB/oct low cut @ 247Hz, Q 0.715)
    if (tightOn)
        tightFilter.process (context);

    // 3. SLO-100 5-stage distortion with 4x oversampling
    {
        float gainNorm = smoothedGain.getCurrentValue() / 10.0f;
        auto oversampledBlock = oversampling->processSamplesUp (block);
        processDistortion (oversampledBlock, gainNorm);
        oversampling->processSamplesDown (block);
    }

    // 4. Tone stack (post-distortion, like real SLO)
    updateFilters();
    bassFilter.process (context);
    midFilter.process (context);
    trebleFilter.process (context);

    // 5. Presence & Depth (power amp NFB modifiers)
    presenceFilter.process (context);
    depthFilter.process (context);

    // 6. AMP IR (always on)
    preIR.process (context);

    // 7. CAB IR (when enabled) with makeup gain to match bypass volume
    if (cabSimOn)
    {
        postIR.process (context);

        // Cab IRs attenuate signal heavily — compensate with makeup gain
        const float cabMakeupDb = 12.0f;
        const float cabMakeup = juce::Decibels::decibelsToGain (cabMakeupDb);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* samples = buffer.getWritePointer (ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                samples[i] *= cabMakeup;
        }
    }

    // 8. Studio EQ (when enabled)
    {
        bool studioOn = apvts.getRawParameterValue ("studio")->load() > 0.5f;
        if (studioOn)
        {
            studioBell1.process (context);
            studioBell2.process (context);
            studioBell3.process (context);
            studioHpf.process (context);
        }
    }

    // 9. Reverb (after amp + cab, when enabled and mix > 0)
    {
        bool reverbOn = apvts.getRawParameterValue ("reverb_on")->load() > 0.5f;
        float reverbMix = apvts.getRawParameterValue ("reverb_mix")->load();

        if (reverbOn && reverbMix > 0.001f)
        {
            float reverbSize    = apvts.getRawParameterValue ("reverb_size")->load();
            float reverbDamping = apvts.getRawParameterValue ("reverb_damping")->load();

            // Copy dry signal
            juce::AudioBuffer<float> dryBuffer;
            dryBuffer.makeCopyOf (buffer);

            // Process reverb as 100% wet
            juce::dsp::Reverb::Parameters reverbParams;
            reverbParams.roomSize   = reverbSize;
            reverbParams.damping    = reverbDamping;
            reverbParams.wetLevel   = 1.0f;
            reverbParams.dryLevel   = 0.0f;
            reverbParams.width      = 1.0f;
            reverbParams.freezeMode = 0.0f;
            reverb.setParameters (reverbParams);
            reverb.process (context);

            // Manual mix: dry * (1-mix) + wet * mix
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                auto* wet = buffer.getWritePointer (ch);
                auto* dry = dryBuffer.getReadPointer (ch);
                for (int i = 0; i < buffer.getNumSamples(); ++i)
                    wet[i] = dry[i] * (1.0f - reverbMix) + wet[i] * reverbMix;
            }
        }
    }

    // 10. Master volume (0-10 mapped logarithmically) + 18dB output boost
    {
        float masterNorm = smoothedMaster.getCurrentValue() / 10.0f;
        float masterDb = masterNorm > 0.001f
            ? juce::Decibels::gainToDecibels (masterNorm) + 18.0f
            : -100.0f;
        masterGain.setGainDecibels (masterDb);
        masterGain.process (context);
    }
}

//==============================================================================
juce::AudioProcessorEditor* LostSoulAudioProcessor::createEditor()
{
    return new LostSoulAudioProcessorEditor (*this);
}

bool LostSoulAudioProcessor::hasEditor() const { return true; }

const juce::String LostSoulAudioProcessor::getName() const { return JucePlugin_Name; }
bool LostSoulAudioProcessor::acceptsMidi() const { return false; }
bool LostSoulAudioProcessor::producesMidi() const { return false; }
bool LostSoulAudioProcessor::isMidiEffect() const { return false; }
double LostSoulAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int LostSoulAudioProcessor::getNumPrograms() { return static_cast<int> (factoryPresets.size()); }
int LostSoulAudioProcessor::getCurrentProgram() { return currentProgram; }

void LostSoulAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= static_cast<int> (factoryPresets.size()))
        return;

    currentProgram = index;
    const auto& p = factoryPresets[static_cast<size_t> (index)];

    auto setParam = [this] (const juce::String& id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };

    setParam ("gain",           p.gain);
    setParam ("bass",           p.bass);
    setParam ("mid",            p.mid);
    setParam ("treble",         p.treble);
    setParam ("presence",       p.presence);
    setParam ("depth",          p.depth);
    setParam ("master",         p.master);
    setParam ("gate_threshold", p.gateThreshold);
    setParam ("gate_ratio",     p.gateRatio);
    setParam ("gate_attack",    p.gateAttack);
    setParam ("gate_release",   p.gateRelease);
    setParam ("reverb_size",    p.reverbSize);
    setParam ("reverb_damping", p.reverbDamping);
    setParam ("reverb_mix",     p.reverbMix);
    setParam ("gate_on",        p.gateOn    ? 1.0f : 0.0f);
    setParam ("tight",          p.tight     ? 1.0f : 0.0f);
    setParam ("cab_sim",        p.cabSim    ? 1.0f : 0.0f);
    setParam ("studio",         p.studio    ? 1.0f : 0.0f);
    setParam ("reverb_on",      p.reverbOn  ? 1.0f : 0.0f);
}

const juce::String LostSoulAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < static_cast<int> (factoryPresets.size()))
        return factoryPresets[static_cast<size_t> (index)].name;
    return {};
}

void LostSoulAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void LostSoulAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void LostSoulAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LostSoulAudioProcessor();
}
