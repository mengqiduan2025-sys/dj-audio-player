# Local application data

The application creates and uses these local files:

- `library.csv`: imported track metadata, absolute local audio paths and eight hot cues per track.
- `sampler.csv`: recorded sample metadata, using paths relative to this directory.
- `Samples/`: personal WAV recordings from Deck 1, Deck 2 and the microphone.

They are intentionally ignored by Git. No music or personal recordings are distributed.
On a fresh checkout the library and sampler start empty. Import your own audio through
**Add Tracks**, or use a deck's **Load** button. `Samples/` is created automatically.

Removing a track from the music library keeps the original audio file. Removing a
recorded sample through the sampler also deletes its WAV file.
