/*
  ==============================================================================

    Track.cpp
    Created: 31 Aug 2026 3:30:52pm
    Author:  duanm

    
  ==============================================================================
*/

#include "Track.h"


Track::Track(juce::String _trackID,
    juce::String _title,
    juce::String _artist,
    juce::String _album,
    juce::String _filepath,
    double _duration,
    const std::array<double, 8>& _hotCuePositions)
    :
    trackID(_trackID), 
    title(_title),
    artist(_artist), 
    album(_album),
    filepath(_filepath),
    duration(_duration),
    hotCuePositions(_hotCuePositions) 

{

}

Track::~Track()
{

}

juce::String Track::getTrackID() const 
{
    return trackID; 
}


double Track::getDuration() const 
{
    return duration; 
}


juce::String Track::getTitle() const
{
    return title; 
}

juce::String Track::getArtist() const
{
    return artist; 
}


juce::String Track::getAlbum() const
{
    return album; 
}


juce::String Track::getFilepath() const
{
    return filepath; 
}

double Track::getHotCuePosition(int index) const
{
    if (index < 0 || index >= static_cast<int>(hotCuePositions.size()))
    {
        return -1.0; 
    }
    return hotCuePositions[index];
}

bool Track::isHotCueAssigned(int index) const
{
    if (index < 0 || index >= static_cast<int>(hotCuePositions.size()))
    {
        return false;
    }
    return hotCuePositions[index] >= 0.0;
}

bool Track::setHotCuePosition(int index, double position) 
{
    if (index < 0 || index >= static_cast<int>(hotCuePositions.size()))
    {
        return false;
    }

    if (position < 0.0 || position > duration) 
    {
        return false; 
    }

    hotCuePositions[index] = position; 
    return true; 
}

void Track::clearAllHotCues() 
{
    hotCuePositions.fill(-1.0);
}

bool Track::clearHotCue(int index)
{
    if (index < 0 || index >= static_cast<int>(hotCuePositions.size()))
    {
        return false;
    }
    hotCuePositions[index] = -1.0;
    return true;
}
//END OF MY CODE 