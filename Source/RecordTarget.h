/*
  ==============================================================================

    RecordTarget.h
    Created: 7 Sep 2026 1:04:24pm
    Author:  duanm

    This interface provides a small interface for recording.
    It allows LoopSamplerComponent to depend only on the ability to start,
    stop, and query recording, rather than depending directly on the
    complete DJAudioPlayer implementation.

  ==============================================================================
 */
//START OF MY CODE
#pragma once

#include <JuceHeader.h>

class RecordTarget
{
public:

    /** Destroys the RecordTarget interface.
    * Inputs: none.
    * Outputs: none.
    */
    virtual ~RecordTarget() = default;

    /**
    * Start recording audio to the specified file.
    * Inputs: file - the target WAV file.
    * Outputs: none.
    */
    virtual bool startRecording(const juce::File& file) = 0;

    /**
    * Stop the current recording.
    * Inputs: none.
    * Outputs: none.
    */
    virtual void stopRecording() = 0;

    /**
    * Check whether recording is currently active.
    * Inputs: none.
    * Outputs: true if recording is active, otherwise false.
    */
    virtual bool isRecording() const = 0;
};
//END OF MY CODE 