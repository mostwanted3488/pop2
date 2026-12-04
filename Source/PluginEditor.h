#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

// The editor is a web view that runs the game page (Web/index.html, compiled into
// the binary). Every quarter second it sends the host tempo to the page.
class PopEditor final : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit PopEditor (PopProcessor&);
    ~PopEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    static juce::WebBrowserComponent::Options makeOptions (PopProcessor&);
    static std::optional<juce::WebBrowserComponent::Resource> provide (const juce::String& url);

    PopProcessor& processor;
    juce::WebBrowserComponent web;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PopEditor)
};
