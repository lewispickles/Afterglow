#include "AudioLink.h"

#include <juce_audio_processors/juce_audio_processors.h>

/** The AFTERGLOW Link plug-in. It passes audio through untouched and sends a copy to the app. */
class LinkProcessor final : public juce::AudioProcessor
{
public:
    LinkProcessor()
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo())
                                           .withOutput ("Output", juce::AudioChannelSet::stereo()))
    {
    }

    const juce::String getName() const override { return JucePlugin_Name; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layout) const override
    {
        const auto output = layout.getMainOutputChannelSet();
        return output == layout.getMainInputChannelSet()
                 && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override { send (buffer); }
    void processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override { send (buffer); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    juce::String getStatus() const
    {
        if (! link.isOpen())
            return "Can't open the link to AFTERGLOW";

        if (link.isTakenByAnother())
            return "Another AFTERGLOW Link is already sending";

        return link.hasListener() ? "Sending to AFTERGLOW" : "Open AFTERGLOW and choose Ableton / DAW";
    }

    bool isSending() const { return link.hasListener() && ! link.isTakenByAnother(); }

private:
    void send (const juce::AudioBuffer<float>& buffer)
    {
        // An export runs faster than real time, so the visuals couldn't follow it.
        if (buffer.getNumChannels() > 0 && ! isNonRealtime())
            link.send (buffer.getReadPointer (0), buffer.getReadPointer (buffer.getNumChannels() > 1 ? 1 : 0),
                       buffer.getNumSamples(), getSampleRate());
    }

    AudioLink link;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LinkProcessor)
};

class LinkEditor final : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit LinkEditor (LinkProcessor& processorToShow) : AudioProcessorEditor (processorToShow), link (processorToShow)
    {
        setSize (380, 130);
        startTimerHz (4);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff101218));
        auto area = getLocalBounds().reduced (20, 16);

        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText ("AFTERGLOW Link", area.removeFromTop (30), juce::Justification::centredLeft);

        auto line = area.removeFromTop (30);
        g.setColour (link.isSending() ? juce::Colour (0xff2de2c5) : juce::Colour (0xffffb04f));
        g.fillEllipse (line.removeFromLeft (18).withSizeKeepingCentre (10, 10).toFloat());
        g.setFont (juce::FontOptions (15.0f));
        g.drawText (" " + link.getStatus(), line, juce::Justification::centredLeft);

        g.setColour (juce::Colours::white.withAlpha (0.6f));
        g.setFont (juce::FontOptions (13.0f));
        g.drawText ("Put this last on your master track. It doesn't change the sound.", area, juce::Justification::centredLeft);
    }

private:
    void timerCallback() override { repaint(); }

    LinkProcessor& link;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LinkEditor)
};

juce::AudioProcessorEditor* LinkProcessor::createEditor() { return new LinkEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LinkProcessor(); }
