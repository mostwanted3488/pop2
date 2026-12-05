#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

// POP² is a game that lives in the plug-in window. The audio path is a clean
// pass-through: the plug-in never changes the track it sits on. It only reads
// the host tempo so the built-in song can follow the project BPM.
class PopProcessor final : public juce::AudioProcessor
{
public:
    PopProcessor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "POP2"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> hostPlaying { false };

    // Game audio streamed from the web view (16-bit stereo, base64). Called on the message thread.
    void pushGameAudio (const juce::String& base64Pcm);
    std::atomic<double> gameRate { 48000.0 };   // sample rate of the web view's audio
    std::atomic<float> gameBufferMs { 0.0f };   // how much game audio is waiting, for the page's sync
    std::atomic<int> dropouts { 0 };

    // Frames of the current page's stream that have been played: the page's game clock.
    void startNewStream() { streamBase.store (framesWritten.load()); }
    juce::int64 framesPlayed() const { return juce::jmax ((juce::int64) 0, framesRead.load() - streamBase.load()); }
    double getHostRate() const { return hostRate; }

private:
    void mixGameAudio (juce::AudioBuffer<float>&);

    static constexpr int ringSize = 1 << 18;    // ~5 s at 48 kHz
    juce::AbstractFifo fifo { ringSize };
    juce::AudioBuffer<float> ring { 2, ringSize };
    juce::AudioBuffer<float> peek { 2, 1 << 15 };
    juce::AudioBuffer<float> mix { 2, 1 << 14 };
    juce::LagrangeInterpolator interp[2];
    double hostRate = 48000.0;
    bool primed = false;
    std::atomic<juce::int64> framesWritten { 0 }, framesRead { 0 }, streamBase { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PopProcessor)
};
