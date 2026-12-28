# ToneHunter VST3 pair (Windows / REAPER)

This source project builds two separate VST3 plug-ins:

- **ToneHunter Reference**: place it on the reference track. It continuously analyzes the incoming spectrum and writes a shared profile.
- **ToneHunter Matcher**: place it after the amp simulator or instrument plug-in on the track to be matched. It reads the shared profile and applies a smoothed 10-band corrective EQ.

## Important first-version behavior

The shared profile is stored at:

`%USERPROFILE%\\Documents\\ToneHunter\\reference_profile.thp`

The Reference plug-in refreshes the profile every two seconds while Capture Reference is enabled. The Matcher checks for profile updates every two seconds. Both plug-ins must run under the same Windows user account. Put the reference track in playback long enough to establish a representative profile before judging the match.

This is a first working DSP foundation, not a neural timbre-transfer system. It matches broad spectral balance with ten overlapping bands. It does not copy distortion character, playing technique, room sound, compression, phase, or transient shape. For guitar, use a reference guitar stem or isolated guitar track when possible. A full mix profile is not a meaningful guitar-only target.

## Build on Windows

1. Install **Visual Studio 2022 Community** with the **Desktop development with C++** workload.
2. Install **CMake** (3.22 or newer) and **Git**.
3. Open a Developer PowerShell, then change directory to this project folder.
4. Run:

   ```powershell
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release
   ```

   CMake downloads JUCE 8.0.6 during configuration, so the first configure needs an internet connection.

5. The VST3 bundles are produced under `build\ToneHunterReference_artefacts\Release\VST3\` and `build\ToneHunterMatcher_artefacts\Release\VST3\`.
6. Copy both `.vst3` bundles into:

   `%COMMONPROGRAMFILES%\\VST3`

7. In REAPER, open **Options > Preferences > Plug-ins > VST**, add the VST3 folder if needed, then click **Re-scan**.

## Suggested REAPER routing

1. Put the reference audio on a reference track and insert **ToneHunter Reference**.
2. Play the reference section for at least 10-20 seconds. Keep Capture Reference enabled.
3. Put your guitar DI / amp-sim track in the normal order, with **ToneHunter Matcher after the amp simulator**.
4. Start playback. Adjust Match Strength and Max Boost / Cut. Use Matching Enabled to bypass the matching EQ.

The profile file is shared by both plug-ins, so use one reference profile at a time in this initial version. Back up or rename the `.thp` file to keep profiles for different songs/instruments.

## Notes

- This is source code, not precompiled Windows binaries. The VST3s must be built with the steps above.
- The project currently supports mono and stereo audio, no MIDI, and standard VST3 hosting.
- This first build uses a generic parameter editor supplied by JUCE. The DSP and profile handoff are the priority; a custom ToneHunter-branded interface can be added after the first successful build/test.
