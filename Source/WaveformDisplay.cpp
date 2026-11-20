/*
  ==============================================================================

    WaveformDisplay.cpp
    Created: 11 Aug 2026 3:03:19pm
    Author:  duanm

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformDisplay.h"

//==============================================================================
/**the initialiser list initialised the local variables */
WaveformDisplay::WaveformDisplay(juce::AudioFormatManager& formatManagerToUse,
                                 juce::AudioThumbnailCache& cacheToUse)
                :audioThumb(1000, formatManagerToUse,cacheToUse),
                 fileLoaded(false),
                 position(0.0)
{
    audioThumb.addChangeListener(this);
}

WaveformDisplay::~WaveformDisplay()
{
}

void WaveformDisplay::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));   // clear the background

    g.setColour (juce::Colours::grey);
    g.drawRect (getLocalBounds(), 1);   // draw an outline around the component

    /**draw the waveform*/
    g.setColour (juce::Colours::orange);
    if (fileLoaded) 
    {
        audioThumb.drawChannel
        (
            g, 
            getLocalBounds(),
            0,
            audioThumb.getTotalLength(),
            0,
            1.0f
        );

        /**display the total length of the audio file as time code*/
        // AI-assisted portfolio update: use the transport's exact duration and
        // position, so waveform and Timeline use identical timecodes.
        int total_length_in_seconds = static_cast<int>(durationSeconds);
        int total_minutes = total_length_in_seconds / 60;
        int total_seconds = total_length_in_seconds % 60;
        juce::String total_timecode =
            juce::String::formatted("%d:%02d", total_minutes, total_seconds);
        g.setColour(juce::Colours::white); 
        g.setFont(juce::FontOptions(14.0f));

        g.drawText(total_timecode, getLocalBounds().reduced(5), juce::Justification::bottomRight, true);

        /**display the current position as timecode*/
        int position_in_seconds = static_cast<int>(currentSeconds);
        int position_minutes = position_in_seconds / 60; 
        int position_seconds = position_in_seconds % 60; 
        juce::String position_timecode =
            juce::String::formatted("%d:%02d", position_minutes, position_seconds);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(14.0f));

        g.drawText(position_timecode, getLocalBounds().reduced(5), juce::Justification::bottomLeft, true);

        /**draw the moving playhead*/
        g.setColour(juce::Colours::lightblue);
        const float playheadX = static_cast<float>(position * juce::jmax(0, getWidth() - 2));
        g.fillRect(playheadX, 0.0f, 2.0f, static_cast<float>(getHeight()));
    }
    else {
        g.setFont(juce::FontOptions(20.0f));
        g.drawText("File Not Loaded Yet", getLocalBounds(),
            juce::Justification::centred, true);   
    }
}

void WaveformDisplay::resized()
{
    
}

//make sure the audio file is loaded into the waveform display
void WaveformDisplay::loadURL(const juce::URL& audioURL)
{
    //clear the previous drawing 
    audioThumb.clear(); 
    position = 0.0;
    currentSeconds = 0.0;
    durationSeconds = 0.0;

    //unpack the URL and turn it into an input source 
    fileLoaded = audioThumb.setSource(new juce::URLInputSource(audioURL)); 
    repaint();

    if (fileLoaded) {
        DBG("WaveformDisplay::loadURL:loaded");
    }
    else {
        DBG("WaveformDisplay::loadURL:Not loaded");
    }
}


void WaveformDisplay::changeListenerCallback(juce::ChangeBroadcaster* source) 
{
    repaint();
}

void WaveformDisplay::setPlaybackPosition(double seconds, double duration)
{
    if (seconds != currentSeconds || duration != durationSeconds)
    {
        durationSeconds = juce::jmax(0.0, duration);
        currentSeconds = juce::jlimit(0.0, durationSeconds, seconds);
        position = durationSeconds > 0.0 ? currentSeconds / durationSeconds : 0.0;
        repaint();
    }
}
