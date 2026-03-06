#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class LostSoulAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    LostSoulAudioProcessorEditor (LostSoulAudioProcessor&);
    ~LostSoulAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    LostSoulAudioProcessor& audioProcessor;

    // ═══════════════════════════════════════════════════════════════════
    // CRITICAL: Member Declaration Order (Prevents DAW Crashes)
    // CORRECT ORDER: Relays → WebView → Attachments
    // ═══════════════════════════════════════════════════════════════════

    // 1. PARAMETER RELAYS (destroyed last)
    juce::WebSliderRelay gainRelay { "gain" };
    juce::WebSliderRelay bassRelay { "bass" };
    juce::WebSliderRelay midRelay { "mid" };
    juce::WebSliderRelay trebleRelay { "treble" };
    juce::WebSliderRelay presenceRelay { "presence" };
    juce::WebSliderRelay depthRelay { "depth" };
    juce::WebSliderRelay masterRelay { "master" };
    juce::WebSliderRelay tightRelay { "tight" };
    juce::WebSliderRelay cabSimRelay { "cab_sim" };
    juce::WebSliderRelay studioRelay { "studio" };
    juce::WebSliderRelay reverbOnRelay { "reverb_on" };
    juce::WebSliderRelay reverbSizeRelay { "reverb_size" };
    juce::WebSliderRelay reverbDampingRelay { "reverb_damping" };
    juce::WebSliderRelay reverbMixRelay { "reverb_mix" };
    juce::WebSliderRelay gateOnRelay { "gate_on" };
    juce::WebSliderRelay gateThreshRelay { "gate_threshold" };
    juce::WebSliderRelay gateRatioRelay { "gate_ratio" };
    juce::WebSliderRelay gateAttackRelay { "gate_attack" };
    juce::WebSliderRelay gateReleaseRelay { "gate_release" };

    // 2. WEBVIEW (destroyed middle)
    std::unique_ptr<juce::WebBrowserComponent> webView;

    // 3. PARAMETER ATTACHMENTS (destroyed first)
    std::unique_ptr<juce::WebSliderParameterAttachment> gainAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> bassAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> midAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> trebleAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> presenceAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> depthAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> masterAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> tightAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> cabSimAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> studioAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> reverbOnAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> reverbSizeAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> reverbDampingAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> reverbMixAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> gateOnAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> gateThreshAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> gateRatioAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> gateAttackAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> gateReleaseAttachment;

    // Resource provider
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);
    static const char* getMimeForExtension (const juce::String& extension);
    static juce::String getExtension (juce::String filename);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LostSoulAudioProcessorEditor)
};
