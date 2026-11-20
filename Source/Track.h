/*
  ==============================================================================

    Track.h
    Created: 31 Aug 2026 3:30:52pm
    Author:  duanm

    Code authorship:
    - This class was created and implemented by me, marked as "MY CODE"
    - Any external or permitted AI assistance is identified separately where applicable.


  ==============================================================================
*/

//START OF MY CODE 
#pragma once
#include "JuceHeader.h"


class Track {

public:
    /**
     * Creates a Track object using metadata of a newly added file, or track data loaded from library.csv,
     *
     * Inputs: track ID, title, artist, album, file path, duration, and 8 hot cue positions.
     * Output: A constructed Track object.
     */
    Track(
        juce::String trackID,
        juce::String title,
        juce::String artist,
        juce::String album,
        juce::String filepath,
        double duration,
        const std::array<double, 8>& _hotCuePositions 
        );

    /**
     * Destroys the Track object.
     *
     * Inputs: None.
     * Output: None.
     */
    ~Track(); 

    /**
    * Returns the unique ID of the track. 
    * Inputs: None.
    * Outputs: ID.
    */
    juce::String getTrackID() const; 

    /**
    * Returns the duration of the track.
    * Inputs: None.
    * Outputs: duration in seconds.
    */
    double getDuration() const;

    /**
    * Returns the title of the track.
    * Inputs: None.
    * Outputs: title.
    */
    juce::String getTitle() const;

    /**
    * Returns the artist of the track.
    * Inputs: None.
    * Outputs: artist.
    */
    juce::String getArtist() const; 

    /**
    * Returns the album of the track.
    * Inputs: None.
    * Outputs: album.
    */
    juce::String getAlbum() const; 

    /**
    * Returns the filepath of the track.
    * Inputs: None.
    * Outputs: filepath.
    */
    juce::String getFilepath() const;


    // Read functions

    /**
     * Returns the stored position of a hot cue.
     *
     * Input:
     * - index: index of the hot cue slot.
     *
     * Output:
     * - the cue position in seconds, or -1.0 if the index is invalid
     *   or the cue is unassigned.
     */
    double getHotCuePosition(int index) const; 

    /**
     * Checks whether a hot cue has been assigned.
     *
     * Input:
     * - index: index of the hot cue slot.
     *
     * Output:
     * - true if the cue index is valid and contains an assigned position;
     * - false otherwise.
     */
    bool isHotCueAssigned(int index) const;

    // Write functions

    /**
     * Assigns or modifies the position of a hot cue.
     *
     * Inputs:
     * - index: index of the hot cue slot.
     * - position: cue position in seconds.
     *
     * Output:
     * - true if the index and position are valid and the cue was updated;
     * - false otherwise.
     */
    bool setHotCuePosition(int index, double position); 

    /**
     * Clears one hot cue by resetting it to the unassigned state.
     *
     * Input:
     * - index: index of the hot cue slot.
     *
     * Output:
     * - true if the cue index is valid and the operation was completed;
     * - false otherwise.
     */
    bool clearHotCue(int index); 

    /**
     * Clears all hot cues by resetting all cue positions to the unassigned state.
     *
     * Inputs: none.
     * Output: none.
     */
    void clearAllHotCues(); 

    
private: 
    juce::String trackID; 
    juce::String title;
    juce::String artist;
    juce::String album;
    juce::String filepath;
    double duration; 

    std::array<double, 8> hotCuePositions;
};
