/*
  ==============================================================================

    PlaylistComponent.h
    Created: 17 Aug 2026 7:45:48pm
    Author:  duanm

    Code authorship:
    - Unmarked implementation is based on the CM2005 course demonstrations.
    - Sections marked "MY CODE" identify implementation code I wrote independently.
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/

#pragma once

#include "JuceHeader.h"
#include <vector>
#include <string>
//START OF MY CODE
#include "MusicLibrary.h"
#include "TrackLoadTarget.h"
//END OF MY CODE 

//==============================================================================
/*
*/
class PlaylistComponent  : public juce::Component,
                           public juce::TableListBoxModel,
                           public juce::Button::Listener,
                           public juce::ChangeListener,
                           public juce::FileDragAndDropTarget
{
public:
    /**
     * Creates the PlaylistComponent and configures the playlist table.
     *
     * Inputs: musicLibrary - the MusicLibrary that stores and manages track data;
     *         deck1 - target used to load tracks onto Deck 1;
     *         deck2 - target used to load tracks onto Deck 2.
     * Outputs: none.
     */
    PlaylistComponent(MusicLibrary& musicLibrary, TrackLoadTarget& deck1, TrackLoadTarget& deck2);

    /**
     * Destroys the PlaylistComponent and releases any resources owned by it.
     *
     * Inputs: None.
     * Output: None.
     */
    ~PlaylistComponent() override;

    /**
     * Draws the background and other visual elements of the PlaylistComponent.
     *
     * Input:
     * - g: the Graphics object used to draw onto this component.
     *
     * Output: None.
     */
    void paint (juce::Graphics& g) override;

    /**
     * Positions and resizes the child components when the PlaylistComponent
     * is created or its size changes.
     *
     * Inputs: None.
     * Output: None.
     */
    void resized() override;

    /**The below three functions are pure virtual functions of the TableListBoxModel Class, 
    which is used by a TableListBox as the data model for the table's contents*/

    /**
     * Returns the number of rows that should be displayed in the playlist table.
     *
     * Inputs: None.
     * Output: The number of tracks currently represented by the table model.
     */
    int getNumRows() override; 

    /**
     * Draws the background of a row in the playlist table.
     *
     * Inputs:
     * - g: the Graphics object used for drawing.
     * - rowNumber: the index of the row being drawn.
     * - width: the width of the row.
     * - height: the height of the row.
     * - rowIsSelected: indicates whether the row is currently selected.
     *
     * Output: None.
     */
    void paintRowBackground(juce::Graphics& g, 
                            int rowNumber, 
                            int width, 
                            int height, 
                            bool rowIsSelected) override; 

    /**
     * Draws the contents of an individual cell in the playlist table.
     *
     * Inputs:
     * - g: the Graphics object used for drawing.
     * - rowNumber: the index of the row containing the cell.
     * - columnId: identifies which table column is being drawn.
     * - width: the width of the cell.
     * - height: the height of the cell.
     * - rowIsSelected: indicates whether the row is currently selected.
     *
     * Output: None.
     */
    void paintCell(juce::Graphics& g, 
                   int rowNumber, 
                   int columnId, 
                   int width, 
                   int height, 
                   bool rowIsSelected) override; 

    /**
     * Creates or updates a Component used inside a table cell.
     * This is used for interactive cell contents such as buttons.
     *
     * Inputs:
     * - rowNumber: the index of the row containing the cell.
     * - columnId: identifies which table column requires the component.
     * - isRowSelected: indicates whether the row is currently selected.
     * - existingComponentToUpdate: an existing cell component that can be
     *   reused, or nullptr if a new component must be created.
     *
     * Output:
     * - A pointer to the Component that should be displayed in the cell.
     */
    Component* refreshComponentForCell(int rowNumber, 
                                       int columnId, 
                                       bool isRowSelected, 
                                       Component* existingComponentToUpdate) override; 
    /**
     * Responds when a button owned by the PlaylistComponent is clicked.
     *
     * Input:
     * - button: pointer to the Button that generated the click event.
     *
     * Output: None.
     */
    void buttonClicked(juce::Button* button) override; 

    // START OF MY CODE

    /** Helper formatting function to convert double to minutes:seconds for playlist table duration display 
    * Inputs: duration in seconds; 
    * Outputs: timetext in the form of minutes:seconds; 
    */
    juce::String formatDuration(double duration);

    /**
     * Responds to change notifications from the MusicLibrary and refreshes
     * the playlist table to display the latest library state.
     *
     * Input:
     * - source: pointer to the ChangeBroadcaster that sent the notification.
     *
     * Output: None.
     */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    /**
     * Determines whether the DeckGUI is interested in files being dragged over it.
     *
     * Input:
     * - files: array containing the paths of the dragged files.
     *
     * Output:
     * - true if the dragged files can be handled by the DeckGUI.
     */
    bool isInterestedInFileDrag(const juce::StringArray& files) override;

    /**
     * Handles files dropped onto the DeckGUI and attempts to load a valid audio file.
     *
     * Inputs:
     * - files: array containing the paths of the dropped files.
     * - x: horizontal drop position within the component.
     * - y: vertical drop position within the component.
     *
     * Output: none.
     */
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    // END OF MY CODE 

private:
    juce::TableListBox tableComponent; 

    //START OF MY CODE

    MusicLibrary& musicLibrary;

    juce::TextButton addTracksButton{ "Add Tracks to Music Library" };
    
    TrackLoadTarget& deck1; 
    TrackLoadTarget& deck2; 
    
    //END OF MY CODE

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlaylistComponent)
};
