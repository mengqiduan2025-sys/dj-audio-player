/*
  ==============================================================================

    LoopSamplerComponent.h
    Created: 6 Sep 2026 8:29:14pm
    Author:  duanm

    Code authorship:
    - This class was created and implemented by me, marked as "MY CODE"
    - Any external or permitted AI assistance is identified separately where applicable.

  ==============================================================================
*/

//START OF MY CODE 

#pragma once

#include <JuceHeader.h>
#include "LoopSampler.h"
#include "TrackLoadTarget.h"
#include "RecordTarget.h"

class LoopSamplerComponent : public juce::Component,
                             public juce::TableListBoxModel,
                             public juce::ChangeListener,
                             public juce::Button::Listener
{
public:
    /**
     * Creates the LoopSamplerComponent and configures the sampler table and controls.
     *
     * Inputs: loopSampler - the LoopSampler that stores and manages recorded samples;
     *         deck1Target - target used to load samples onto Deck 1;
     *         deck2Target - target used to load samples onto Deck 2;
     *         recorder1 - recording target for Deck 1;
     *         recorder2 - recording target for Deck 2;
     *         micRecorder - recording target for microphone input.
     * Outputs: none.
     */
    LoopSamplerComponent(LoopSampler& loopSampler,
        TrackLoadTarget& deck1Target,
        TrackLoadTarget& deck2Target,
        RecordTarget& recorder1,
        RecordTarget& recorder2,
        RecordTarget& micRecorder);

    /**
     * Destroys the LoopSamplerComponent and releases any resources owned by it.
     *
     * Inputs: None.
     * Output: None.
     */
    ~LoopSamplerComponent() override;

    /**
     * Draws the background and other visual elements of the LoopSamplerComponent.
     *
     * Input:
     * - g: the Graphics object used to draw onto this component.
     *
     * Output: None.
     */
    void paint(juce::Graphics& g) override;

    /**
     * Positions and resizes the child components when the LoopSamplerComponent
     * is created or its size changes.
     *
     * Inputs: None.
     * Output: None.
     */
    void resized() override;

    /**The below three functions are pure virtual functions of the TableListBoxModel Class,
    which is used by a TableListBox as the data model for the table's contents*/

    /**
     * Returns the number of rows that should be displayed in the LoopSamplerComponent table.
     *
     * Inputs: None.
     * Output: The number of tracks currently represented by the table model.
     */
    int getNumRows() override;

    /**
     * Draws the background of a row in the LoopSamplerComponent table.
     *
     * Inputs:
     * - g: the Graphics object used for drawing.
     * - rowNumber: the index of the row being drawn.
     * - width: the width of the row.
     * - height: the height of the row.
     * - rowIsSelected: indicates whether the row is currently selected.
     *
     * Output: None
     */
    void paintRowBackground(juce::Graphics& g,
        int rowNumber,
        int width,
        int height,
        bool rowIsSelected) override;
    

    /**
     * Draws the contents of an individual cell in the LoopSamplerComponent table.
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
     *
     */
    Component* refreshComponentForCell(int rowNumber,
        int columnId,
        bool isRowSelected,
        Component* existingComponentToUpdate) override;
   
    /**
     * Responds when a button owned by the LoopSamplerComponent is clicked.
     *
     * Input:
     * - button: pointer to the Button that generated the click event.
     *
     * Output: None.
     */
    void buttonClicked(juce::Button* button) override;


    /** Helper formatting function to convert double to minutes:seconds for LoopSamplerComponent table duration display
    * Inputs: duration in seconds;
    * Outputs: timetext in the form of minutes:seconds;
    */
    juce::String formatDuration(double duration);

    /**
     * Responds to change notifications from the LoopSampler and refreshes
     * the sampler table to display the latest sampler state.
     *
     * Input:
     * - source: pointer to the ChangeBroadcaster that sent the notification.
     *
     * Output: None.
     */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

private:
    juce::TableListBox tableComponent;

    juce::TextButton recordDeck1Button{ "Record Deck 1" };
    juce::TextButton recordDeck2Button{ "Record Deck 2" };
    juce::TextButton recordMicButton{ "Record Mic" };

    LoopSampler& loopSampler; 
    TrackLoadTarget& deck1;
    TrackLoadTarget& deck2;

    
    RecordTarget& recorder1;
    RecordTarget& recorder2; 
    RecordTarget& micRecorder; 

    juce::File deck1RecordingFile;
    juce::File deck2RecordingFile;
    juce::File micRecordingFile;
  
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopSamplerComponent)
};
