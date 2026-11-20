/*
  ==============================================================================

    DJAudioPlayer.h
    Created: 29 Jul 2026 2:14:19pm
    Author:  duanm

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable.

   
  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "AudioRecorder.h"
#include "RecordTarget.h"
#include "PeakLimiter.h"


class DJAudioPlayer : public juce::AudioSource, public RecordTarget {
    public:
        
        /** Creates a DJAudioPlayer using the shared AudioFormatManager.
        * Inputs: _formatManager - the AudioFormatManager used to create audio readers.
        * Outputs: none.
        */
        DJAudioPlayer(juce::AudioFormatManager& _formatManager);

        /** Destroys the DJAudioPlayer object.
        * Inputs: none.
        * Outputs: none.
        */
        ~DJAudioPlayer();

        // Implements the juce::AudioSource interface for audio lifecycle and data processing.

        /** Prepares the audio sources for playback.
        * Inputs: samplesPerBlockExpected - expected audio block size;
        *         sampleRate - output audio sample rate.
        * Outputs: none.
        */
        void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;

        /** Supplies the next block of processed audio data.
        * Inputs: bufferToFill - the audio buffer and sample range to fill.
        * Outputs: none.
        */
        void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

        /** Releases audio resources when playback is stopped or the device is closed.
        * Inputs: none.
        * Outputs: none.
        */
        void releaseResources() override;

        // Provides the public interface for loading and controlling audio playback.

        //MY CODE: I modified the return type of loadURL to a bool type
        /** Loads an audio file from the specified URL.
        * Inputs: audioURL - the URL of the audio file to load.
        * Outputs: true if the audio file is loaded successfully, otherwise false.
        */
        bool loadURL(const juce::URL& audioURL);

        /** Sets the playback gain.
        * Inputs: gain - the gain value to apply to the audio.
        * Outputs: none.
        */
        void setGain(double gain); 

        /** Sets the playback speed using a resampling ratio.
        * Inputs: ratio - the resampling ratio used to change playback speed.
        * Outputs: none.
        */
        void setSpeed(double ratio);

        /** Sets the playhead position in seconds.
        * Inputs: posInSecs - the target playback position in seconds.
        * Outputs: none.
        */
        void setPosition(double posInSecs); 

        /** Sets the playhead position using a relative value.
        * Inputs: pos - the target relative position from 0.0 to 1.0.
        * Outputs: none.
        */
        void setPositionRelative(double pos);

        /** Starts audio playback.
        * Inputs: none.
        * Outputs: none.
        */
        void start();

        /** Pauses playback and retains the current position. */
        void pause();

        /** Stops audio playback and rewinds to 0:00.
        * Inputs: none.
        * Outputs: none.
        */
        void stop();

        /** Gets the current playhead position as a relative value.
        * Inputs: none.
        * Outputs: the current relative position from 0.0 to 1.0.
        */
        double getPositionRelative();


        //START OF MY CODE

        /** Gets the current playhead position in seconds.
        * Inputs: none.
        * Outputs: the current playback position in seconds.
        */
        double getCurrentPosition(); 

        // AI-assisted portfolio updates: shared state for the deck UI.
        double getLengthInSeconds();
        double getGain() const { return transportSource.getGain(); }
        double getSpeed() const { return speedRatio; }
        bool isPlaying() const { return transportSource.isPlaying(); }

        static constexpr double defaultGain = 1.0;
        static constexpr double maximumGain = 1.5;
        static constexpr double defaultSpeed = 1.0;
        static constexpr double minimumSpeed = 0.25;
        static constexpr double maximumSpeed = 3.0;

        //forwarding functions to avoid letting DeckGUI have access to the audio recorder: 

        /** Starts recording the current deck output to the specified file.
        * Inputs: file - the target WAV file for the recording.
        * Outputs: true if recording starts successfully, otherwise false.
        */
        bool startRecording(const juce::File& file) override;

        /** Stops recording the current deck output.
        * Inputs: none.
        * Outputs: none.
        */
        void stopRecording() override;

        /** Checks whether deck recording is currently active.
        * Inputs: none.
        * Outputs: true if recording is active, otherwise false.
        */
        bool isRecording() const override;

        //END OF MY CODE 


    private: 
        // layering components to build audio functionality
        
        // The first layer that registers audio formats, passing the formatManager object in from the constructor
        // as a reference instead of making a copy of it 
        juce::AudioFormatManager& formatManager;

        // The second layer that wraps the reader into an audio source.
        // Smart pointers are used for better memory management.
        std::unique_ptr <juce::AudioFormatReaderSource> readerSource;

        // The third layer that allows control over audio playback, such as play, pause, stop, and gain.
        juce::AudioTransportSource transportSource;

        // The final layer that allows control speed
        juce::ResamplingAudioSource resampleSource{ &transportSource, false, 2 };
        // AudioTransportSource inherits from AudioSource

        //MY CODE
        AudioRecorder recorder;

        // Serialises seeks/source replacement with audio processing, including
        // both resamplers' buffers. Never hold this lock while calling stop().
        juce::CriticalSection audioLock;
        PeakLimiter peakLimiter;
        double speedRatio = defaultSpeed;
};
