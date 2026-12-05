#include "PluginEditor.h"
#include "PopWeb.h"

#include <cstring>

namespace
{
    // WebView2 needs a writable folder for its profile; the DAW's install folder often is not.
    juce::File webDataFolder()
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("BUYORBEALOSER")
                       .getChildFile ("POP2")
                       .getChildFile ("WebView");
        dir.createDirectory();
        return dir;
    }
}

juce::WebBrowserComponent::Options PopEditor::makeOptions (PopProcessor& proc)
{
    using Options = juce::WebBrowserComponent::Options;

    return Options{}
        .withBackend (Options::Backend::webview2)
        .withWinWebView2Options (Options::WinWebView2{}
                                     .withUserDataFolder (webDataFolder())
                                     .withStatusBarDisabled())
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withEventListener ("pcm", [&proc] (const juce::var& payload) { proc.pushGameAudio (payload.toString()); })
        .withEventListener ("audiocfg", [&proc] (const juce::var& payload)
        {
            const double sr = payload.getProperty ("sr", 0.0);
            if (sr > 8000.0)
                proc.gameRate.store (sr);
            proc.startNewStream();
        })
        .withResourceProvider ([] (const juce::String& url) { return provide (url); });
}

std::optional<juce::WebBrowserComponent::Resource> PopEditor::provide (const juce::String& url)
{
    const auto path = url.upToFirstOccurrenceOf ("?", false, false);

    if (path == "/" || path == "/index.html" || path.isEmpty())
    {
        juce::WebBrowserComponent::Resource res;
        res.data.resize ((size_t) PopWeb::index_htmlSize);
        std::memcpy (res.data.data(), PopWeb::index_html, res.data.size());
        res.mimeType = "text/html";
        return res;
    }

    return std::nullopt;
}

PopEditor::PopEditor (PopProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      web (makeOptions (p))
{
    addAndMakeVisible (web);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable (true, true);
    setResizeLimits (820, 560, 2560, 1600);
    setSize (1180, 800);

    startTimerHz (20);
}

PopEditor::~PopEditor()
{
    stopTimer();
}

void PopEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
}

void PopEditor::resized()
{
    web.setBounds (getLocalBounds());
}

void PopEditor::timerCallback()
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty ("bpm", processor.hostBpm.load());
    obj->setProperty ("fifo", processor.gameBufferMs.load());
    obj->setProperty ("played", (double) processor.framesPlayed());
    obj->setProperty ("under", processor.dropouts.load());
    obj->setProperty ("hostRate", processor.getHostRate());
    obj->setProperty ("playing", processor.hostPlaying.load());
    web.emitEventIfBrowserIsVisible ("host", juce::var (obj));
}
