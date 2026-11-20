/*
  ==============================================================================

    AudioRecorder.h
    Created: 5 Sep 2026 5:22:18pm
    Author:  duanm

    
    Code authorship:
    This class is adapted from the JUCE AudioRecordingDemo and modified for the DJ application architecture.

    Source[1]:
    JUCE AudioRecordingDemo
    https://github.com/juce-framework/JUCE/blob/master/examples/Audio/AudioRecordingDemo.h

    Adaptations made for this project include:
    - decoupled the recorder from AudioIODeviceCallback;
    - recieves AudioSourceChannelInfo supplied by DJAudioPlayer;
    - supports a configurable number of recording channels;
    - added validation for buffer channels and sample ranges;
    - adapted the recorder for recording individual deck output.
    - inherits the RecordTarget class so that the micRecorder can be passed to LoopSamplerComponent without exposing 
      the details of AudioRecorder to LoopSamplerComponent
    
  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <vector>
#include "RecordTarget.h"

//START OF CODE WITH EXTERNAL REFERENCE[1]  
class AudioRecorder final: public RecordTarget
{
public:

    /** Creates an AudioRecorder object
    * Inputs: none.
    * Outputs: none.
    */
    AudioRecorder();
    
    /** Destroys an AudioRecorder object
    * Inputs: none.
    * Outputs: none.
    */
    ~AudioRecorder();

    /** Configures the sample rate and number of channels used for audio recording 
    * Inputs: sampleRate - the audio sample rate; numberOfChannels - the number of channels to record. 
    * Outputs: none. 
    */
    void prepare(double sampleRate, int numberOfChannels);

    /** Create WAV writer / threaded writer
    * Inputs: file - the target file for the recording.
    * Outputs: true if the recording started, otherwise false 
    */
    bool startRecording(const juce::File& file) override;

    /** Stop WAV writer / threaded writer
    * Inputs: none.
    * Outputs: none.
    */
    void stopRecording() override;

    /** Check if there is any currently active writer
    * Inputs: none. 
    * Outputs: true if there is any currently active writer, otherwise false 
    */
    bool isRecording() const override; 

    /** Recieve audio blocks while recording is going on 
    * Inputs: audio buffer. 
    * Outputs: none.
    */
    void writeAudioBlock(const juce::AudioSourceChannelInfo& buffer);

private: 

    // the thread that will write our audio data to disk
    juce::TimeSliceThread backgroundThread{ "Audio Recorder Thread" }; 

    // the FIFO used to buffer the incoming data
    // bool write (const float *const *data, int numSamples)
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> threadedWriter; 

    // sample rate used when creating the audio file
    double sampleRate = 0.0;

    int numberOfChannels = 0; 

    //for thread safety, protects writer access when the audio thread and GUI thread may access it at the same time
    juce::CriticalSection writerLock;

    std::vector<const float*> channelPointers;

    // pointer used by the audio thread to access the current active writer;
    // nullptr means that no recording is currently active
    std::atomic<juce::AudioFormatWriter::ThreadedWriter*> activeWriter{ nullptr };

};



