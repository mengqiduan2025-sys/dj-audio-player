/*
  ==============================================================================

    LoopSample.cpp
    Created: 6 Sep 2026 1:49:51pm
    Author:  duanm


  ==============================================================================
*/

 
#include "LoopSample.h"

LoopSample::LoopSample
            (
                juce::String _sampleID,
                juce::String _sampleName,
                juce::String _filepath,
                double _duration,
                LoopSample::Source _source
            ):
                sampleID(_sampleID), 
                sampleName(_sampleName), 
                filepath(_filepath),
                duration(_duration), 
                source(_source)
{

}

juce::String LoopSample::getSampleID() const
{
    return sampleID;
}

juce::String LoopSample::getSampleName() const 
{
    return sampleName; 
}
juce::String LoopSample::getFilepath() const 
{
    return filepath; 
}
double LoopSample::getDuration() const 
{
    return duration; 
}

LoopSample::Source LoopSample::getSource() const
{
    return source; 
}

juce::String LoopSample::sourceToString(Source source)
{
    switch (source)
    {
    case Source::deck1:
        return "deck1";

    case Source::deck2:
        return "deck2";

    case Source::microphone:
        return "microphone";
    }

    return "unknown";
}

bool LoopSample::stringToSource(const juce::String& value, Source& source) 
{
    if (value == "deck1") 
    {
        source = Source::deck1;
        return true; 
    }
    else if (value == "deck2") 
    {
        source = Source::deck2;
        return true;
    }
    else if (value == "microphone")
    {
        source = Source::microphone;
        return true;
    }
    else {
        return false; 
    }
}

//END OF MY CODE 