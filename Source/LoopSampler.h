/*
  ==============================================================================

    LoopSampler.h
    Created: 6 Sep 2026 2:17:22pm
    Author:  duanm

    Code authorship:
    - This class was created and implemented by me, marked as "MY CODE"
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/
//START OF MY CODE 

#pragma once
#include "JuceHeader.h"
#include "LoopSample.h"
#include <vector>

class LoopSampler :  public juce::ChangeBroadcaster
{
 public: 

     /**
     * Initialise the LoopSampler with the shared AudioFormatManager and sampler CSV file.
     * Inputs: formatManager, samplerFile.
     * Outputs: none.
     */
     LoopSampler(juce::AudioFormatManager& formatManager, const juce::File& samplerFile);

     /**
     * Add a recorded WAV file to the sampler and record its audio source.
     * Inputs: file, source.
     * Outputs: true if the sample is added and persisted successfully; otherwise false.
     */
     bool addSample(const juce::File& file, LoopSample::Source source);

     /**
     * Remove a sample from the sampler and delete its associated WAV file, identified by its unique sample ID.
     * Inputs: sampleID.
     * Outputs: true if the sample is removed successfully; otherwise false.
     */
     bool removeSample(const juce::String& sampleID);

     /**
     * Load persisted sample metadata from the sampler CSV file.
     * Inputs: none.
     * Outputs: true if the sampler data is loaded successfully; otherwise false.
     */
     bool loadSamplerFromCSV(); 

     /**
     * Get the number of samples currently stored in the sampler.
     * Inputs: none.
     * Outputs: number of stored samples.
     */
     int getNumSamples() const;

     /**
     * Get a sample using its position in the sampler collection.
     * Inputs: index.
     * Outputs: pointer to the requested LoopSample, or nullptr if the index is invalid.
     */
     const LoopSample* getSample(int index) const;

     /**
     * Get a sample using its unique sample ID.
     * Inputs: sampleID.
     * Outputs: pointer to the matching LoopSample, or nullptr if no matching sample is found.
     */
     const LoopSample* getSample(const juce::String& sampleID) const;

     /**
     * Create recording target file for the Audio Recorder to write data in. 
     * Inputs: track title or audio file name.
     * Outputs: a juce::File under the Data/Samples directory with unique file name.
     */
     juce::File createRecordingFile(const juce::String& recordingName) const;


 private: 
     /**
     * Save the current sampler metadata to the sampler CSV file.
     * Inputs: none.
     * Outputs: true if the sampler data is saved successfully; otherwise false.
     */
     bool saveSamplerToCSV(); 


     std::unique_ptr<juce::AudioFormatReader> createValidatedAudioReader(const juce::File& file);

     std::vector <LoopSample> loopSamples; 

     juce::AudioFormatManager& formatManager;

     juce::File samplerFile; 

     juce::File samplesDirectory;
};

 