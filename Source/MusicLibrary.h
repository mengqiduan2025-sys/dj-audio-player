/*
  ==============================================================================

    MusicLibrary.h
    Created: 31 Aug 2026 4:41:19pm
    Author:  duanm

    Code authorship:
    - This class was created and implemented by me, marked as "MY CODE"
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/
//START OF MY CODE 
#pragma once
#include "JuceHeader.h"
#include "Track.h"
#include <vector>

class MusicLibrary : public juce::ChangeBroadcaster
{
    
public: 
    /**
     * Creates a MusicLibrary object to manage a vector of tracks and its persistence 
     *
     * Inputs: a reference to the AudioFormatManager object received from the MainComponent 
     * Output: None. 
     */
    MusicLibrary(juce::AudioFormatManager& formatManager, const juce::File& libraryFile);

    /**
     * Destroys the MusicLibrary object.
     *
     * Inputs: None. 
     * Output: None. 
     */
    ~MusicLibrary();

    /**
     * Return the number of tracks so that the PlaylistComponent knows how many rows to draw
     *
     * Inputs: None.
     * Output: the number of tracks.
     */
    int getNumTracks() const; 

    /**
     * Return a pointer to the Track object at the specified index for drawing the playlist table
     *
     * Inputs: Index of the track in the Music Library.
     * Output: A pointer to the Track object if the index is valid, otherwise nullptr. 
     */
    const Track* getTrack(int index) const;

    /**
     * Return a pointer to the Track object at the specified index for playlist manipulation
     *
     * Inputs: Index of the track in the Music Library.
     * Output: A pointer to the Track object if the index is valid, otherwise nullptr.
     */
    const Track* getTrack(const juce::String& trackID) const;


    /**
     * Add a new track to the Music Library and return a boolean value to signal if the track is successfully added. 
     *
     * Inputs: A reference to the juce file object received from the PlaylistComponent 
     * Output: True if a track is added, otherwise false 
     */
    bool addTrack(const juce::File& file); 


    /**
     * Remove a track from the Music Library and return a boolean value to signal if the track is successfully removed.
     *
     * Inputs: A reference to the unique trackID received from the PlaylistComponent
     * Output: True if a track is removed, otherwise false
     */
    bool removeTrack(const juce::String& trackID); 

    /**
     * Load library.csv 
     *
     * Inputs: None; 
     * Output: True if the csv file is successfully loaded, otherwise false  
     */
    bool loadLibraryFromCSV();


    /**Set a position to a hot cue
    * Inputs:  trackID, cueIndex, position
    * Outputs: true if the operation is successful, otherwise false 
    */
    bool setHotCue(const juce::String& trackID, int cueIndex, double position);

    /**Clear the position of a hot cue
    * Inputs:  trackID, cueIndex
    * Outputs: true if the operation is successful, otherwise false 
    */
    bool clearHotCue(const juce::String& trackID, int cueIndex);

    /**Clear the positions of all hot cues
    * Inputs:  trackID
    * Outputs: true if the operation is successful, otherwise false
    */
    bool clearAllHotCues(const juce::String& trackID);


    /**Enable DeckGUI to find a track with juce::File 
    * Inputs:  juce::File
    * Outputs: A pointer to the Track object found, otherwise nullptr.
    */
    const Track* getTrackByFile(const juce::File& file) const;

    
private: 

    /**
     * create the first library.csv, or open the existing one, and save the current state of the Music library to it
     *
     * Inputs: None.
     * Output: True if the csv file is successfully saved, otherwise false
     */
    bool saveLibraryToCSV() const;


    /**
     * helper function to validate if an audio file exists, is readable, and has valid length and sampleRate
     *
     * Inputs: a juce File reference 
     * Output: return the reader(a local unique_ptr) if valid, otherwise nullptr
     */
    std::unique_ptr<juce::AudioFormatReader>
        createValidatedAudioReader(const juce::File& file);


    /**Helper function for finding a track which can be modified.
    *
    * Input: trackID
    * Output: address to the track if found, otherwise nullptr
    */
    Track* findTrackByID(const juce::String& trackID);


    std::vector <Track> tracks;
    juce::AudioFormatManager& formatManager;
    juce::File libraryFile; 
    
};
