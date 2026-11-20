// Code authorship: this class is based on the CM2005 course demonstrations.
// My revisions are marked as "my code"
// Any external or permitted AI assistance is identified separately where applicable.


#include "MainComponent.h"


//==============================================================================
MainComponent::MainComponent(): 
                                // START OF CODE WITH AI ASSITANCE (in explanatory language, code written by myself)
                                // Chatgpt prompt and response doncumented[1]
                                // Build a project-relative path to Data/library.csv using the
                                // source file location. The same method was used in creating the path to sampler.csv. 
                                libraryFile(juce::File{ __FILE__ }
                                .getParentDirectory()
                                .getParentDirectory()
                                .getChildFile("Data")
                                .getChildFile("library.csv")),
                                samplerFile(
                                    juce::File{ __FILE__ }
                                    .getParentDirectory()
                                    .getParentDirectory()
                                    .getChildFile("Data")
                                    .getChildFile("sampler.csv")
                                ),
                                musicLibrary(formatManager, libraryFile),
                                loopSampler(formatManager, samplerFile)
                                // END OF CODE WITH AI ASSITANCE 

{
    setSize (1000, 850);

    // AI-assisted portfolio update: the mixer owns preparation/release of its
    // inputs. Register once, before opening the device, to avoid double prepare.
    mixerSource.addInputSource(&player1, false);
    mixerSource.addInputSource(&player2, false);

    // Some platforms require permissions to open input channels so request that here
    if (juce::RuntimePermissions::isRequired (juce::RuntimePermissions::recordAudio)
        && ! juce::RuntimePermissions::isGranted (juce::RuntimePermissions::recordAudio))
    {
        //MY CODE: modified the input channel number to 1
        juce::RuntimePermissions::request (juce::RuntimePermissions::recordAudio,
                                           [&] (bool granted) { setAudioChannels (granted ? 1 : 0, 2); });
    }
    else
    {
        // MY CODE: modified the input channel number to 1
        // 1 input channel for microphone recording and 2 output channels for playback 
        setAudioChannels (1, 2);
    }

    addAndMakeVisible(deckGUI1);
    addAndMakeVisible(deckGUI2); 

    addAndMakeVisible(playlistComponent); 

    //MY CODE
    addAndMakeVisible(loopSamplerComponent);

    // Register the basic audio file formats, such as MP3 and WAV
    formatManager.registerBasicFormats(); 

    //MY CODE 
    //load CSV files after the basic formats are registered 
    musicLibrary.loadLibraryFromCSV();
    loopSampler.loadSamplerFromCSV();
  
}

MainComponent::~MainComponent()
{
    // This shuts down the audio device and clears the audio source.
    shutdownAudio();
    mixerSource.removeAllInputs();
}

//==============================================================================
// sets up anything we need in order to be able to then generate audio
void MainComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    mixerSource.prepareToPlay(samplesPerBlockExpected, sampleRate); 
    masterLimiter.prepare(sampleRate);

    micRecorder.prepare(sampleRate, 1); 

}

// being called automatically periodically to to supply audio blocks to the system.
void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    //MY CODE 
    //put mic recording before mixersource 
    micRecorder.writeAudioBlock(bufferToFill);

    mixerSource.getNextAudioBlock(bufferToFill); 
    // Each deck is protected before its own WAV recording; the summed signal
    // needs a separate limiter because two safe decks can still overload output.
    masterLimiter.process(bufferToFill);
}

// this function gets called when the audio is shut down 
void MainComponent::releaseResources()
{
    mixerSource.releaseResources();
}

//==============================================================================
void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    deckGUI1.setBounds(0, 0, getWidth()/2, getHeight()*0.5); 
    deckGUI2.setBounds(getWidth()/2, 0, getWidth() / 2, getHeight()*0.5);
    playlistComponent.setBounds(0, getHeight()*0.5, getWidth(), getHeight()*0.25);

    //MY CODE 
    loopSamplerComponent.setBounds(0, getHeight() * 0.75, getWidth(), getHeight() * 0.25); 
}




