/*
  ==============================================================================

    LoopSamplerComponent.cpp
    Created: 6 Sep 2026 8:29:14pm
    Author:  duanm


  ==============================================================================
*/



#include <JuceHeader.h>
#include "LoopSamplerComponent.h"

LoopSamplerComponent::LoopSamplerComponent
(   LoopSampler& _loopSampler,
    TrackLoadTarget& _deck1,
    TrackLoadTarget& _deck2,
    RecordTarget& _recorder1,
    RecordTarget& _recorder2,
    RecordTarget& _micRecorder
 ):
    loopSampler(_loopSampler), 
    deck1(_deck1), 
    deck2(_deck2),
    recorder1(_recorder1),
    recorder2(_recorder2),
    micRecorder(_micRecorder)

{
    tableComponent.getHeader().addColumn("Sample Name", 1, 200); 
    tableComponent.getHeader().addColumn("Duration", 2, 100);
    tableComponent.getHeader().addColumn("Source", 3, 100);
    tableComponent.getHeader().addColumn("Deck1", 4, 100);
    tableComponent.getHeader().addColumn("Deck2", 5, 100);
    tableComponent.getHeader().addColumn("Remove", 6, 100);

    tableComponent.setModel(this);
    addAndMakeVisible(tableComponent);
    addAndMakeVisible(recordDeck1Button);
    addAndMakeVisible(recordDeck2Button);
    addAndMakeVisible(recordMicButton);

    recordDeck1Button.addListener(this);
    recordDeck2Button.addListener(this);
    recordMicButton.addListener(this);

    loopSampler.addChangeListener(this); 
}

LoopSamplerComponent::~LoopSamplerComponent()
{
    tableComponent.setModel(nullptr);
    loopSampler.removeChangeListener(this);
}

void LoopSamplerComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));   // clear the background

    g.setColour (juce::Colours::grey);
    g.drawRect (getLocalBounds(), 1);   // draw an outline around the component

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("LoopSamplerComponent", getLocalBounds(),
                juce::Justification::centred, true);   // draw some placeholder text
}

void LoopSamplerComponent::resized()
{
    recordDeck1Button.setBounds(0, 0, getWidth()/4, getHeight() / 4);

    recordDeck2Button.setBounds(getWidth() / 3, 0, getWidth()/4, getHeight() / 4);

    recordMicButton.setBounds(getWidth() * 2 / 3, 0, getWidth()/4, getHeight() / 4);

    tableComponent.setBounds(0, getHeight() / 4, getWidth(), getHeight() - getHeight() / 4);
}


int LoopSamplerComponent::getNumRows()
{
    return loopSampler.getNumSamples();
}

juce::String LoopSamplerComponent::formatDuration(double duration)
{
    int duration_in_seconds = static_cast<int>(duration);
    int minutes = duration_in_seconds / 60;
    int seconds = duration_in_seconds % 60;

    juce::String timeText;
    timeText << minutes << ":";

    if (seconds < 10)
    {
        timeText << "0";
    }

    timeText << seconds;

    return timeText;
}

//paintRowBackground is called once per row.
void LoopSamplerComponent::paintRowBackground(juce::Graphics& g,
    int rowNumber,
    int width,
    int height,
    bool rowIsSelected)
{
    if (rowIsSelected)
    {
        g.fillAll(juce::Colours::aliceblue);
    }
    else {
        g.fillAll(juce::Colours::white);
    }
}

void LoopSamplerComponent::paintCell(juce::Graphics& g,
    int rowNumber,
    int columnId,
    int width,
    int height,
    bool rowIsSelected) 
{

    const LoopSample* sample = loopSampler.getSample(rowNumber);

    if (sample == nullptr)
    {
        return;
    }

    if (columnId == 1)
    {
        g.drawText(sample->getSampleName(),
            2,
            0,
            width - 4,
            height,
            juce::Justification::centredLeft,
            true);
    }
    else if (columnId == 2)
    {
        g.drawText(formatDuration(sample->getDuration()),
            2,
            0,
            width - 4,
            height,
            juce::Justification::centredLeft,
            true);
    }
    else if (columnId == 3)
    {
        g.drawText(LoopSample::sourceToString(sample->getSource()),
            2,
            0,
            width - 4,
            height,
            juce::Justification::centredLeft,
            true);
    }
}

// adding the "load to deck1", "load to deck 2", and "remove sample" buttons in column 4,5,and 6 
juce::Component* LoopSamplerComponent::refreshComponentForCell(int rowNumber,
    int columnId,
    bool isRowSelected,
    Component* existingComponentToUpdate)
{
    const LoopSample* sample = loopSampler.getSample(rowNumber);
    if (sample != nullptr)
    {
        if (columnId == 4)
        {
            if (existingComponentToUpdate == nullptr)
            {
                juce::TextButton* btn = new juce::TextButton{ "load" };

                btn->addListener(this);

                existingComponentToUpdate = btn;
            }
            //set each button a pair of component properties to indicate action and sampleID
            existingComponentToUpdate->getProperties().set("sampleID",
                sample->getSampleID());

            existingComponentToUpdate->getProperties().set("action",
                "load_to_deck1");
        }

        else if (columnId == 5)
        {
            if (existingComponentToUpdate == nullptr)
            {
                juce::TextButton* btn = new juce::TextButton{ "load" };

                btn->addListener(this);

                existingComponentToUpdate = btn;
            }

            existingComponentToUpdate->getProperties().set("sampleID",
                sample->getSampleID());

            existingComponentToUpdate->getProperties().set("action",
                "load_to_deck2");
        }

        else if (columnId == 6)
        {
            if (existingComponentToUpdate == nullptr)
            {
                juce::TextButton* btn = new juce::TextButton{ "remove" };

                btn->addListener(this);

                existingComponentToUpdate = btn;
            }

            existingComponentToUpdate->getProperties().set("sampleID",
                sample->getSampleID());

            existingComponentToUpdate->getProperties().set("action",
                "remove");
        }
    }

    return existingComponentToUpdate;
}

void LoopSamplerComponent::buttonClicked(juce::Button* button) 
{
    if (button == &recordDeck1Button) 
    {
        if (!recorder1.isRecording())
        {
            // start recording
            deck1RecordingFile =
                loopSampler.createRecordingFile("Deck1");

            if (recorder1.startRecording(deck1RecordingFile))
            {
                recordDeck1Button.setButtonText("Stop Deck 1");
            }
            else
            {
                DBG("Deck 1 recording could not start.");
            }
        }
        else
        {
            // stop recording
            recorder1.stopRecording();

            if (!loopSampler.addSample(
                deck1RecordingFile,
                LoopSample::Source::deck1)) 
            {
                DBG("The recorded sample could not be added to the Loop Sampler.");
            }

            recordDeck1Button.setButtonText("Record Deck 1");
        }

    }
    else if (button == &recordDeck2Button) 
    {
        if (!recorder2.isRecording())
        {
            // start recording
            deck2RecordingFile =
                loopSampler.createRecordingFile("Deck2");

            if (recorder2.startRecording(deck2RecordingFile))
            {
                recordDeck2Button.setButtonText("Stop Deck 2");
            }
            else
            {
                DBG("Deck 2 recording could not start.");
            }
        }
        else
        {
            // stop recording
            recorder2.stopRecording();

            if (!loopSampler.addSample(
                deck2RecordingFile,
                LoopSample::Source::deck2)) 
            {
                DBG("The recorded sample could not be added to the Loop Sampler.");
            }

            recordDeck2Button.setButtonText("Record Deck 2");
        }

    }
    else if (button == &recordMicButton) 
    {
        if (!micRecorder.isRecording()) 
        {
            //start recording 
            micRecordingFile = loopSampler.createRecordingFile("Mic");

            if (micRecorder.startRecording(micRecordingFile)) 
            {
                recordMicButton.setButtonText("Stop Mic Rec");
            }
            else 
            {
                DBG("Mic recording could not start.");
            }
        }
        else 
        {
            //stop recording 
            micRecorder.stopRecording();

            if (!loopSampler.addSample(
                micRecordingFile,
                LoopSample::Source::microphone))
            {
                DBG("The recorded sample could not be added to the Loop Sampler.");
            }

            recordMicButton.setButtonText("Record Mic");
        }
    }
    else {
        juce::String sampleID =
            button->getProperties()["sampleID"].toString();
        juce::String action =
            button->getProperties()["action"].toString();

        const LoopSample* sample = loopSampler.getSample(sampleID);

        if (sample == nullptr)
        {
            return;
        }

        if (action == "load_to_deck1")
        {
            juce::File file{ sample->getFilepath() };
            deck1.loadTrack(file);
        }
        else if (action == "load_to_deck2")
        {
            juce::File file{ sample->getFilepath() };

            deck2.loadTrack(file);
        }
        else if (action == "remove")
        {
            loopSampler.removeSample(sampleID);
        }
    }
}

void LoopSamplerComponent::changeListenerCallback(
    juce::ChangeBroadcaster* source)
{
    //if a sample is added to or removed from the loop sampler
    //notify the tableComponent and update table display 
    if (source == &loopSampler)
    {
        tableComponent.updateContent();
        tableComponent.repaint();
    }
}

//END OF MY CODE 