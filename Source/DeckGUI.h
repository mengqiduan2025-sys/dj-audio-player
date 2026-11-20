/*
  ==============================================================================

    DeckGUI.h
    Created: 5 Aug 2026 1:00:24pm
    Author:  duanm

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DJAudioPlayer.h"
#include "WaveformDisplay.h"

// START OF MY CODE
#include "TrackLoadTarget.h"
#include "MusicLibrary.h"
// END OF MY CODE

//==============================================================================
/*
*/

class DeckGUI  :    public juce::Component, 
                    public juce::Button::Listener, 
                    public juce::Slider::Listener, 
                    public juce::FileDragAndDropTarget,
                    public juce::Timer,
                    // START OF MY CODE
                    public TrackLoadTarget,
                    public juce::ChangeListener 
                    // END OF MY CODE
{
public:
    /**
     * Constructs a DeckGUI and connects it to an audio player, waveform resources,
     * and the shared MusicLibrary.
     *
     * Inputs:
     * - player: pointer to the DJAudioPlayer controlled by this deck.
     * - formatManagerToUse: reference to the shared AudioFormatManager.
     * - cacheToUse: reference to the AudioThumbnailCache used by the waveform display.
     * - musicLibrary: reference to the shared MusicLibrary used for track and hot cue data.
     *
     * Output: none.
     */
    DeckGUI(DJAudioPlayer* player,
            juce::AudioFormatManager& formatManagerToUse, 
            juce::AudioThumbnailCache& cacheToUse,
            // MY CODE: added dependency for shared track and hot cue state
            MusicLibrary& musicLibrary,
            const juce::String& deckName);

    /**
     * Destroys the DeckGUI and removes any listeners registered by the component.
     *
     * Inputs: none.
     * Output: none.
     */
    ~DeckGUI() override;

    /**
     * Draws the visual appearance of the DeckGUI component.
     *
     * Input:
     * - Graphics object used by JUCE for drawing.
     *
     * Output: none.
     */
    void paint (juce::Graphics&) override;

    /**
     * Positions and resizes the child components when the DeckGUI size changes.
     *
     * Inputs: none.
     * Output: none.
     */
    void resized() override;

    /**
     * Responds to button click events for playback, file loading,
     * and hot cue controls.
     *
     * Input:
     * - pointer to the button that triggered the event.
     *
     * Output: none.
     */
    void buttonClicked(juce::Button*) override; 

    /**
     * Responds to slider changes and updates the corresponding audio player setting.
     *
     * Input:
     * - slider: pointer to the slider whose value changed.
     *
     * Output: none.
     */
    void sliderValueChanged(juce::Slider* slider) override;

    /**
     * Determines whether the DeckGUI is interested in files being dragged over it.
     *
     * Input:
     * - files: array containing the paths of the dragged files.
     *
     * Output:
     * - true if the dragged files can be handled by the DeckGUI.
     */
    bool isInterestedInFileDrag(const juce::StringArray& files) override;

    /**
     * Handles files dropped onto the DeckGUI and attempts to load a valid audio file.
     *
     * Inputs:
     * - files: array containing the paths of the dropped files.
     * - x: horizontal drop position within the component.
     * - y: vertical drop position within the component.
     *
     * Output: none.
     */
    void filesDropped(const juce::StringArray& files, int x, int y) override; 

    /**
     * Periodically synchronises the waveform and position slider
     * with the current playback position.
     *
     * Inputs: none.
     * Output: none.
     */
    void timerCallback() override;

    // START OF MY CODE

    /**
     * Implementation of the pure virtual loadTrack(const juce::File& file) in the TrackLoadTarget class. 
     * Loads an audio file into the deck's audio player and waveform display.
     * It also associates the loaded file with its Music Library Track when available and refreshes the hot cue controls.
     * 
     * Input: file: the audio file to be loaded.
     *
     * Output: None.
     */
    void loadTrack(const juce::File& file) override; 

    /**
    * Refreshes hot cue button labels and enabled states according to the current library track, 
    * cue assignment state and cue mode:
    * - No associated library Track → hot cue controls disabled
    * - Assigned cue → displays stored time
    * - Unassigned cue → displays --:--
    * - Clear mode → only assigned cues enabled
    * 
    * Inputs: none. 
    * Outputs: none. 
    */
    void refreshHotCueButtons(); 

    /**
     * Responds to change notifications from the MusicLibrary and refreshes
     * hot cue buttons UI. 
     *
     * Input:
     * - source: pointer to the ChangeBroadcaster that sent the notification.
     *
     * Output: None.
     */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    // END OF MY CODE 

  

private:
 
    juce::TextButton playButton{ "PLAY" }; 
    juce::TextButton pauseButton{ "PAUSE" };
    juce::TextButton stopButton{ "STOP" };
    juce::TextButton loadButton{ "LOAD" };

    juce::Slider volSlider;
    juce::Label volumeLabel;

    juce::Slider speedSlider;
    juce::Label speedLabel;

    // AI-assisted portfolio controls. Presets drive the same sliders as dragging.
    juce::Label deckLabel;
    std::array<juce::TextButton, 3> volumePresetButtons;
    std::array<juce::TextButton, 3> speedPresetButtons;
    const std::array<double, 3> volumePresets{ 0.5, 1.0, 1.5 };
    const std::array<double, 3> speedPresets{ 0.75, 1.0, 1.5 };

    void updatePlaybackPosition();
    void updatePresetButtons();

    DJAudioPlayer* player; 

    WaveformDisplay waveformDisplay; 

    std::unique_ptr<juce::FileChooser> fileChooser;

    // START OF MY CODE

    juce::Slider posSlider;
    juce::Label posLabel;

    //hot cue control butttons 
    juce::TextButton setCueButton{ "SET CUE" };
    juce::TextButton clearCueButton{ "CLEAR CUE" };
    juce::TextButton clearAllButton{ "CLEAR ALL" };

    MusicLibrary& musicLibrary;

    juce::String currentTrackID;

    //variable for displaying the title of the track currently played in the deck 
    juce::Label trackTitleLabel;

    enum class cueMode { normal, set, clear };

    cueMode currentCueMode{ cueMode::normal };

    std::array<juce::TextButton, 8> hotCueButtons;

    /**Helper look-up function to get the track currently loaded in the deck 
    * Inputs: none. 
    * Outputs: pointer to the track, otherwise nullptr if the currentTrackID is empty or the track is not found in the music library
    */
    const Track* getCurrentTrack() const; 

    /**Helper formatting function to convert position in seconds to minutes:seconds 
    * Inputs: seconds; 
    * Outputs: timetext in the form of minutes:seconds ; 
    */
    juce::String formatTime(double positionInSeconds);


    // END OF MY CODE

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeckGUI)
};
