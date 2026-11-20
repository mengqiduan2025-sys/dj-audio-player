/*
  ==============================================================================

    PlaylistComponent.cpp
    Created: 17 Aug 2026 7:45:48pm
    Author:  duanm

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PlaylistComponent.h"

//==============================================================================
PlaylistComponent::PlaylistComponent
    (MusicLibrary& _musicLibrary, 
        TrackLoadTarget& _deck1,
        TrackLoadTarget& _deck2) : 
        musicLibrary(_musicLibrary), 
        deck1(_deck1),
        deck2(_deck2)
{
    //START OF ADAPTED CODE
    //I adpted the table structure in the course by adding more columns 
    tableComponent.getHeader().addColumn("Title", 1, 200); 
    tableComponent.getHeader().addColumn("Artist", 2, 100);
    tableComponent.getHeader().addColumn("Album", 3, 100);
    tableComponent.getHeader().addColumn("Duration", 4, 100);
    tableComponent.getHeader().addColumn("Deck 1", 5, 100);
    tableComponent.getHeader().addColumn("Deck 2", 6, 100);
    tableComponent.getHeader().addColumn("Remove", 7, 100);
    //END OF ADAPTED CODE

  
    tableComponent.setModel(this); 
    addAndMakeVisible(tableComponent);

    //START OF MY CODE

    addAndMakeVisible(addTracksButton);
    
    addTracksButton.addListener(this);

    //Register a change listern to music library, for repainting the table
    musicLibrary.addChangeListener(this);

    //END OF MY CODE 
}

PlaylistComponent::~PlaylistComponent()
{
    tableComponent.setModel(nullptr);

    //START OF MY CODE 
    musicLibrary.removeChangeListener(this);
    //END OF MY CODE 
}

void PlaylistComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));   

    g.setColour (juce::Colours::grey);
    g.drawRect (getLocalBounds(), 1);   

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("PlaylistComponent", getLocalBounds(),
                juce::Justification::centred, true);   
}

void PlaylistComponent::resized()
{
    //START OF MY CODE 
    addTracksButton.setBounds(0, 0, getWidth()/4, getHeight() / 4); 
    //END OF MY CODE 

    tableComponent.setBounds(0,getHeight() / 4, getWidth(), getHeight()- getHeight() / 4);
}

//START OF ADAPTED CODE 
//I adapted the getNumRows and paintRowBackground functions from the course demonstrations 
int PlaylistComponent::getNumRows()
{
    //retrieve the number of tracks in the music library 
    return musicLibrary.getNumTracks();
}


void PlaylistComponent::paintRowBackground(juce::Graphics& g,
    int rowNumber,
    int width,
    int height,
    bool rowIsSelected)
{
    if (rowIsSelected) 
    {
        g.fillAll(juce::Colours::aliceblue);
    }
    else {
        g.fillAll(juce::Colours::white);
    }
}
//END OF ADAPTED CPDE 

//START OF MY CODE 
juce::String PlaylistComponent::formatDuration(double duration) 
{
    int duration_in_seconds = static_cast<int>(duration);
    int minutes = duration_in_seconds / 60;
    int seconds = duration_in_seconds % 60;

    juce::String timeText;
    timeText << minutes << ":";

    if (seconds < 10)
    {
        timeText << "0";
    }

    timeText << seconds;

    return timeText;
}
//END OF MY CODE 


// START OF ADAPTED CODE 
// I adapted the paintCell function from the course demonstrations 
// draw the column 1-4 with title, artist, album, and duration using the data retrieved from music library
void PlaylistComponent::paintCell(juce::Graphics& g,
    int rowNumber,
    int columnId,
    int width,
    int height,
    bool rowIsSelected) 
{
    const Track* track = musicLibrary.getTrack(rowNumber);
    if (track == nullptr)
    {
        return;
    }
    
    if (columnId == 1)
    {
        g.drawText(track->getTitle(), 
            2,
            0,
            width - 4,
            height,
            juce::Justification::centredLeft,
            true);
    }
    else if (columnId == 2)
    {
        g.drawText(track->getArtist(), 
            2,
            0,
            width - 4,
            height,
            juce::Justification::centredLeft,
            true);
    }
    else if (columnId == 3)
    {
        g.drawText(track->getAlbum(), 
            2,
            0,
            width - 4,
            height,
            juce::Justification::centredLeft,
            true);
    }
    else if (columnId == 4) 
    {
        g.drawText(formatDuration(track->getDuration()), 
            2,
            0,
            width - 4,
            height,
            juce::Justification::centredLeft,
            true);
    }
}
// END OF ADAPTED CODE 

// START OF ADAPTED CODE 
// The refreshComponentForCell function was adapted from the course by 
// adding the "load to deck1", "load to deck 2", and "remove track" buttons in column 5,6,and 7 
juce::Component* PlaylistComponent::refreshComponentForCell(int rowNumber,
                              int columnId,
                              bool isRowSelected,
                              Component* existingComponentToUpdate)
{   
    const Track* track = musicLibrary.getTrack(rowNumber);
    if (track != nullptr) 
    {
        if (columnId == 5)
        {
            if (existingComponentToUpdate == nullptr)
            {
                juce::TextButton* btn = new juce::TextButton{ "load" };

                btn->addListener(this);

                existingComponentToUpdate = btn;
            }
            //set each button a pair of component properties to indicate action and trackID
            existingComponentToUpdate->getProperties().set("trackID",
                track->getTrackID());

            existingComponentToUpdate->getProperties().set("action",
                "load_to_deck1"); 
        }

        else if (columnId == 6)
        {
            if (existingComponentToUpdate == nullptr)
            {
                juce::TextButton* btn = new juce::TextButton{ "load" };

                btn->addListener(this);

                existingComponentToUpdate = btn;
            }
            
            existingComponentToUpdate->getProperties().set("trackID",
                track->getTrackID());

            existingComponentToUpdate->getProperties().set("action",
                "load_to_deck2");
        }

        else if (columnId == 7)
        {
            if (existingComponentToUpdate == nullptr)
            {
                juce::TextButton* btn = new juce::TextButton{ "remove" };

                btn->addListener(this);

                existingComponentToUpdate = btn;
            }

            existingComponentToUpdate->getProperties().set("trackID",
                track->getTrackID());

            existingComponentToUpdate->getProperties().set("action",
                "remove");
        }
    }

    return existingComponentToUpdate;
}
//END OF ADAPTED CODE 

// START OF MY CODE 
void PlaylistComponent::changeListenerCallback(
    juce::ChangeBroadcaster* source)
    {
        //if a track is added to or removed from the music library 
        //notify the tableComponent and update table display 
        if (source == &musicLibrary)
        {
            tableComponent.updateContent();
            tableComponent.repaint();
        }
    }
// END OF MY CODE 



// START OF ADAPTED CODE 
void PlaylistComponent::buttonClicked(juce::Button* button) 
{
    // from source[3] : https://docs.juce.com/master/classjuce_1_1FileChooser.html on filechooser
    if (button == &addTracksButton)
    {
        fileChooser =
            std::make_unique<juce::FileChooser>("Select an audio file...");

        auto chooserflags =
            juce::FileBrowserComponent::openMode
            | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::canSelectMultipleItems;

        fileChooser->launchAsync
        (
            chooserflags,
            [this](const juce::FileChooser& chooser)
            {
                juce::Array <juce::File> selectedFiles = chooser.getResults();
                int failedCount = 0;
                for (const juce::File& file : selectedFiles)
                {
                    if (!musicLibrary.addTrack(file)) 
                    {
                        ++failedCount;
                    }
                }
                if (failedCount > 0)
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "Track Import",
                        juce::String(failedCount) +
                        " track(s) could not be added.");
                }
            }
        );
    }
    //END OF ADAPTED CODE 
    // START OF MY CODE 
    else
    {
        //retrive the button properties to identify which button is clicked 
        juce::String trackID =
            button->getProperties()["trackID"].toString();
        juce::String action =
            button->getProperties()["action"].toString();

        const Track* track = musicLibrary.getTrack(trackID);

        //in case the track is no longer available in the music library
        if ( track == nullptr)
        {
            return;
        }

        if (action == "load_to_deck1") 
        {
            juce::File file{ track->getFilepath()};
            deck1.loadTrack(file);
        }
        else if (action == "load_to_deck2") 
        {
            juce::File file{ track->getFilepath() };

            deck2.loadTrack(file);
        }
        else if (action == "remove") 
        {
            musicLibrary.removeTrack(trackID); 
        }
    }
}
// END OF MY CODE 

// START OF ADAPTED CODE 
// The file drag and drop code is adapted from course demonstration of drag and drop functions 
bool PlaylistComponent::isInterestedInFileDrag(const juce::StringArray& files) 
{
    return true;
}

void PlaylistComponent::filesDropped(const juce::StringArray& files, int x, int y) 
{
    if (files.size() >= 1)
    {
        for (const juce::String& path : files)
        {
            juce::File file{ path };
            musicLibrary.addTrack(file);
        }
    }
}
// END OF ADAPTED CODE 