/*
  ==============================================================================

    CSVHelper.cpp
    Created: 6 Sep 2026 4:52:59pm
    Author:  duanm

  ==============================================================================
*/

#include "CSVHelper.h"

    //For saving data to CSV 
    juce::String CSVHelper::escapeCSVField(const juce::String& field)
    {
        // Convert each quotation mark to two quotation marks.
        juce::String escapedField = field.replace("\"", "\"\"");

        //surround each field with quotation marks
        return "\"" + escapedField + "\"";
    }

    //For loading data from the csv file 
    juce::String CSVHelper::unescapeCSVField(const juce::String& field)
    {
        juce::String result = field;

        //first, remove the surrounding quotation marks 
        if (result.startsWithChar('"') && result.endsWithChar('"'))
        {
            result = result.substring(1, result.length() - 1);
        }

        //second, convert the double quotation marks back to single
        return result.replace("\"\"", "\"");
    }

    bool CSVHelper::parseCSVLine(const juce::String& CSVline, juce::StringArray& fields, int expectedColumnNum)
    {
        //tokenise each csv line
        juce::StringArray escapedFields =
            juce::StringArray::fromTokens(CSVline, ",", "\"");

        //unescape each field and add it to fields
        for (const juce::String& field : escapedFields)
        {
            fields.add(unescapeCSVField(field));
        }

        //csv column count 
        return fields.size() == expectedColumnNum;
    }
    
//END OF CODE WITH EXTERNAL REFERENCE[2]