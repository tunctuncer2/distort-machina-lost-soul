#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"

//==============================================================================
LostSoulAudioProcessorEditor::LostSoulAudioProcessorEditor (LostSoulAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Create WebBrowserComponent with proper configuration
    // Relays are already constructed as members, passed via withOptionsFrom
    webView = std::make_unique<juce::WebBrowserComponent>(
        juce::WebBrowserComponent::Options{}
            .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(
                juce::WebBrowserComponent::Options::WinWebView2{}
                    .withUserDataFolder(juce::File::getSpecialLocation(
                        juce::File::SpecialLocationType::tempDirectory)))
            .withNativeIntegrationEnabled()
            .withResourceProvider([this](const auto& url) { return getResource(url); })
            .withOptionsFrom(gainRelay)
            .withOptionsFrom(bassRelay)
            .withOptionsFrom(midRelay)
            .withOptionsFrom(trebleRelay)
            .withOptionsFrom(presenceRelay)
            .withOptionsFrom(depthRelay)
            .withOptionsFrom(masterRelay)
            .withOptionsFrom(tightRelay)
            .withOptionsFrom(cabSimRelay)
            .withOptionsFrom(studioRelay)
            .withOptionsFrom(reverbOnRelay)
            .withOptionsFrom(reverbSizeRelay)
            .withOptionsFrom(reverbDampingRelay)
            .withOptionsFrom(reverbMixRelay)
            .withOptionsFrom(gateOnRelay)
            .withOptionsFrom(gateThreshRelay)
            .withOptionsFrom(gateRatioRelay)
            .withOptionsFrom(gateAttackRelay)
            .withOptionsFrom(gateReleaseRelay)
    );

    addAndMakeVisible(*webView);
    webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());

    // Create parameter attachments AFTER WebView is constructed and visible
    gainAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("gain"), gainRelay);
    bassAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("bass"), bassRelay);
    midAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("mid"), midRelay);
    trebleAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("treble"), trebleRelay);
    presenceAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("presence"), presenceRelay);
    depthAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("depth"), depthRelay);
    masterAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("master"), masterRelay);
    tightAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("tight"), tightRelay);
    cabSimAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("cab_sim"), cabSimRelay);
    studioAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("studio"), studioRelay);
    reverbOnAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("reverb_on"), reverbOnRelay);
    reverbSizeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("reverb_size"), reverbSizeRelay);
    reverbDampingAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("reverb_damping"), reverbDampingRelay);
    reverbMixAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("reverb_mix"), reverbMixRelay);
    gateOnAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("gate_on"), gateOnRelay);
    gateThreshAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("gate_threshold"), gateThreshRelay);
    gateRatioAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("gate_ratio"), gateRatioRelay);
    gateAttackAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("gate_attack"), gateAttackRelay);
    gateReleaseAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.apvts.getParameter("gate_release"), gateReleaseRelay);

    setSize(700, 580);
}

LostSoulAudioProcessorEditor::~LostSoulAudioProcessorEditor()
{
}

//==============================================================================
void LostSoulAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
}

void LostSoulAudioProcessorEditor::resized()
{
    if (webView)
        webView->setBounds(getLocalBounds());
}

//==============================================================================
const char* LostSoulAudioProcessorEditor::getMimeForExtension(const juce::String& extension)
{
    static const std::unordered_map<juce::String, const char*> mimeMap =
    {
        { "html", "text/html" },
        { "css",  "text/css" },
        { "js",   "text/javascript" },
        { "json", "application/json" },
        { "png",  "image/png" },
        { "jpg",  "image/jpeg" },
        { "svg",  "image/svg+xml" }
    };

    auto it = mimeMap.find(extension.toLowerCase());
    if (it != mimeMap.end())
        return it->second;

    return "text/plain";
}

juce::String LostSoulAudioProcessorEditor::getExtension(juce::String filename)
{
    return filename.fromLastOccurrenceOf(".", false, false);
}

std::optional<juce::WebBrowserComponent::Resource> LostSoulAudioProcessorEditor::getResource (const juce::String& url)
{
    auto resourcePath = url.fromFirstOccurrenceOf(
        juce::WebBrowserComponent::getResourceProviderRoot(), false, false);

    if (resourcePath.isEmpty() || resourcePath == "/")
        resourcePath = "/index.html";

    const char* resourceData = nullptr;
    int resourceSize = 0;
    juce::String mimeType;

    // Strip leading slash for matching
    auto cleanPath = resourcePath.trimCharactersAtStart("/");

    // Try to find the resource using JUCE's named resource lookup
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        int size = 0;
        auto* origName = BinaryData::getNamedResourceOriginalFilename (BinaryData::namedResourceList[i]);
        if (origName != nullptr && cleanPath == origName)
        {
            resourceData = BinaryData::getNamedResource (BinaryData::namedResourceList[i], resourceSize);
            auto ext = getExtension (cleanPath);
            mimeType = getMimeForExtension (ext);
            break;
        }
    }

    if (resourceData != nullptr && resourceSize > 0)
    {
        std::vector<std::byte> data(static_cast<size_t>(resourceSize));
        std::memcpy(data.data(), resourceData, static_cast<size_t>(resourceSize));

        return juce::WebBrowserComponent::Resource {
            std::move(data),
            mimeType
        };
    }

    return std::nullopt;
}
