/*
  ==============================================================================

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable. 
     

  ==============================================================================
*/


#pragma once

#include <JuceHeader.h>
#include "DJAudioPlayer.h"
#include "DeckGUI.h"
#include "PlaylistComponent.h"
//START OF MY CODE
#include "MusicLibrary.h"
#include "LoopSampler.h"
#include "LoopSamplerComponent.h"
//END OF MY CODE

//==============================================================================

class MainComponent  : public juce::AudioAppComponent
{
public:
    //==============================================================================
    /** Creates the MainComponent and initialises the main application components.
    * Inputs: none.
    * Outputs: none.
    */
    MainComponent();

    /** Destroys the MainComponent object.
    * Inputs: none.
    * Outputs: none.
    */
    ~MainComponent() override;

    /** Prepares the application audio sources for playback and recording.
    * Inputs: samplesPerBlockExpected - expected audio block size;
    *         sampleRate - audio device sample rate.
    * Outputs: none.
    */
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;

    /** Processes the next block of audio for microphone recording and mixed deck output.
    * Inputs: bufferToFill - the audio buffer and sample range to process.
    * Outputs: none.
    */
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

    /** Releases audio resources when the audio device is stopped or closed.
    * Inputs: none.
    * Outputs: none.
    */
    void releaseResources() override;


    //==============================================================================

    /** Draws the MainComponent background and other visual elements.
    * Inputs: g - graphics context used for drawing.
    * Outputs: none.
    */
    void paint (juce::Graphics& g) override;

    /** Updates the layout and bounds of the child components.
    * Inputs: none.
    * Outputs: none.
    */
    void resized() override;

    
private:
    //==============================================================================
   

    juce::AudioFormatManager formatManager; 

    //the parameter means the number of cached waveforms that can be stored at any runtime 
    juce::AudioThumbnailCache thumbCache{100}; 
   
    //START OF MY CODE 
    juce::File libraryFile;
    juce::File samplerFile;


    MusicLibrary musicLibrary;

    AudioRecorder micRecorder;

    LoopSampler loopSampler;
    //END OF MY CODE

    // create instances of the DJAudioPlayer
    DJAudioPlayer player1{ formatManager };
    DJAudioPlayer player2{ formatManager };

    //MY CODE: pass the shared MusicLibrary by reference to both DeckGUI objects,
    // so tracks loaded from either deck are managed by the same music library.
    DeckGUI deckGUI1{ &player1,formatManager,thumbCache, musicLibrary, "Deck 1" };
    DeckGUI deckGUI2{ &player2,formatManager,thumbCache, musicLibrary, "Deck 2" };

    juce::MixerAudioSource mixerSource; 
    PeakLimiter masterLimiter;

    PlaylistComponent playlistComponent{ musicLibrary,deckGUI1,deckGUI2 };

    // MY CODE: passed by reference the loopSampler, the deckGUI, the players, and the micRecorder 
    // to the LoopSamplerComponent object 
    // so that it can coordinate recording
    // and playback using the existing shared objects without creating copies.
    LoopSamplerComponent loopSamplerComponent{ loopSampler, deckGUI1, deckGUI2, player1, player2, micRecorder };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
