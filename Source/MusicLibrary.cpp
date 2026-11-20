/*
  ==============================================================================

    MusicLibrary.cpp
    Created: 31 Aug 2026 4:41:19pm
    Author:  duanm

  ==============================================================================
*/

#include "MusicLibrary.h"
#include "CSVHelper.h"

MusicLibrary::MusicLibrary(juce::AudioFormatManager& _formatManager, const juce::File& _libraryFile)
    :formatManager(_formatManager),
     libraryFile(_libraryFile)
{
    
}

MusicLibrary::~MusicLibrary() 
{
    
}


std::unique_ptr<juce::AudioFormatReader> MusicLibrary::createValidatedAudioReader(const juce::File& file) 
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

bool MusicLibrary::addTrack(const juce::File& file) 
{
    //duplicate check 
    juce::String filepath = file.getFullPathName();

    for (const Track& track : tracks)
    {
        if (filepath == track.getFilepath())
        {
            DBG("The same track had been added before" + file.getFullPathName());
            return false;
        }
    }

    //file validation 
    auto reader = createValidatedAudioReader(file); 
    if (reader == nullptr)
    {
        return false;
    }

    //calculate duration 
    double lengthInSamples = reader->lengthInSamples;
    double sampleRate = reader->sampleRate;
    double duration = lengthInSamples / sampleRate;
    
    //fallbacks for empty title, artist, and album 
    juce::String title = file.getFileNameWithoutExtension();
    if (title.isEmpty())
    {
        title = "Unknown Title";
    }
    
    juce::String artist =
        reader->metadataValues.getValue("artist", "Unknown Artist");
    if (artist.isEmpty())
    {
        artist = "Unknown Artist";
    }

    juce::String album =
        reader->metadataValues.getValue("album", "Unknown Album");
    if (album.isEmpty())
    {
        album = "Unknown Album";
    }

    //generate random unique numbers as trackID using juce::Uuid 
    juce::String trackID = juce::Uuid().toString();

    //set all cues to -1 when the track is newly added 
    std::array<double, 8> defaultCues;
    defaultCues.fill(-1.0);

    //create track objects 
    Track newTrack
    {
        trackID,
        title,
        artist,
        album,
        filepath,
        duration, 
        defaultCues
    };

    //add track to the tracks vector 
    tracks.push_back(newTrack);

    //the operation is successful only if the track is added to both runtime and persisted memory
    //if the change cannot be saved to CSV, rollback
    if (!saveLibraryToCSV())
    {
        tracks.pop_back();
        return false;
    }

    sendChangeMessage();
    return true;
}

int MusicLibrary::getNumTracks() const 
{
    return static_cast<int>(tracks.size());
}

const Track* MusicLibrary::getTrack(int index) const
{
    if (index >= 0 && index < static_cast<int>(tracks.size()))
    {
        return &tracks[index];
    }
    return nullptr;
}

const Track* MusicLibrary::getTrack(const juce::String& trackID) const 
{
    for (const Track& track : tracks)
    {
        if (track.getTrackID() == trackID)
        {
            return &track;
        }
    }

    return nullptr;
}

// START OF ADAPTED CODE 
// Adapted the sourced code regarding removing an element from vector in c++:
// Source[4]: https://www.geeksforgeeks.org/cpp/how-to-remove-an-element-from-vector-in-cpp/
bool MusicLibrary::removeTrack(const juce::String& trackID)
{
    for (auto it = tracks.begin(); it != tracks.end(); ++it)
    {
        if (it->getTrackID() == trackID)
        {
            Track removedTrack = *it;

            auto index =
                std::distance(tracks.begin(), it);

            tracks.erase(it);
            //END OF ADAPTED CODE 

            //the removal is successful only if the track is removed from both runtime and persisted memory
            //if the change cannot be saved to CSV, rollback
            if (!saveLibraryToCSV())
            {
                tracks.insert(tracks.begin() + index,
                    removedTrack);

                return false;
            }
            
            sendChangeMessage();
            return true;
        }
    }

    return false;
}

bool MusicLibrary::saveLibraryToCSV() const 
{
    //check the project-relative path to Data/library.csv 
    //ensure data directory exists, if not, return false 
    juce::File dataDirectory = libraryFile.getParentDirectory();
    if (!dataDirectory.isDirectory())
    {
        return false; 
    }

    //store csvContent in a variable, add the csv header to it 
    juce::String csvContent; 
    csvContent << "trackID,title,artist,album,filepath,duration,cue1,cue2,cue3,cue4,cue5,cue6,cue7,cue8\n";

    //iterate over the tracks, use the escapeCSVField() function 
    //to convert each data field into CSV-safe text,
    //retrieve the duration in seconds and limit the decimal places to 6
    for (const Track& track : tracks)
    {
        csvContent
            << CSVHelper::escapeCSVField(track.getTrackID()) << ","
            << CSVHelper::escapeCSVField(track.getTitle()) << ","
            << CSVHelper::escapeCSVField(track.getArtist()) << ","
            << CSVHelper::escapeCSVField(track.getAlbum()) << ","
            << CSVHelper::escapeCSVField(track.getFilepath()) << ","
            << juce::String(track.getDuration(), 6);

            //retrieve the 8 hot cues and limit the decimal places to 6
            for (unsigned int i = 0; i < 8; ++i)
             {
                csvContent 
                    << ","
                    << juce::String(track.getHotCuePosition(i), 6);
             }

            csvContent << "\n";
    }
   
    return libraryFile.replaceWithText(csvContent);
}

bool MusicLibrary::loadLibraryFromCSV() 
{
    //check if library.csv exists, missing library file is a valid status
    if (!libraryFile.existsAsFile()) 
    {
        return true; 
    }
    // AI-assisted portfolio fix: permission preflights may fail in restricted
    // Windows processes even when the file can be opened. Check the real read.
    juce::StringArray lines;
    {
        juce::FileInputStream input(libraryFile);
        if (input.failedToOpen())
            return false;

        lines.addLines(input.readEntireStreamAsString());
        if (input.getStatus().failed())
            return false;
    } // Close before any sanitised CSV is saved below.

    //library.csv should at least contain one line (the header)
    if (lines.isEmpty())
    {
        return false;
    }

    //check if the header is as we defined
    const juce::String expectedHeader =
        "trackID,title,artist,album,filepath,duration,cue1,cue2,cue3,cue4,cue5,cue6,cue7,cue8";

    if (lines[0] != expectedHeader)
    {
        return false;
    }

    std::vector<Track> loadedTracks;

    //bool value for deciding whether it is needed to rewrite library.csv 
    bool dataWasSanitised = false;

    //retrieving track data starting from the second line
    for (int i = 1; i < lines.size(); ++i)
    {
        juce::StringArray fields;

        // the expected number of columns should be 6 track meta data fields 
        // (trackID, title, artist, album, filepath, duration), plus 8 hot cues 
        if (!CSVHelper::parseCSVLine(lines[i], fields, 14))
        {
            continue;
        }

        juce::String trackID = fields[0];
        juce::String title = fields[1];
        juce::String artist = fields[2];
        juce::String album = fields[3];
        juce::String filepath = fields[4]; 

        //validating data fields before creating any tracks:
        
        //the trackID and filepath must not be empty 
        if (trackID.isEmpty() || filepath.isEmpty())
        {
            continue;
        }

        //check if there are duplicate trackID and filepath
        bool duplicateFound = false;
        for (const Track& loadedTrack : loadedTracks) 
        {
            if (loadedTrack.getTrackID() == trackID || loadedTrack.getFilepath() == filepath) 
            {
                duplicateFound = true;
                break; 
            }
        }
        if (duplicateFound) {
            continue; 
        }

        //if the filepath is no longer valid, skip this track 
        juce::File audioFile{ filepath };

        auto reader = createValidatedAudioReader(audioFile); 
        if (reader == nullptr)
        {
            continue;
        }

        //validate the duration and convert to double 
        double duration;
        
        std::string durationText = fields[5].toStdString();
        std::size_t processedChars = 0;

        try
        {
            duration = std::stod(durationText, &processedChars);
        }
        catch (const std::exception&)
        {
            continue;
        }

        if (processedChars != durationText.length())
        {
            continue;
        }

        //the duration must be a positive finite number 
        if (duration <= 0 || !std::isfinite(duration))
        {
            continue;
        }

        //restore duration data if the difference with the actual duration is more than 0.001
        double actualDuration = reader->lengthInSamples / reader->sampleRate;
        if (std::abs(duration - actualDuration) > 0.001)
        {
            duration = actualDuration;
            dataWasSanitised = true;
        }

        //a temporary array to store cues loaded from the csv 
        std::array<double, 8> loadedCues; 

        //Initialise all cues as unassigned.
        loadedCues.fill(-1.0);  

        //validate cues loaded from csv, only update valid ones in loadedCues
        for (unsigned int cueFieldIndex = 6; cueFieldIndex < 14; ++cueFieldIndex)
        { 
            double cuePosition;
            std::size_t processedChars = 0;
            std::string cuePositionText = fields[cueFieldIndex].toStdString();
            try
            {
                cuePosition = std::stod(cuePositionText, &processedChars);
            }
            catch (const std::exception&)
            {
                dataWasSanitised = true;
                continue; 
            }

            if (processedChars != cuePositionText.length())
            {
                dataWasSanitised = true;
                continue; 
            }

            if (!std::isfinite(cuePosition))
            {
                dataWasSanitised = true;
                continue; 
            }

            if (cuePosition > duration)
            {
                dataWasSanitised = true;
                continue; 
            }
            if (cuePosition < 0 && cuePosition != -1)
            {
                dataWasSanitised = true;
                continue; 
            }

            // valid cue
            loadedCues[cueFieldIndex - 6] = cuePosition;
        }
        

        //restore the title, artist and album fields if they are empty
        if (title.isEmpty())
        {
            title = "Unknown Title";
            dataWasSanitised = true;
        }
        if (artist.isEmpty())
        {
            artist = "Unknown Artist";
            dataWasSanitised = true;
        }

        if (album.isEmpty())
        {
            album = "Unknown Album";
            dataWasSanitised = true;
        }

        //create track objects
        //save to tracks
        Track track{
                    trackID,
                    title,
                    artist,
                    album,
                    filepath,
                    duration,
                    loadedCues
                    };

        loadedTracks.push_back(track);
        
    }

    //load the tracks to the vector after the file reading is completed
    tracks = loadedTracks; 

    if (dataWasSanitised) 
    {
        saveLibraryToCSV(); 
    }

    //inform the PlaylistComponent via sendChangeMessage()
    sendChangeMessage();
    return true;
}

Track* MusicLibrary::findTrackByID(const juce::String& trackID)
{
    for (Track& track : tracks)
    {
        if (track.getTrackID() == trackID)
        {
            return &track;
        }
    }
    return nullptr;
}

bool MusicLibrary::setHotCue(const juce::String& trackID, int cueIndex, double position)
{
    Track* track = findTrackByID(trackID);

    if (track == nullptr)
    {
        return false;
    }

    double old_position = track->getHotCuePosition(cueIndex);

    if (track->setHotCuePosition(cueIndex, position) == false)
    {
        return false;
    }

    //rollback
    if (!saveLibraryToCSV())
    {
        if (old_position < 0.0)
        {
            track->clearHotCue(cueIndex);
        }
        else
        {
            track->setHotCuePosition(cueIndex, old_position);
        }
        return false;
    }

    sendChangeMessage();
    return true;
}

bool MusicLibrary::clearHotCue(const juce::String& trackID, int cueIndex)
{
    Track* track = findTrackByID(trackID);

    if (track == nullptr)
    {
        return false;
    }

    double old_position = track->getHotCuePosition(cueIndex);

    if (track->clearHotCue(cueIndex) == false)
    {
        return false;
    }

    //rollback
    if (!saveLibraryToCSV())
    {
        if (old_position >= 0.0)
        {
            track->setHotCuePosition(cueIndex, old_position);
        }

        return false;
    }

    sendChangeMessage();
    return true;

}

bool MusicLibrary::clearAllHotCues(const juce::String& trackID)
{
    Track* track = findTrackByID(trackID);

    if (track == nullptr)
    {
        return false;
    }

    std::array<double, 8> oldCues;

    for (unsigned int index = 0; index < 8; ++index)
    {
        oldCues[index] = track->getHotCuePosition(index);
    }

    track->clearAllHotCues();

    //roll back 
    if (!saveLibraryToCSV())
    {
        for (unsigned int i = 0; i < 8; ++i)
        {
            if (oldCues[i] >= 0.0)
            {
                track->setHotCuePosition(i, oldCues[i]);
            }
        }
        return false;
    }

    sendChangeMessage();
    return true; 
}

const Track* MusicLibrary::getTrackByFile(const juce::File& file) const 
{
    juce::String filepath = file.getFullPathName();

    for (const Track& track : tracks)
    {
        if (filepath == track.getFilepath())
        {
            return &track; 
        }
    }
    return nullptr; 
}
//END OF MY CODE 
