/*
  ==============================================================================

    WaveformDisplay.h
    Created: 11 Aug 2026 3:03:19pm
    Author:  duanm

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
*/
class WaveformDisplay  : public juce::Component,
                         public juce::ChangeListener
                       
{
public:
    /** Creates a WaveformDisplay using the shared audio format manager and thumbnail cache.
    * Inputs: formatManagerToUse - AudioFormatManager used to read audio files;
    *         cacheToUse - AudioThumbnailCache used by the waveform thumbnail.
    * Outputs: none.
    */
    WaveformDisplay(juce::AudioFormatManager& formatManagerToUse,
                    juce::AudioThumbnailCache& cacheToUse);

    /** Destroys the WaveformDisplay object.
    * Inputs: none.
    * Outputs: none.
    */
    ~WaveformDisplay() override;

    /** Draws the waveform display.
    * Inputs: g - graphics context used for drawing.
    * Outputs: none.
    */
    void paint (juce::Graphics&) override;

    /** Updates the layout of the waveform display.
    * Inputs: none.
    * Outputs: none.
    */
    void resized() override;


    /** Responds to AudioThumbnail changes and repaints the waveform.
    * Inputs: source - the ChangeBroadcaster that triggered the update.
    * Outputs: none.
    */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override; 

    /** Loads an audio file into the waveform thumbnail.
    * Inputs: audioURL - URL of the audio file to display.
    * Outputs: none.
    */
    void loadURL(const juce::URL& audioURL); 

    /** Updates the playhead and both timecodes from the player's one snapshot. */
    void setPlaybackPosition(double seconds, double duration);

private:
    juce::AudioThumbnail audioThumb; 

    bool fileLoaded; 

    double position; 
    double currentSeconds = 0.0;
    double durationSeconds = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay);
};
