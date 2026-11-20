/*
  ==============================================================================

    DeckGUI.cpp
    Created: 5 Aug 2026 1:00:24pm
    Author:  duanm

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DeckGUI.h"

//==============================================================================

DeckGUI::DeckGUI(DJAudioPlayer* _player, 
                juce::AudioFormatManager& formatManagerToUse,
                juce::AudioThumbnailCache& cacheToUse,
                MusicLibrary& _musicLibrary,
                const juce::String& deckName)
                : player(_player), 
                  waveformDisplay(formatManagerToUse, cacheToUse),
                  musicLibrary(_musicLibrary)
                
{
    // AI-assisted portfolio update: explicit transport controls and numeric presets.
    addAndMakeVisible(deckLabel);
    deckLabel.setText(deckName, juce::dontSendNotification);
    deckLabel.setFont(juce::FontOptions(17.0f, juce::Font::bold));

    addAndMakeVisible(playButton);
    addAndMakeVisible(pauseButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(loadButton);

    addAndMakeVisible(volSlider);
    addAndMakeVisible(volumeLabel);
    volumeLabel.setText("Volume", juce::dontSendNotification);

    addAndMakeVisible(speedSlider);
    addAndMakeVisible(speedLabel);
    speedLabel.setText("Speed", juce::dontSendNotification);

    playButton.addListener(this);
    pauseButton.addListener(this);
    stopButton.addListener(this);
    loadButton.addListener(this);

    volSlider.addListener(this);
    volSlider.setRange(0.0, DJAudioPlayer::maximumGain, 0.01);
    volSlider.setTextBoxStyle(juce::Slider::TextBoxRight, true, 72, 22);
    volSlider.textFromValueFunction = [](double value)
    {
        return juce::String(juce::roundToInt(value * 100.0)) + "%";
    };
    volSlider.setDoubleClickReturnValue(true, DJAudioPlayer::defaultGain);

    speedSlider.addListener(this);
    speedSlider.setRange(DJAudioPlayer::minimumSpeed, DJAudioPlayer::maximumSpeed, 0.01);
    speedSlider.setTextBoxStyle(juce::Slider::TextBoxRight, true, 72, 22);
    speedSlider.textFromValueFunction = [](double value)
    {
        return juce::String(value, 2) + juce::String::fromUTF8("\xc3\x97");
    };
    speedSlider.setDoubleClickReturnValue(true, DJAudioPlayer::defaultSpeed);

    for (size_t index = 0; index < volumePresetButtons.size(); ++index)
    {
        auto& volumeButton = volumePresetButtons[index];
        volumeButton.setButtonText(volSlider.textFromValueFunction(volumePresets[index]));
        volumeButton.onClick = [this, index]
        {
            volSlider.setValue(volumePresets[index], juce::sendNotificationSync);
        };
        addAndMakeVisible(volumeButton);

        auto& speedButton = speedPresetButtons[index];
        speedButton.setButtonText(speedSlider.textFromValueFunction(speedPresets[index]));
        speedButton.onClick = [this, index]
        {
            speedSlider.setValue(speedPresets[index], juce::sendNotificationSync);
        };
        addAndMakeVisible(speedButton);
    }

    // Send synchronously so displayed values and the audio engine agree on startup.
    volSlider.setValue(DJAudioPlayer::defaultGain, juce::sendNotificationSync);
    speedSlider.setValue(DJAudioPlayer::defaultSpeed, juce::sendNotificationSync);
    updatePresetButtons();

    addAndMakeVisible(waveformDisplay);

    // START OF MY CODE
    addAndMakeVisible(posSlider);

    posSlider.setTextBoxStyle(
        juce::Slider::NoTextBox,
        false,
        0,
        0);

    addAndMakeVisible(posLabel);
    posLabel.setText("Timeline", juce::dontSendNotification);

    posSlider.addListener(this);
    posSlider.setRange(0.0, 1.0);

    addAndMakeVisible(trackTitleLabel); 
    trackTitleLabel.setText("No track loaded", juce::dontSendNotification);

    addAndMakeVisible(setCueButton);
    addAndMakeVisible(clearCueButton);
    addAndMakeVisible(clearAllButton);

    setCueButton.addListener(this); 
    clearCueButton.addListener(this);
    clearAllButton.addListener(this); 

    //hot cue control buttons are disabled by default 
    setCueButton.setEnabled(false);
    clearCueButton.setEnabled(false);
    clearAllButton.setEnabled(false);

    for (unsigned int buttonIndex=0; buttonIndex < hotCueButtons.size(); ++buttonIndex)
    {
        hotCueButtons[buttonIndex].setButtonText("C"+juce::String(buttonIndex + 1));
        addAndMakeVisible(hotCueButtons[buttonIndex]); 
        hotCueButtons[buttonIndex].addListener(this); 

        //hot cue buttons are disabled by default 
        hotCueButtons[buttonIndex].setEnabled(false);
    }

    // Register as a listener to MusicLibrary so the hot cue UI can respond
    // when track or hot cue state changes.
    musicLibrary.addChangeListener(this);

    
    // END OF MY CODE

    updatePlaybackPosition();
    startTimerHz(30);
}

DeckGUI::~DeckGUI()
{
    stopTimer(); 
    //MY CODE: remove the change listener when DeckGUI object is destroyed
    musicLibrary.removeChangeListener(this);
}

void DeckGUI::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));   

    g.setColour (juce::Colours::grey);
    g.drawRect (getLocalBounds(), 1);  
}

void DeckGUI::resized()
{
    // Keep the original two-deck arrangement and control order. Dedicated rows
    // prevent the track title from overlapping the waveform.
    const auto bounds = getLocalBounds().reduced(6);
    const int rowHeight = bounds.getHeight() / 14;
    auto row = [&bounds, rowHeight](int index, int count = 1)
    {
        return juce::Rectangle<int>(bounds.getX(), bounds.getY() + index * rowHeight,
                                    bounds.getWidth(), rowHeight * count).reduced(0, 1);
    };

    auto heading = row(0);
    deckLabel.setBounds(heading.removeFromLeft(85));
    trackTitleLabel.setJustificationType(juce::Justification::centredRight);
    trackTitleLabel.setBounds(heading);

    auto transport = row(1);
    const int buttonWidth = transport.getWidth() / 4;
    for (auto* button : { &playButton, &pauseButton, &stopButton, &loadButton })
        button->setBounds(transport.removeFromLeft(buttonWidth).reduced(2, 0));

    waveformDisplay.setBounds(row(2, 3));

    auto volumeRow = row(5);
    volumeLabel.setBounds(volumeRow.removeFromLeft(volumeRow.getWidth() / 4));
    const int presetWidth = volumeRow.getWidth() / 3;
    for (auto& button : volumePresetButtons)
        button.setBounds(volumeRow.removeFromLeft(presetWidth).reduced(2, 0));
    volSlider.setBounds(row(6));

    auto speedRow = row(7);
    speedLabel.setBounds(speedRow.removeFromLeft(speedRow.getWidth() / 4));
    for (auto& button : speedPresetButtons)
        button.setBounds(speedRow.removeFromLeft(presetWidth).reduced(2, 0));
    speedSlider.setBounds(row(8));

    posLabel.setBounds(row(9));
    posSlider.setBounds(row(10));

    auto cues = row(11);
    const int cueWidth = cues.getWidth() / 3;
    for (auto* button : { &setCueButton, &clearCueButton, &clearAllButton })
        button->setBounds(cues.removeFromLeft(cueWidth).reduced(2, 0));

    const int hotCueWidth = bounds.getWidth() / 4;
    for (size_t index = 0; index < hotCueButtons.size(); ++index)
        hotCueButtons[index].setBounds(row(12 + static_cast<int>(index / 4))
            .withX(bounds.getX() + static_cast<int>(index % 4) * hotCueWidth)
            .withWidth(hotCueWidth).reduced(2, 0));
}
//END OF ADAPTED CODE 

//START OF MY CODE

const Track* DeckGUI::getCurrentTrack() const 
{
    if (currentTrackID.isEmpty()) {
        return nullptr; 
    }

    return musicLibrary.getTrack(currentTrackID);
}

juce::String DeckGUI::formatTime(double positionInSeconds)
{
    int totalSeconds = static_cast<int>(positionInSeconds);
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;

    juce::String timeText;
    timeText << minutes << ":";

    if (seconds < 10)
    {
        timeText << "0";
    }

    timeText << seconds;

    return timeText;
}
// END OF MY CODE

void DeckGUI::buttonClicked(juce::Button* button)
{
    //AudioPLayer buttons 
     if (button == &playButton) {
         player -> start();
         updatePlaybackPosition();
     }
     if (button == &pauseButton) {
         player->pause();
         updatePlaybackPosition();
     }
     if (button == &stopButton) {
         player -> stop();
         updatePlaybackPosition();
     }
     // START OF CODE WITH EXTERNAL REFERENCE[3]
     // I adpated the file choosing code from the source to the DJApplication 
     // SOURCE[3]: https://docs.juce.com/master/classjuce_1_1FileChooser.html
     if (button == &loadButton)
     {
         fileChooser =
             std::make_unique<juce::FileChooser>("Select an audio file...");

         auto chooserflags =
             juce::FileBrowserComponent::openMode
             | juce::FileBrowserComponent::canSelectFiles;

         fileChooser->launchAsync
         (
             chooserflags,
             [this](const juce::FileChooser& chooser)
             {
                 juce::File selectedFile = chooser.getResult();
                 loadTrack(selectedFile); 
             }
         );
     }
     //END OF CODE WITH EXTERNAL REFERENCE[3]

     //START OF MY CODE 
     //Hot cue control buttons 
     if (button == &setCueButton || button == &clearCueButton || button == &clearAllButton)
     {
         if (currentTrackID.isEmpty())
         {
             return;
         }
         if (button == &setCueButton) 
         {
            currentCueMode = cueMode::set; 
            //refresh UI once entering the set cue mode, so that set cue button displays "select cue"
            refreshHotCueButtons();
         }
         if (button == &clearCueButton)
         {
             currentCueMode = cueMode::clear;
             //refresh UI once entering the clear cue mode, so that only assigned cues can be selected   
             refreshHotCueButtons();
         }
         if (button == &clearAllButton)
         {
             if (musicLibrary.clearAllHotCues(currentTrackID))
             {
                 currentCueMode = cueMode::normal;
                 //refresh UI once the clear all operation is done 
                 refreshHotCueButtons();
             }
         }
     }

     //Hot cue buttons 
     for (int cueIndex = 0;
         cueIndex < static_cast<int>(hotCueButtons.size());
         ++cueIndex) 
     {
         if (button == &hotCueButtons[cueIndex]) 
         {
             const Track* track = getCurrentTrack();

             if (track == nullptr)
             {
                 return;
             }
             //if an assigned cue is selected in normal mode, the playhead will jump to the cue position
             if (currentCueMode == cueMode::normal) 
             {
                 if (track->isHotCueAssigned(cueIndex)) 
                 {
                     player->setPosition(track->getHotCuePosition(cueIndex)); 
                     updatePlaybackPosition();
                     break; 
                 }
                 else {
                     return; 
                 }
             } 
             //if a cue is selected in set mode, the cue position will be updated with the current playhead position 
             else if (currentCueMode == cueMode::set)
             {
                 if (musicLibrary.setHotCue(currentTrackID, cueIndex, player->getCurrentPosition())) 
                 {
                     setCueButton.setButtonText("SET CUE"); 
                     currentCueMode = cueMode::normal;
                     refreshHotCueButtons();
                     break; 
                 }
                 else {
                     return; 
                 }
                 
             }
             //if an assigned cue is selected in the clear mode, the cue position will be cleared. 
             else if (currentCueMode == cueMode::clear)
             { 
                 if (musicLibrary.clearHotCue(currentTrackID, cueIndex)) {
                     currentCueMode = cueMode::normal;
                     refreshHotCueButtons();
                     break; 
                 }
                 else {
                     return; 
                 }
             }
         }
     }
}

void DeckGUI::refreshHotCueButtons() 
{
    setCueButton.setButtonText(currentCueMode == cueMode::set ? "SELECT CUE" : "SET CUE");
    const Track* track = getCurrentTrack();

    //if track is not found in the music library, disable all cue-related buttons
    if (track == nullptr)
    {
        for (int cueIndex = 0;
            cueIndex < static_cast<int>(hotCueButtons.size());
            ++cueIndex) 
        {
            hotCueButtons[cueIndex].setButtonText("C" + juce::String(cueIndex+ 1)); 
            hotCueButtons[cueIndex].setEnabled(false);
        }

        setCueButton.setEnabled(false); 
        clearCueButton.setEnabled(false);
        clearAllButton.setEnabled(false); 

        return;
    }

    //if the track is found in the library,enable cue control buttons 
    setCueButton.setEnabled(true);
    clearCueButton.setEnabled(true);
    clearAllButton.setEnabled(true);

    //SET CUE button should display "SELECT CUE" in set mode 
    if (currentCueMode == cueMode::set)
    {
        setCueButton.setButtonText("SELECT CUE");
    }
    else
    {
        setCueButton.setButtonText("SET CUE");
    }

    for (int cueIndex = 0;
        cueIndex < static_cast<int>(hotCueButtons.size());
        ++cueIndex) 
    {
        //in the clear button mode, only assigned cues are enabled  
        if (currentCueMode == cueMode::clear)
        {
            hotCueButtons[cueIndex].setEnabled(track->isHotCueAssigned(cueIndex));
        }
        else
        {
            //in the normal and set modes, all cue buttons shoule be enabled 
            hotCueButtons[cueIndex].setEnabled(true);
        }
        //assigned and unassigned buttons display
        if (!track->isHotCueAssigned(cueIndex))
        {
            hotCueButtons[cueIndex].setButtonText("C" + juce::String(cueIndex+1) +" "+ "--:--");
        }
        else {
            double cueValue = track->getHotCuePosition(cueIndex);
            hotCueButtons[cueIndex].setButtonText("C" + juce::String(cueIndex+1) + " " + formatTime(cueValue));
        }
    }
}
//END OF MY CODE


void DeckGUI::sliderValueChanged(juce::Slider * slider)
{
    if (slider == &volSlider)
    {
        player->setGain(slider->getValue());
        updatePresetButtons();
    }
    else if (slider == &speedSlider)
    {
        player->setSpeed(slider->getValue());
        updatePresetButtons();
    }
    else if (slider == &posSlider)
    {
        player->setPositionRelative(slider->getValue());
        updatePlaybackPosition();
    }
}


bool DeckGUI::isInterestedInFileDrag(const juce::StringArray& files)
{
    return true;
}


void DeckGUI::filesDropped(const juce::StringArray& files, int x, int y)
{
    if (files.size() == 1) 
    {
        loadTrack(juce::File{ files[0] }); 
    }
}

//START OF MY CODE
void DeckGUI::loadTrack(const juce::File& file) 
{
    if (!file.existsAsFile()) 
    {
        DBG("DeckGUI::loadTrack - file does not exist");
        return; 
    }

    if (!player->loadURL(juce::URL{ file }))
    {
        DBG("DeckGUI::loadTrack - unsupported or unreadable audio file");

        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon, "Track Loading Failed",
            "The selected audio file could not be loaded."
            );

        return;
    }

    waveformDisplay.loadURL(juce::URL{ file });

    currentCueMode = cueMode::normal;

    const Track* track = musicLibrary.getTrackByFile(file);

    //if the loaded file belongs to the music library,get the current trackID for retrieving hot cue data, 
    //otherwise, keep the current trackID empty 
    if (track != nullptr)
    {
        currentTrackID = track->getTrackID();
        //display the track title 
        trackTitleLabel.setText(track->getTitle(), juce::dontSendNotification);
    }
    else
    {
        //display the file name if the track does not belong to the music library
        trackTitleLabel.setText(file.getFileNameWithoutExtension(), juce::dontSendNotification);
        currentTrackID.clear();
    }
    //refresh UI when loading a audio file to the deck, hot cue buttons 
    // are enabled only when the file belongs to the Music Library.
    refreshHotCueButtons();
    updatePlaybackPosition();
}

void DeckGUI::changeListenerCallback(
    juce::ChangeBroadcaster* source)
{
    //if the audio file has been removed from Music Library, 
    //clear the current track id and reset the cue mode; 
    // otherwise refresh the UI to reflect updated cue data.
    if (source == &musicLibrary)
    {
        if (getCurrentTrack() == nullptr)
        {
            currentTrackID.clear();
            currentCueMode = cueMode::normal;
        }
        refreshHotCueButtons();
    }
}
//END OF MY CODE 

void DeckGUI::timerCallback() 
{
    updatePlaybackPosition();
}

void DeckGUI::updatePlaybackPosition()
{
    const double position = player->getCurrentPosition();
    const double duration = player->getLengthInSeconds();
    const double relative = duration > 0.0 ? juce::jlimit(0.0, 1.0, position / duration) : 0.0;

    waveformDisplay.setPlaybackPosition(position, duration);
    posLabel.setText("Timeline  " + formatTime(position) + " / " + formatTime(duration),
                     juce::dontSendNotification);
    if (!posSlider.isMouseButtonDown())
        posSlider.setValue(relative, juce::dontSendNotification);

    const bool loaded = duration > 0.0;
    playButton.setEnabled(loaded && !player->isPlaying());
    pauseButton.setEnabled(loaded && player->isPlaying());
    stopButton.setEnabled(loaded);
    posSlider.setEnabled(loaded);
}

void DeckGUI::updatePresetButtons()
{
    for (size_t index = 0; index < volumePresetButtons.size(); ++index)
    {
        volumePresetButtons[index].setToggleState(
            juce::approximatelyEqual(volSlider.getValue(), volumePresets[index]),
            juce::dontSendNotification);
        speedPresetButtons[index].setToggleState(
            juce::approximatelyEqual(speedSlider.getValue(), speedPresets[index]),
            juce::dontSendNotification);
    }
}
