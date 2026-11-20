/*
  ==============================================================================

    DJAudioPlayer.cpp
    Created: 29 Jul 2026 2:14:41pm
    Author:  duanm

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/

#include "DJAudioPlayer.h"
#include <cmath>

// Playback, gain validation and peak protection updated with AI assistance
// for the public portfolio copy; original coursework attribution is retained.

DJAudioPlayer::DJAudioPlayer(juce::AudioFormatManager& _formatManager)
             :formatManager(_formatManager)
{
    setGain(defaultGain);
    setSpeed(defaultSpeed);
}

DJAudioPlayer::~DJAudioPlayer()
{
    transportSource.setSource(nullptr);
}


void DJAudioPlayer::prepareToPlay(int samplesPerBlockExpected, double sampleRate) 
{
    const juce::ScopedLock lock(audioLock);
    // Preparing the outer resampler at a non-unity ratio would also change the
    // transport's sample-rate correction, cancelling the selected speed.
    resampleSource.setResamplingRatio(1.0);
    resampleSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
    resampleSource.setResamplingRatio(speedRatio);
    peakLimiter.prepare(sampleRate);

    //START OF MY CODE
    recorder.prepare(sampleRate, 2);
    //END OF MY CODE
}

void DJAudioPlayer::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) 
{
    const juce::ScopedLock lock(audioLock);
    resampleSource.getNextAudioBlock(bufferToFill);

    // Rewind on the audio thread after the last block has been rendered. No
    // GUI timer or looping is needed, and Play always works after natural EOF.
    if (readerSource != nullptr && !transportSource.isPlaying()
        && transportSource.hasStreamFinished())
    {
        transportSource.setPosition(0.0);
        resampleSource.flushBuffers();
    }

    peakLimiter.process(bufferToFill);
    //START OF MY CODE
    recorder.writeAudioBlock(bufferToFill); 
    //END OF MY CODE
}

void DJAudioPlayer::releaseResources()
{
    const juce::ScopedLock lock(audioLock);
    resampleSource.releaseResources();
}

bool DJAudioPlayer::loadURL(const juce::URL& audioURL) 
{
    //pass the audioURL to the formatManager, which creates a reader suitable for this file format
    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(audioURL.createInputStream(false)));

    // Continue only if the audio file was loaded successfully
    if (reader != nullptr && reader->sampleRate > 0.0 && reader->lengthInSamples > 0)
    {
        const double sourceSampleRate = reader->sampleRate;
        // Create a source that reads audio data from reader.
        // true means that newSource owns reader and will delete it.
        std::unique_ptr <juce::AudioFormatReaderSource>
            newSource(new juce::AudioFormatReaderSource(reader.release(), true));

        stop();
        const juce::ScopedLock lock(audioLock);

        // Connect the reader source to the transport source
        transportSource.setSource(
            newSource.get(),    // Audio source to play
            0,                  // Read-ahead buffer size
            nullptr,            // No background read-ahead thread
            sourceSampleRate); // Sample rate of the audio file

        // pass the ownership of the smart pointer over to class scope varaible so that we can retain access to it 
        readerSource.reset(newSource.release());
        resampleSource.flushBuffers();
        return true; 
    }

    return false; 
}

void DJAudioPlayer::setGain(double gain) 
{
    if (!std::isfinite(gain) || gain < 0.0 || gain > maximumGain)
    {
        DBG("DJAudioPlayer::setGain gain should be between 0 and 1.5.");
    }
    else 
    {
        transportSource.setGain(static_cast<float>(gain));
    }
}

void DJAudioPlayer::setSpeed(double ratio) 
{
    if (!std::isfinite(ratio) || ratio < minimumSpeed || ratio > maximumSpeed)
    {
        DBG("DJAudioPlayer::setSpeed ratio should be between 0.25 and 3.0.");
    }
    else
    {
        const juce::ScopedLock lock(audioLock);
        speedRatio = ratio;
        resampleSource.setResamplingRatio(ratio);
    }
}


void DJAudioPlayer::setPosition(double posInSecs) 
{
    if (!std::isfinite(posInSecs))
        return;

    const juce::ScopedLock lock(audioLock);
    transportSource.setPosition(juce::jlimit(0.0, getLengthInSeconds(), posInSecs));
    // Discard buffered audio from the old position after Timeline/Hot Cue seeks.
    resampleSource.flushBuffers();
}


//get the relative position of the track and call the setPosition function 
void DJAudioPlayer::setPositionRelative(double pos) 
{
    if (!std::isfinite(pos) || pos < 0 || pos > 1)
    {
        DBG("DJAudioPlayer::setPositionRelative pos should be between 0 and 1.");
    }
    else 
    {
        double posInSecs = transportSource.getLengthInSeconds() * pos; 
        setPosition(posInSecs); 
    }
}

void DJAudioPlayer::start() 
{
    const juce::ScopedLock lock(audioLock);
    if (readerSource == nullptr)
        return;

    if (transportSource.hasStreamFinished())
        setPosition(0.0);

    transportSource.start();
}

void DJAudioPlayer::pause()
{
    const double pausedPosition = getCurrentPosition();
    // JUCE waits for the audio thread's fade-out block, so don't hold audioLock.
    transportSource.stop();
    setPosition(pausedPosition);
}

void DJAudioPlayer::stop() 
{
    transportSource.stop();
    setPosition(0.0);
}

double DJAudioPlayer::getPositionRelative() 
{
    double length = transportSource.getLengthInSeconds();

    if (length > 0.0)
    {
        return juce::jlimit(0.0, 1.0, getCurrentPosition() / length);
    }

    return 0.0;
}

//START OF MY CODE
double DJAudioPlayer::getCurrentPosition() 
{
    const juce::ScopedLock lock(audioLock);
    return juce::jlimit(0.0, getLengthInSeconds(), transportSource.getCurrentPosition());
}

double DJAudioPlayer::getLengthInSeconds()
{
    return transportSource.getLengthInSeconds();
}

bool DJAudioPlayer::startRecording(const juce::File& file) 
{
    //only allows recording when a track is playing 
    if (!transportSource.isPlaying())
    {
        return false;
    }

    return recorder.startRecording(file);
}

void DJAudioPlayer::stopRecording() 
{
    recorder.stopRecording(); 
}

bool DJAudioPlayer::isRecording() const 
{
    return recorder.isRecording(); 
}
//END OF MY CODE 
