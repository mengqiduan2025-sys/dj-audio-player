# DJApplication

A desktop DJ player built with C++17 and JUCE. Two decks share a music library with
saved hot cues, plus a sample library for recordings from either deck or the microphone.
This repository is the public portfolio copy of a University of London CM2005
Object Oriented Programming coursework project.

## Features

- Two labelled decks with waveform, current/total time and a seekable Timeline.
- **Play** starts or resumes. **Pause** retains the position. **Stop** rewinds to
  `0:00`. Natural completion also rewinds and waits for another Play click.
- Both decks start at **100% volume** and **1.00× speed**. Sliders display the
  actual settings. Volume presets: **50%, 100%, 150%**. Speed presets:
  **0.75×, 1.00×, 1.50×**. Double-click either slider to restore its default.
- Import multiple audio files into the shared library or drag files onto the library.
  Use the library's Deck 1/Deck 2 buttons, a deck's Load button, or drag a single
  audio file onto a deck. Loading starts at `0:00` without autoplay and keeps the
  deck's selected volume and speed. An unreadable file leaves the loaded track intact.
- Eight persistent hot cues per library track. Use **Set Cue**, then C1–C8 to save
  the current position. Click an assigned cue to seek; playback/paused state is kept.
  **Clear Cue** clears one slot and **Clear All** clears all eight. Both decks share
  cue data. Directly loaded audio needs to be in the music library for hot cues.
- Record either deck's processed stereo output or mono microphone input as 16-bit
  WAV files. Recordings can be loaded into either deck through the sample table.

## Build on Windows

The checked-in solution targets **Visual Studio 2026**, the **v145 C++ toolset**,
the Windows SDK and **JUCE 8.0.14**. Install Visual Studio's Desktop development
with C++ workload. JUCE itself is an external dependency and is not vendored here.

For the included Visual Studio solution, place JUCE beside this repository:

```text
workspace/
  DJApplication_public/
  JUCE/
    modules/
```

Open `Builds/VisualStudio2026/DJApplication.sln`, select **Debug | x64** or
**Release | x64**, and build. The executable is written to
`Builds/VisualStudio2026/x64/<Configuration>/App/DJApplication.exe`.

Alternatively, use a Developer PowerShell for Visual Studio:

```powershell
msbuild Builds/VisualStudio2026/DJApplication.sln /m /p:Configuration=Release /p:Platform=x64
```

If JUCE lives elsewhere, override the module directory for the included solution:

```powershell
msbuild Builds/VisualStudio2026/DJApplication.sln /m /p:Configuration=Release /p:Platform=x64 /p:JuceModulesPath="C:\path\to\JUCE\modules"
```

`DJApplication.jucer` is the editable Projucer project. Its module paths default to
`../JUCE/modules`. To use another JUCE location or exporter, open it in the matching
Projucer, configure the module paths/exporter and save before opening the regenerated
solution. Projucer may overwrite manual changes in generated Visual Studio files.

## Local data and recordings

The source checkout's `Data/` directory stores `library.csv`, `sampler.csv` and
`Samples/`. These files are created as you use the application and are ignored by
Git because they contain local paths, library metadata, hot cues and personal audio.
The data location is currently derived from the compiled source location; keep the
checkout available when running the locally built executable.

A fresh checkout starts with empty tables. Import your own audio; no music or
personal recordings are included. Removing a library entry keeps its original audio
file. Removing a sample also deletes that recording's WAV file.

Each recording button controls an independent recorder, so deck and microphone
recording can run at the same time as separate files. Deck recording requires that
deck to be playing when recording starts. Pause, Stop and natural completion keep
an already-started recording open: silence is recorded until playback resumes or
the corresponding **Stop Deck 1/2** recording button is pressed. Press the recording
button to finish and add the sample to the table before closing the app. The deck's
**Stop** playback button and the sampler's recording stop button have separate jobs.

Microphone audio is recorded before deck mixing and is not monitored through the
speakers. These controls record individual sources; they do not create a combined
master-mix recording. Audio input availability and Windows microphone permissions
depend on the selected system device.

## Audio behaviour

Volume is a linear gain: 150% really applies a gain of `1.5`. To keep boosted deck
recordings and two-deck playback within range, a linked-channel sample-peak limiter
runs on each deck before recording and on the final mixed output. It has a `0.98`
sample ceiling, immediate attack and a 50 ms release. Signals below the ceiling pass
at unity gain when the limiter has recovered. Loud boosted material and overlapping
decks can trigger gain reduction, so their perceived loudness need not grow linearly.
This is a basic overload safeguard; it is not a true-peak mastering limiter.

Speed is changed through resampling, so pitch changes along with speed. There is no
pitch-preserving time stretch, BPM sync, crossfader or automatic loop playback.

## Automated audio checks

After configuring JUCE, run this from a Developer PowerShell at the repository root:

```powershell
./Tests/Run-AudioRegression.ps1 -JuceModulesPath "C:\path\to\JUCE\modules"
```

This builds the Release application, links an offline test harness against the same
application/JUCE objects, and checks playback transitions, actual gain/speed, both
deck presets, Timeline/Hot Cue updates, library persistence, two-deck peak protection,
and simultaneous deck/microphone recording. Test audio is generated locally in
`Builds/Verification/`; it opens no audio device and uses no personal files.
A rendered image of both decks is also saved there for layout inspection.

On the validation machine MSVC initially reported `C1902` (PDB manager mismatch).
Temporarily setting `$env:_CL_ = '/Z7'` for the build uses embedded debug information
and avoids that local PDB server dependency. The project retains its normal debug
information settings.

Validation on 20 November 2026: Release x64 and Debug x64 builds succeeded using
the temporary `/Z7` workaround above. All **83 offline regression checks passed**,
including library/hot cue reload, boosted two-deck peak protection, simultaneous
independent deck/microphone recording and sampler reload. Manual Windows listening
was also completed successfully by the project author. CSV loading checks the
actual input stream rather than relying on a permission preflight, which can
misreport readable files in restricted Windows processes.

## Windows listening checklist

1. Start fresh: both decks show 100% and 1.00×. Load different tracks and check
   that both remain stopped at 0:00.
2. Play, Pause, wait, then Play on each deck: verify the position stays put during
   Pause and resumes there. Press Stop: waveform, timecodes and Timeline return
   to zero. Play again and check that no previous-position audio leaks through.
3. Seek near the end and let each track finish at 0.75×, 1.00× and 1.50×. Verify
   it returns to zero, stays silent and restarts correctly on Play.
4. Try all volume/speed presets and sliders. Use a quiet track to hear the
   100%→150% increase, then play loud tracks on both decks at 150%; check for
   harsh distortion, clicks or excessive volume pumping.
5. Set/jump/clear hot cues while playing and paused, including loading the same
   library track into both decks. Confirm cues survive Stop, completion and restart.
6. Record a playing deck and the microphone simultaneously, stop each recorder,
   then load both WAVs into decks. Check deck/mic separation, changed speed/volume,
   and the silence recorded while a deck is paused or stopped.
7. Restart the application: confirm library/cues/samples persist, while deck gain
   and speed start at their defaults. Try an unsupported file and ensure the
   current track is kept.

## Project structure and attribution

- `Source/`: application code.
- `DJApplication.jucer`: Projucer project.
- `JuceLibraryCode/`: generated JUCE include wrappers/header used by the solution.
- `Builds/VisualStudio2026/`: generated solution, project, filters and resources;
  machine settings and build products are ignored.
- `Data/README.md`: notes for local, ignored runtime data.
- `Tests/`: offline audio regression harness and Windows runner.

The original player/application scaffolding follows CM2005 course demonstrations.
The music library, shared hot cues, CSV persistence and recording/sample management
were developed as coursework extensions. The recorder adapts the JUCE
AudioRecordingDemo; original source references and authorship comments remain in
the relevant files. The public-copy playback controls, presets, position
synchronisation, peak protection and repository preparation were refined with AI
assistance. JUCE retains its own upstream licence terms.

<img width="1842" height="1474" alt="image" src="https://github.com/user-attachments/assets/82d1909e-3bb4-4b2e-8c8f-d7b6d9c41f34" />
