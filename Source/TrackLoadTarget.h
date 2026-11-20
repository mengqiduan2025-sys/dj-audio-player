/*
  ==============================================================================

    TrackLoadTarget.h
    Created: 1 Sep 2026 7:06:22pm
    Author:  duanm

    This class was created for providing a small interface 
    so that PlaylistComponent depends only on the ability to load a track onto different decks, 
    rather than depending directly on the complete DeckGUI implementation. 

  ==============================================================================
*/
//START OF MY CODE
#pragma once

#include <JuceHeader.h>

class TrackLoadTarget
{
public:
    /** Destroys the TrackLoadTarget interface.
    * Inputs: none.
    * Outputs: none.
    */
    virtual ~TrackLoadTarget() = default;


    /** Loads the specified audio file into the target.
    * Inputs: file - the audio file to load.
    * Outputs: none.
    */
    virtual void loadTrack(const juce::File& file) = 0;
};
//END OF MY CODE