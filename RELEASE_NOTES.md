One Shooter for macOS (Apple Silicon), VST3, Audio Unit and CLAP. By Dani Koenig.

### New in v1.6.1
- **Waveform zoom**: Option + mouse wheel (or pinch on the trackpad) zooms in around the mouse, down to single samples, so you see exactly where the first peak is. Scroll sideways to move, Option + double-click shows the whole sample again
- **Zero-crossing snap**: the start marker snaps to the nearest zero crossing, so the sample starts without a click. Hold Cmd while dragging to place it freely

### New in v1.6.0
- **Automatic analysis**: every one-shot in the library gets a category (Kick, Snare, Clap, Hat, Perc, Bass, Tonal, Vox, FX) and a root note while scanning. The key in the file name is used first (e.g. `Chord_Hit_Dm`, `Kick_F`), otherwise the sound is analysed
- **Category filter**: chips above the library, each row shows category and root
- **Key Lock**: choose a key with the LOCK pill and every pitched sample plays in that key, also in drum mode. Swap samples during playback and they stay in key
- **Preview switch**: while the DAW is playing, a click in the library only swaps the sample, so your pattern plays it in time
- **Rescan**: rescans all folders (new files added, missing files removed). Right-click a folder to rescan or remove it
- Folders you scanned with an older version are analysed automatically in the background on first start, nothing to delete

### New in v1.5.5
- **Frame**: the window now has the same 4 px orange frame as Gain, Dub Delay and Remember, so all plugins share one look

### New in v1.5.4
- **Manuals**: new PDF manuals in English and German, attached to this release (also linked on the download page)
- Manual covers quick start, every control, recipes and install

