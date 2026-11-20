/*
  ==============================================================================

    LoopSample.h
    Created: 6 Sep 2026 1:49:51pm
    Author:  duanm

     Code authorship:
    - This class was created and implemented by me, marked as "MY CODE"
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/
//START OF MY CODE 
#pragma once
#include "JuceHeader.h"

class LoopSample 
{
 public: 

     enum class Source { deck1, deck2, microphone };

     /** Creates a LoopSample object with its identifying information and recording metadata.
      * Inputs: sampleID - unique identifier for the sample;
      *         sampleName - display name of the sample;
      *         filepath - path to the recorded audio file;
      *         duration - duration of the sample in seconds;
      *         source - recording source of the sample.
      * Outputs: none.
     */
     LoopSample
     (
     juce::String sampleID,
     juce::String sampleName, 
     juce::String filepath, 
     double duration, 
     Source source
     );

     /** Gets the unique sample ID.
      * Inputs: none.
      * Outputs: the sample ID.
     */
     juce::String getSampleID() const; 

     /** Gets the sample name.
      * Inputs: none.
      * Outputs: the sample name.
     */
     juce::String getSampleName() const; 

     /** Gets the filepath of the recorded sample.
      * Inputs: none.
      * Outputs: the sample filepath.
     */
     juce::String getFilepath() const; 

     /** Gets the duration of the sample.
      * Inputs: none.
      * Outputs: the sample duration in seconds.
     */
     double getDuration() const; 
     Source getSource() const; 

     /**Conversion function to convert enum data type to juce::String, for saving the source to CSV
      * Inputs: Source value
      * Outputs: "deck1", "deck2", "microphone", or "unknown"
      */
     static juce::String sourceToString(Source source);


     /**Conversion function to convert juce::String to enum data type, for loading the source from CSV
      * Inputs: juce::String value read from sampler.csv, as well as the output parameter Source& source 
      * Outputs: true if the conversion is successful, otherwise false;  
      */
     static bool stringToSource(const juce::String& value, Source& source);


private: 
    juce::String sampleID;
    juce::String sampleName;
    juce::String filepath;
    double duration; 
    Source source; 
};

