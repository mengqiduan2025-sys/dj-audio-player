/*
  ==============================================================================

    CSVHelper.h
    Created: 6 Sep 2026 4:52:59pm
    Author:  duanm

    Referenced code NOTE:
    The idea of escaping comma and double quote by wrapping the whole field in double quotes, and by doubling every internal quote, 
    is from the following source[2]: 
    https://inventivehq.com/blog/handling-special-characters-in-csv-files#the-rfc-4180-rules-at-a-glance

    The refactoring design, CSVHelper structure, function signatures, parameterisation
    of the expected column count, and integration into the project were implemented
    by myself.

  ==============================================================================
*/

#pragma once
#include "JuceHeader.h"

//START OF CODE WITH EXTERNAL REFERENCE[2]
namespace CSVHelper
{
    /**
     * Escape a CSV field so that commas, quotation marks, and other CSV-sensitive
     * characters can be stored safely.
     * Inputs: value.
     * Outputs: escaped CSV field as a juce::String.
     */
     juce::String escapeCSVField(const juce::String& value);

     /**
      * Convert an escaped CSV field back to its original string value.
      * Inputs: value.
      * Outputs: unescaped field as a juce::String.
     */
     juce::String unescapeCSVField(const juce::String& value);

     /**
      * Parse one CSV line into individual fields, unescape each field, and verify
      * that the number of parsed columns matches the expected schema.
      * Inputs: CSVline, fields, expectedColumnNum.
      * Outputs: true if the line is parsed successfully and contains the expected
      * number of columns; otherwise false.
     */
     bool parseCSVLine(const juce::String& CSVline, juce::StringArray& fields, int expectedColumnNum);

};

