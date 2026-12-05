#include "PluginProcessor.h"
#include "PluginEditor.h"

PopProcessor::PopProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void PopProcessor::prepareToPlay (double sampleRate, int)
{
    hostRate = sampleRate > 0 ? sampleRate : 48000.0;
    primed = false;
    for (auto& i : interp)
        i.reset();
}

void PopProcessor::pushGameAudio (const juce::String& base64Pcm)
{
    // Payload: "<sampleRate>,<base64 of interleaved 16-bit stereo>"
    const auto comma = base64Pcm.indexOfChar (',');
    if (comma > 0)
    {
        const auto sr = base64Pcm.substring (0, comma).getDoubleValue();
        if (sr > 8000.0)
            gameRate.store (sr);
    }

    juce::MemoryOutputStream bytes;

    if (! juce::Base64::convertFromBase64 (bytes, base64Pcm.substring (comma + 1)))
        return;

    const auto frames = (int) (bytes.getDataSize() / 4);
    const auto* pcm = static_cast<const juce::int16*> (bytes.getData());

    int s1, n1, s2, n2;
    fifo.prepareToWrite (frames, s1, n1, s2, n2);

    auto write = [&] (int start, int count, int offset)
    {
        auto* l = ring.getWritePointer (0, start);
        auto* r = ring.getWritePointer (1, start);

        for (int i = 0; i < count; ++i)
        {
            l[i] = (float) pcm[(offset + i) * 2]     * (1.0f / 32768.0f);
            r[i] = (float) pcm[(offset + i) * 2 + 1] * (1.0f / 32768.0f);
        }
    };

    write (s1, n1, 0);
    write (s2, n2, n1);
    fifo.finishedWrite (n1 + n2);
    framesWritten.fetch_add (n1 + n2);
}

void PopProcessor::mixGameAudio (juce::AudioBuffer<float>& buffer)
{
    const auto numOut = buffer.getNumSamples();
    const auto ready  = fifo.getNumReady();
    const auto rate   = gameRate.load();
    const auto target = rate * 0.06;               // keep ~60 ms queued: enough to ride over UI hiccups

    gameBufferMs.store ((float) (ready / rate * 1000.0));

    if (! primed)
    {
        if (ready < target)
            return;

        primed = true;
        for (auto& i : interp)
            i.reset();
    }

    // Follow the web view's clock: speed up or slow down by up to 1 % to hold the queue near the target.
    auto ratio = rate / hostRate;
    ratio *= 1.0 + juce::jlimit (-0.01, 0.01, (ready - target) / target * 0.01);

    const auto needed = (int) std::ceil (numOut * ratio) + 8;

    if (numOut > mix.getNumSamples() || needed > peek.getNumSamples())
        return;

    if (ready < needed)
    {
        primed = false;   // ran dry: wait for the queue to refill instead of crackling
        dropouts.fetch_add (1);
        return;
    }

    int s1, n1, s2, n2;
    fifo.prepareToRead (needed, s1, n1, s2, n2);

    for (int ch = 0; ch < 2; ++ch)
    {
        peek.copyFrom (ch, 0, ring, ch, s1, n1);
        if (n2 > 0)
            peek.copyFrom (ch, n1, ring, ch, s2, n2);
    }

    int used = 0;
    for (int ch = 0; ch < 2; ++ch)
        used = interp[ch].process (ratio, peek.getReadPointer (ch), mix.getWritePointer (ch), numOut);

    const auto consumed = juce::jmin (used, n1 + n2);
    fifo.finishedRead (consumed);
    framesRead.fetch_add (consumed);

    const auto outs = buffer.getNumChannels();
    if (outs >= 2)
    {
        buffer.addFrom (0, 0, mix, 0, 0, numOut);
        buffer.addFrom (1, 0, mix, 1, 0, numOut);
    }
    else if (outs == 1)
    {
        buffer.addFrom (0, 0, mix, 0, 0, numOut, 0.5f);
        buffer.addFrom (0, 0, mix, 1, 0, numOut, 0.5f);
    }
}

bool PopProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

void PopProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // Audio passes through untouched; only clear outputs that have no matching input.
    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    if (auto* head = getPlayHead())
    {
        if (const auto pos = head->getPosition())
        {
            if (const auto bpm = pos->getBpm())
                hostBpm.store (*bpm);

            hostPlaying.store (pos->getIsPlaying());
        }
    }

    mixGameAudio (buffer);
}

juce::AudioProcessorEditor* PopProcessor::createEditor()
{
    return new PopEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PopProcessor();
}
