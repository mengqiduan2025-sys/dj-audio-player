/*
  ==============================================================================

    AudioRecorder.cpp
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

  ==============================================================================
*/


#include "AudioRecorder.h"

AudioRecorder::AudioRecorder() 
{
    backgroundThread.startThread();
}

AudioRecorder::~AudioRecorder() 
{
    stopRecording(); 
    backgroundThread.stopThread(1000); 
}

void AudioRecorder::prepare(double sampleRate, int numberOfChannels)
{
    if (sampleRate > 0.0 && numberOfChannels > 0) 
    {
        this->sampleRate = sampleRate;
        this->numberOfChannels = numberOfChannels;
    }

    channelPointers.resize(numberOfChannels);
}


bool AudioRecorder::startRecording(const juce::File& file) 
{
    stopRecording();

    if (sampleRate <= 0.0 || numberOfChannels <= 0) 
    {
        return false; 
    }

    // Create an OutputStream to write to our destination file.
    file.deleteFile();

    if (std::unique_ptr<juce::OutputStream> fileStream{ file.createOutputStream() })
    {
        // create a WAV writer object that writes to our output stream.
        juce::WavAudioFormat wavFormat;

        using Opts = juce::AudioFormatWriterOptions;

        if (auto writer = wavFormat.createWriterFor(fileStream, Opts{}.withSampleRate(sampleRate)
            .withNumChannels(numberOfChannels)
            .withBitsPerSample(16)))
        {
            // create one of these helper objects which will act as a FIFO buffer, and will
            // write the data to disk on our background thread.
            threadedWriter.reset(new juce::AudioFormatWriter::ThreadedWriter(writer.release(), backgroundThread, 32768));

            // swap over our active writer pointer so that the audio callback will start using it..
            const juce::ScopedLock sl(writerLock);
            activeWriter = threadedWriter.get();

            return true; 
        }
    }

    return false; 
}

void AudioRecorder::stopRecording()
{
    // clear this pointer to stop the audio callback from using our writer object..
    {
        const juce::ScopedLock sl(writerLock);
        activeWriter = nullptr;
    }

    // delete the writer object
    threadedWriter.reset();
}


bool AudioRecorder::isRecording() const 
{
    return activeWriter.load() != nullptr;
}


void AudioRecorder::writeAudioBlock(const juce::AudioSourceChannelInfo& buffer) 
{
    //validation 
    if (buffer.buffer == nullptr) 
    {
        return; 
    }

    const int availableChannels = buffer.buffer->getNumChannels();

    if (availableChannels < numberOfChannels
        || numberOfChannels <= 0
        || buffer.numSamples <= 0
        || buffer.startSample < 0
        || buffer.startSample + buffer.numSamples > buffer.buffer->getNumSamples())
    {
        return; 
    }

    //update channel pointers 
    for (int i = 0; i < numberOfChannels; ++i)
    {
        channelPointers[i] = (buffer.buffer->getReadPointer(i, buffer.startSample));
    }

    //lock writer access in this scope 
    const juce::ScopedLock sl(writerLock);

    
    // if activeWriter exists， 
    auto* writer = activeWriter.load();

    if (writer != nullptr)
    {
        writer->write(channelPointers.data(), buffer.numSamples);
    }
}
//END OF CODE WITH EXTERNAL REFERENCE[1] 