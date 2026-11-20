// AI-assisted offline regression checks. All audio is synthesised; no audio
// device is opened and all generated files stay in Builds/Verification.
#include "../Source/DJAudioPlayer.h"
#include "../Source/DeckGUI.h"
#include "../Source/LoopSampler.h"
#include "../Source/CSVHelper.h"
#include <chrono>
#include <future>
#include <iostream>
#include <stdexcept>

namespace
{
constexpr int blockSize = 512;
constexpr double testSampleRate = 48000.0;
int checks = 0;

void check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
    ++checks;
}

void near(double actual, double expected, double tolerance, const char* message)
{
    check(std::abs(actual - expected) <= tolerance, message);
}

void writeTone(const juce::File& file, float amplitude)
{
    juce::AudioBuffer<float> buffer(2, static_cast<int>(testSampleRate * 3.0));
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        // Opposite polarities in each half expose stale resampler buffers on seek.
        const float value = i < buffer.getNumSamples() / 2 ? amplitude : -amplitude;
        buffer.setSample(0, i, value);
        buffer.setSample(1, i, value * 0.5f);
    }
    std::unique_ptr<juce::OutputStream> output(file.createOutputStream());
    juce::WavAudioFormat format;
    auto writer = format.createWriterFor(output, juce::AudioFormatWriterOptions{}
        .withSampleRate(testSampleRate).withNumChannels(2).withBitsPerSample(24));
    check(writer != nullptr && writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples()),
          "Could not create synthetic WAV");
}

struct Render
{
    juce::AudioBuffer<float> buffer{ 2, blockSize };
    juce::AudioSourceChannelInfo info{ &buffer, 0, blockSize };

    void blocks(juce::AudioSource& source, int count)
    {
        for (int i = 0; i < count; ++i)
            source.getNextAudioBlock(info);
    }

    template <typename Function>
    void control(DJAudioPlayer& player, Function function)
    {
        // Wait until the control has requested its stop before pumping the
        // fade-out callback. Otherwise thread launch timing can advance audio
        // before pause() has even sampled its position, making the test flaky.
        auto task = std::async(std::launch::async, function);
        while (task.wait_for(std::chrono::milliseconds(1)) != std::future_status::ready)
            if (!player.isPlaying())
                blocks(player, 1);
        task.get();
    }
};

juce::Button* button(DeckGUI& deck, const juce::String& text)
{
    for (auto* child : deck.getChildren())
        if (auto* candidate = dynamic_cast<juce::Button*>(child))
            if (candidate->getButtonText() == text)
                return candidate;
    throw std::runtime_error("Deck button missing: " + text.toStdString());
}

juce::Slider* timeline(DeckGUI& deck)
{
    for (auto* child : deck.getChildren())
        if (auto* slider = dynamic_cast<juce::Slider*>(child))
            if (slider->getTextBoxPosition() == juce::Slider::NoTextBox)
                return slider;
    throw std::runtime_error("Timeline missing");
}
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI initialiser;
    try
    {
        check(argc == 2, "Pass the verification data directory");
        const juce::File data(juce::String::fromUTF8(argv[1]));
        check(data.createDirectory().wasOk(), "Could not create verification data directory");
        const auto quiet = data.getNonexistentChildFile("quiet", ".wav");
        const auto loud = data.getNonexistentChildFile("loud", ".wav");
        writeTone(quiet, 0.2f);
        writeTone(loud, 0.9f);

        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        DJAudioPlayer player(formats);
        player.prepareToPlay(blockSize, testSampleRate);
        Render render;

        near(player.getGain(), 1.0, 0.0001, "Default gain");
        near(player.getSpeed(), 1.0, 0.0001, "Default speed");
        player.start();
        check(!player.isPlaying(), "Empty deck must stay stopped");
        check(player.loadURL(juce::URL(quiet)), "Load quiet WAV");
        near(player.getCurrentPosition(), 0.0, 0.0, "Load must rewind");
        check(!player.isPlaying(), "Load must not autoplay");

        player.setGain(1.5);
        player.start();
        render.blocks(player, 8);
        near(render.buffer.getSample(0, 100), 0.3, 0.002, "150% must amplify actual samples");
        const auto pausePosition = player.getCurrentPosition();
        render.control(player, [&] { player.pause(); });
        near(player.getCurrentPosition(), pausePosition, 0.0001, "Pause must retain exact position");
        render.blocks(player, 4);
        near(render.buffer.getMagnitude(0, blockSize), 0.0, 0.00001, "Pause must be silent");
        near(player.getCurrentPosition(), pausePosition, 0.0001, "Paused position must not drift");
        player.start();
        render.blocks(player, 4);
        check(player.getCurrentPosition() > pausePosition, "Play must resume after Pause");
        render.control(player, [&] { player.stop(); });
        near(player.getCurrentPosition(), 0.0, 0.0, "Stop must rewind");
        render.blocks(player, 2);
        near(render.buffer.getMagnitude(0, blockSize), 0.0, 0.00001, "Stop must be silent");

        for (double speed : { 0.75, 1.0, 1.5 })
        {
            player.setSpeed(speed);
            player.prepareToPlay(blockSize, testSampleRate);
            player.start();
            render.blocks(player, 20);
            near(player.getCurrentPosition(), 20 * blockSize / testSampleRate * speed, 0.002,
                 "Speed must remain correct after audio re-prepare");
            player.setPosition(2.0);
            render.blocks(player, 2);
            check(render.buffer.getSample(0, 100) < -0.1f, "Seek must discard old-position samples");
            for (int block = 0; block < 500 && player.isPlaying(); ++block)
                render.blocks(player, 1);
            check(!player.isPlaying(), "Natural end must stop");
            near(player.getCurrentPosition(), 0.0, 0.0, "Natural end must rewind");
            render.blocks(player, 2);
            near(render.buffer.getMagnitude(0, blockSize), 0.0, 0.00001, "Natural end must stay silent");
            player.start();
            render.blocks(player, 3);
            check(render.buffer.getSample(0, 100) > 0.1f, "Play after end must start from beginning");
            render.control(player, [&] { player.stop(); });
        }
        std::cout << "PASS transport, pause/resume, EOF, seeks, gain and speed\n";

        // Both real deck UIs use the same library and update their controls.
        const auto libraryFile = data.getNonexistentChildFile("library", ".csv");
        MusicLibrary library(formats, libraryFile);
        check(library.addTrack(quiet), "Import track in fresh library");
        const auto trackId = library.getTrack(0)->getTrackID();
        DJAudioPlayer second(formats);
        second.prepareToPlay(blockSize, testSampleRate);
        juce::AudioThumbnailCache cache(10);
        {
            DeckGUI deck1(&player, formats, cache, library, "Deck 1");
            DeckGUI deck2(&second, formats, cache, library, "Deck 2");
            for (auto* deck : { &deck1, &deck2 })
            {
                deck->setSize(500, 425);
                deck->setVisible(true);
                deck->loadTrack(quiet);
                check(button(*deck, "PLAY")->isEnabled(), "Loaded deck Play enabled");
                check(!button(*deck, "PAUSE")->isEnabled(), "Loaded deck Pause disabled");
                for (const auto& preset : { "50%", "100%", "150%", "0.75\xc3\x97", "1.00\xc3\x97", "1.50\xc3\x97" })
                {
                    auto* presetButton = button(*deck, juce::String::fromUTF8(preset));
                    presetButton->onClick();
                    check(presetButton->getToggleState(), "Clicked preset must be selected");
                }
            }
            near(player.getGain(), 1.5, 0.0001, "Deck 1 volume preset");
            near(second.getGain(), 1.5, 0.0001, "Deck 2 volume preset");
            near(player.getSpeed(), 1.5, 0.0001, "Deck 1 speed preset");
            near(second.getSpeed(), 1.5, 0.0001, "Deck 2 speed preset");

            juce::Image image(juce::Image::RGB, 1000, 425, true);
            {
                juce::Graphics graphics(image);
                graphics.drawImageAt(deck1.createComponentSnapshot(deck1.getLocalBounds()), 0, 0);
                graphics.drawImageAt(deck2.createComponentSnapshot(deck2.getLocalBounds()), 500, 0);
            }
            juce::FileOutputStream snapshot(data.getParentDirectory().getChildFile("decks.png"));
            check(snapshot.openedOk() && snapshot.setPosition(0) && snapshot.truncate().wasOk(),
                  "Replace previous layout snapshot");
            juce::PNGImageFormat png;
            check(png.writeImageToStream(image, snapshot), "Render both deck layouts");

            check(library.setHotCue(trackId, 0, 1.1), "Persist a hot cue");
            deck1.refreshHotCueButtons();
            deck2.refreshHotCueButtons();
            deck1.buttonClicked(button(deck1, "C1 0:01"));
            deck2.buttonClicked(button(deck2, "C1 0:01"));
            near(player.getCurrentPosition(), 1.1, 0.0001, "Deck 1 Hot Cue jump");
            near(second.getCurrentPosition(), 1.1, 0.0001, "Deck 2 shared Hot Cue jump");
            near(timeline(deck1)->getValue(), 1.1 / 3.0, 0.001, "Hot Cue must update Timeline immediately");
            deck1.buttonClicked(button(deck1, "STOP"));
            near(timeline(deck1)->getValue(), 0.0, 0.0, "Stop must update Timeline immediately");
            check(library.getTrack(trackId)->isHotCueAssigned(0), "Stop must keep hot cues");
            MusicLibrary restored(formats, libraryFile);
            const bool loadedLibrary = restored.loadLibraryFromCSV();
            if (!loadedLibrary || restored.getNumTracks() != 1)
            {
                juce::StringArray lines;
                libraryFile.readLines(lines);
                juce::StringArray fields;
                CSVHelper::parseCSVLine(lines[1], fields, 14);
                std::cerr << "Library diagnostic: " << libraryFile.getFullPathName() << " loaded="
                          << loadedLibrary << " tracks=" << restored.getNumTracks()
                          << " fields=" << fields.size()
                          << " hasReadAccess=" << libraryFile.hasReadAccess()
                          << " streamOpened=" << juce::FileInputStream(libraryFile).openedOk()
                          << " header=[" << lines[0] << "]\n";
                for (const auto& field : fields)
                    std::cerr << '[' << field << "]\n";
            }
            check(loadedLibrary && restored.getNumTracks() == 1, "Library and cues must reload");
            near(restored.getTrack(0)->getHotCuePosition(0), 1.1, 0.0001, "Saved Hot Cue must reload");
        }
        std::cout << "PASS both deck controls, preset wiring, Timeline and shared hot cues\n";

        // Boosted decks can each be safe while their sum still overloads.
        check(player.loadURL(juce::URL(loud)) && second.loadURL(juce::URL(loud)), "Load loud test WAVs");
        player.setSpeed(1.0);
        second.setSpeed(1.0);
        juce::MixerAudioSource mixer;
        mixer.addInputSource(&player, false);
        mixer.addInputSource(&second, false);
        mixer.prepareToPlay(blockSize, testSampleRate);
        player.start();
        second.start();
        PeakLimiter master;
        master.prepare(testSampleRate);
        render.blocks(mixer, 8);
        check(render.buffer.getMagnitude(0, blockSize) > 1.0f, "Test must expose two-deck overload");
        master.process(render.info);
        check(render.buffer.getMagnitude(0, blockSize) <= PeakLimiter::ceiling + 0.00001f,
              "Final mix must remain under peak ceiling");
        near(render.buffer.getSample(1, 100) / render.buffer.getSample(0, 100), 0.5, 0.002,
             "Limiter must preserve stereo balance");
        render.control(player, [&] { player.stop(); });
        render.control(second, [&] { second.stop(); });
        mixer.removeAllInputs();
        player.releaseResources();
        second.releaseResources();
        std::cout << "PASS boosted two-deck mix and linked-channel peak protection\n";

        player.prepareToPlay(blockSize, testSampleRate);
        check(player.loadURL(juce::URL(quiet)), "Load recording source");
        const auto samplerFile = data.getNonexistentChildFile("sampler", ".csv");
        LoopSampler samples(formats, samplerFile);
        const auto deckFile = samples.createRecordingFile("DeckTest");
        const auto micFile = samples.createRecordingFile("MicTest");
        AudioRecorder mic;
        mic.prepare(testSampleRate, 1);
        check(!player.startRecording(deckFile), "Stopped deck must reject new recording");
        player.start();
        check(player.startRecording(deckFile) && mic.startRecording(micFile), "Deck and mic must record together");
        juce::AudioBuffer<float> input(1, blockSize);
        for (int i = 0; i < blockSize; ++i)
            input.setSample(0, i, 0.1f);
        const juce::AudioSourceChannelInfo inputInfo(&input, 0, blockSize);
        for (int block = 0; block < 20; ++block)
        {
            mic.writeAudioBlock(inputInfo);
            render.blocks(player, 1);
        }
        render.control(player, [&] { player.stop(); });
        check(player.isRecording() && mic.isRecording(), "Playback Stop must leave recording controls active");
        render.blocks(player, 3);
        player.stopRecording();
        mic.stopRecording();
        check(samples.addSample(deckFile, LoopSample::Source::deck1), "Deck recording must enter sampler");
        check(samples.addSample(micFile, LoopSample::Source::microphone), "Mic recording must enter sampler");
        LoopSampler restoredSamples(formats, samplerFile);
        check(restoredSamples.loadSamplerFromCSV() && restoredSamples.getNumSamples() == 2,
              "Recordings must reload from saved sampler CSV");
        for (const auto& file : { deckFile, micFile })
        {
            std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
            check(reader != nullptr && reader->lengthInSamples > 0, "Recording must be a readable nonempty WAV");
            juce::AudioBuffer<float> recorded(static_cast<int>(reader->numChannels), blockSize);
            reader->read(&recorded, 0, blockSize, blockSize * 5, true, true);
            const bool isMic = file == micFile;
            check(reader->numChannels == (isMic ? 1u : 2u), "Recording channel count");
            near(recorded.getSample(0, 100), isMic ? 0.1 : 0.3, 0.003, "Deck/mic recording isolation and gain");
        }
        player.releaseResources();
        std::cout << "PASS simultaneous independent deck/mic recording and sampler import\n";
        std::cout << "SUCCESS: " << checks << " checks passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL after " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
