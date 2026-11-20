/*
  ==============================================================================

    LoopSampler.cpp
    Created: 6 Sep 2026 2:17:22pm
    Author:  duanm


  ==============================================================================
*/

 

#include "LoopSampler.h"
#include "CSVHelper.h"


LoopSampler::LoopSampler(juce::AudioFormatManager& _formatManager, const juce::File& _samplerFile):
    formatManager(_formatManager), 
    samplerFile(_samplerFile), 
    //Build a project-relative path to Data/samples using the samplerFile location 
    samplesDirectory(_samplerFile.getParentDirectory().getChildFile("Samples"))

{
    if (!samplesDirectory.isDirectory()) 
    {
        //if the samples folder does not exist, create one 
        const auto result = samplesDirectory.createDirectory();

        if (result.failed())
        {
            DBG("Failed to create Samples directory.");
        }
    } 
}

juce::File LoopSampler::createRecordingFile(const juce::String& recordingName) const
{
    juce::String timestamp =
        juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");

    //use juce::File createLegalFileName to sanitise file name 
    juce::String safeName =
        juce::File::createLegalFileName(recordingName);

    if (safeName.isEmpty()) {
        safeName = "Untitled"; 
    }

    juce::String baseName = safeName + "_" + timestamp;
   
    //use juce::File getNonexistentChildFile to ensure no repeated filename 
    return samplesDirectory.getNonexistentChildFile(
        baseName,
        ".wav"
    );
}


std::unique_ptr<juce::AudioFormatReader> LoopSampler::createValidatedAudioReader(const juce::File& file)
{
    //validate file path 
    if (!file.existsAsFile())
    {
        return nullptr;
    }

    //validate if file is readable 
    std::unique_ptr<juce::AudioFormatReader> reader
    {
       formatManager.createReaderFor(file)
    };
    if (reader == nullptr)
    {
        return nullptr;
    }

    //validate length and sampleRate
    double lengthInSamples = reader->lengthInSamples;
    double sampleRate = reader->sampleRate;
    if (sampleRate <= 0 || lengthInSamples <= 0)
    {
        return nullptr;
    }

    return reader;
}

bool LoopSampler::addSample(const juce::File& file, LoopSample::Source source)
{
    //duplicate check 
    juce::String filepath = file.getFullPathName();

    for (const LoopSample& sample : loopSamples)
    {
        if (filepath == sample.getFilepath())
        {
            DBG("The same sample had been added before");
            return false;
        }
    }

    //file validation 
    auto reader = createValidatedAudioReader(file);
    if (reader == nullptr)
    {
        return false;
    }

    //only manage audio files stored inside Data/Samples
    if (!file.isAChildOf(samplesDirectory))
    {
        DBG("The sample file is outside the Samples directory.");
        return false;
    }

    //calculate duration 
    double lengthInSamples = reader->lengthInSamples;
    double sampleRate = reader->sampleRate;
    double duration = lengthInSamples / sampleRate;
    
    //generate random unique numbers as sampleID using juce::Uuid 
    juce::String sampleID = juce::Uuid().toString();

    LoopSample newSample
    {
        sampleID,
        file.getFileNameWithoutExtension(),
        filepath,
        duration,
        source
    }; 

    loopSamples.push_back(newSample); 
    
    //if saving fails, rollback 
    if (!saveSamplerToCSV())
    {
        loopSamples.pop_back();
        return false;
    }

    sendChangeMessage(); 
    return true; 
}

// START OF ADAPTED CODE 
// Adapted the sourced code regarding removing an element from vector in c++:
// https://www.geeksforgeeks.org/cpp/how-to-remove-an-element-from-vector-in-cpp/
bool LoopSampler::removeSample(const juce::String& sampleID)
{
    for (auto it = loopSamples.begin(); it != loopSamples.end(); ++it)
    {
        if (it->getSampleID() == sampleID)
        {
            LoopSample removedSample = *it;

            juce::String filepath = it->getFilepath();

            auto index =
                std::distance(loopSamples.begin(), it);

            loopSamples.erase(it);
            //END OF ADAPTED CODE 

            // delete from sampler.CSV 
            //if the change cannot be saved to CSV, rollback
            if (!saveSamplerToCSV())
            {
                loopSamples.insert(loopSamples.begin() + index,
                    removedSample);

                return false;
            }

            sendChangeMessage();

            //delete from the disk, if fails, DBG warning 
            juce::File fileToDelete{ filepath };

            if (!fileToDelete.existsAsFile())
            {
                DBG("Sample WAV file was already missing from disk.");
            }
            else if (!fileToDelete.deleteFile())
            {
                DBG("Sample metadata was removed, but the WAV file could not be deleted.");
            }

            return true;
        }
    }
    return false;
}

bool LoopSampler::loadSamplerFromCSV()
{
    //check if sampler.csv exists, missing sampler file is a valid status
    if (!samplerFile.existsAsFile())
    {
        return true;
    }

    // AI-assisted portfolio fix: use actual I/O rather than an ACL preflight,
    // which can report false negatives in restricted Windows processes.
    juce::StringArray lines;
    {
        juce::FileInputStream input(samplerFile);
        if (input.failedToOpen())
            return false;

        lines.addLines(input.readEntireStreamAsString());
        if (input.getStatus().failed())
            return false;
    } // Close before any sanitised CSV is saved below.

    //sampler.csv should at least contain one line (the header)
    if (lines.isEmpty())
    {
        return false;
    }

    //check if the header is as we defined
    const juce::String expectedHeader =
        "sampleID,filename,filepath,duration,source";

    if (lines[0] != expectedHeader)
    {
        return false;
    }

    std::vector<LoopSample> loadedSamples;

    //bool values for deciding whether it is needed to rewrite sampler.csv 
    //sampler.csv will be rewritten if dataWasSanitised == true AND rowWasSkipped == false
    bool dataWasSanitised = false;
    bool rowWasSkipped = false;

    juce::File dataDirectory =
        samplerFile.getParentDirectory();

    //loop from the second line 
    for (int i = 1; i < lines.size(); ++i)
    {
        juce::StringArray fields;

        // the expected number of columns should be 5
        if (!CSVHelper::parseCSVLine(lines[i], fields, 5))
        {
            rowWasSkipped = true; 
            continue;
        }

        juce::String sampleID = fields[0];
        juce::String filename = fields[1];
        juce::String relativeFilepath = fields[2];

       
        //validating data fields before creating any tracks:

        //the sampleID, filename, and filepath must not be empty 
        if (sampleID.isEmpty() || relativeFilepath.isEmpty() || filename.isEmpty())
        {
            rowWasSkipped = true;
            continue;
        }

        
        juce::File audioFile =
            dataDirectory.getChildFile(relativeFilepath);

        //validate if audioFile is the child of samplesDirectory
        if (!audioFile.isAChildOf(samplesDirectory)) 
        {
            rowWasSkipped = true;
            continue;
        }

        //convert the relative file path of WAV file back to absolute path 
        juce::String filepath =
            audioFile.getFullPathName();

        //check if there are duplicate sampleID, filepath, or filename 
        bool duplicateFound = false;
        for (const LoopSample& loadedSample : loadedSamples)
        {
            if (loadedSample.getSampleID() == sampleID
                || loadedSample.getFilepath() == filepath
                || loadedSample.getSampleName() == filename)
            {
                duplicateFound = true;
                break;
            }
        }
        if (duplicateFound) {
            rowWasSkipped = true;
            continue;
        }

        //if the filepath is no longer valid, skip this sample 

        auto reader = createValidatedAudioReader(audioFile);
        if (reader == nullptr)
        {
            rowWasSkipped = true;
            continue;
        }

        //validate the duration and convert to double 
        double duration;

        std::string durationText = fields[3].toStdString();
        std::size_t processedChars = 0;

        try
        {
            duration = std::stod(durationText, &processedChars);
        }
        catch (const std::exception&)
        {
            rowWasSkipped = true;
            continue;
        }

        if (processedChars != durationText.length())
        {
            rowWasSkipped = true;
            continue;
        }

        //the duration must be a positive finite number 
        if (duration <= 0 || !std::isfinite(duration))
        {
            rowWasSkipped = true;
            continue;
        }

        //restore duration data if the difference with the actual duration is more than 0.001
        double actualDuration = reader->lengthInSamples / reader->sampleRate;
        if (std::abs(duration - actualDuration) > 0.001)
        {
            duration = actualDuration;
            dataWasSanitised = true;
        }

        //validate source 
        juce::String sourceText = fields[4];

        LoopSample::Source source;

        if (!LoopSample::stringToSource(sourceText, source))
        {
            rowWasSkipped = true;
            continue;
        }

        

        //create LoopSample objects and push to loadedSamples 

        LoopSample newSample
        {
            sampleID,
            filename,
            filepath,
            duration,
            source
        };

        loadedSamples.push_back(newSample);
    }

    // load the samples to the vector after the file reading is completed
        loopSamples = loadedSamples;

    if (dataWasSanitised && !rowWasSkipped)
    {
        if (!saveSamplerToCSV()) 
        {
            DBG("Sampler data was loaded and sanitised, but the corrected data could not be saved to CSV.");
        }
    }

    //inform the SamplerComponent via sendChangeMessage()
    sendChangeMessage();

    return true;
}

int LoopSampler::getNumSamples() const
{
    return static_cast<int>(loopSamples.size());
}

const LoopSample* LoopSampler::getSample(int index) const
{
    if (index >= 0 && index < static_cast<int>(loopSamples.size()))
    {
        return &loopSamples[index];
    }
    return nullptr;
}

const LoopSample* LoopSampler::getSample(const juce::String& sampleID) const
{
    for (const LoopSample& sample : loopSamples)
    {
        if (sample.getSampleID() == sampleID)
        {
            return &sample;
        }
    }

    return nullptr;
}

bool LoopSampler::saveSamplerToCSV()
{
    //check the project-relative path to Data/sampler.csv 
    //ensure data directory exists, if not, return false 
    juce::File dataDirectory = samplerFile.getParentDirectory();
    if (!dataDirectory.isDirectory())
    {
        return false;
    }

    //store csvContent in a variable, add the csv header to it 
    juce::String csvContent;
    csvContent << "sampleID,filename,filepath,duration,source\n";

    // iterate over the loopSamples, use the escapeCSVField() function 
    // to convert each data field into CSV-safe text,
    // convert the source enum to text,
    // and store duration in seconds to 6 decimal places
    for (const LoopSample& sample : loopSamples)
    {
        
        juce::String source = LoopSample::sourceToString(sample.getSource()); 

        // convert the sample WAV file's absolute path to a path relative to Data
        juce::File sampleFile{ sample.getFilepath() };

        juce::String relativePath =
            sampleFile.getRelativePathFrom(dataDirectory);

        csvContent
            << CSVHelper::escapeCSVField(sample.getSampleID()) << ","
            << CSVHelper::escapeCSVField(sample.getSampleName()) << ","
            << CSVHelper::escapeCSVField(relativePath) << ","
            << juce::String(sample.getDuration(), 6) << ","
            << CSVHelper::escapeCSVField(source);
        csvContent << "\n";
    }

    return samplerFile.replaceWithText(csvContent);
}

//END OF MY CODE 
