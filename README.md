# POP²

**Rhythm game for DAW** — an osu!-style rhythm game (circles, sliders, spinners) in a Japanese Y2K / Dreamcast look, running inside a plug-in window. By BUYORBEALOSER.

Formats: VST3 (Windows + macOS Apple Silicon/Intel), AU and a standalone app on macOS, standalone app on Windows.

## Download

Get the zips from the **[latest release](../../releases/tag/latest)** (rebuilt on every push to `main`), or from the *Artifacts* section of a run in the **Actions** tab.

## Install

**Windows**
1. Unzip `POP2-Windows-VST3.zip`.
2. Copy `POP2.vst3` to `C:\Program Files\Common Files\VST3\`.
3. In FL Studio: *Options → Manage plugins → Find installed plugins*, then add POP2 on any mixer insert.
   POP² uses Microsoft Edge WebView2, which is already installed on Windows 10 and 11.

**macOS**
1. Unzip `POP2-macOS-VST3.zip` (and `POP2-macOS-AU.zip` for Logic / GarageBand).
2. Copy `POP2.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and `POP2.component` to `~/Library/Audio/Plug-Ins/Components/`.
3. The build is not notarised, so remove the download quarantine once in Terminal:
   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/POP2.vst3 ~/Library/Audio/Plug-Ins/Components/POP2.component
   ```
4. Rescan plug-ins in your DAW.

## Play

- Put POP² on any track or mixer insert: the audio passes through unchanged.
- **IMPORT ♪** or drag and drop a WAV / MP3 onto the window: BPM and beatmap are detected automatically.
- Optional stem (vocals, drums…) in the song panel: the circles follow that part only, held vocal notes become sliders.
- Hit with click, **Z** / **X**. Esc pauses. With **SYNC (DAW)** on, the built-in song follows the project tempo.
- If your DAW grabs the keyboard (FL Studio's *Typing keyboard to piano*), click inside the game first or turn that option off.

## Notes on this first build

- The game page (`Web/index.html`) is compiled into the plug-in and shown in the system web view (WebView2 on Windows, WKWebView on macOS).
- The game's sound (imported song, hitsounds, built-in song) is streamed from the web view to the plug-in and played on the track POP² sits on, so it goes through your DAW and audio interface. It adds about 50 ms of delay; the circles are shifted to match, and *SET → Latency offset* fine-tunes it.

## Build from source

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target POP2_VST3
```
JUCE 8.0.4 is downloaded automatically. On Windows the WebView2 NuGet package is needed (see `.github/workflows/build.yml`).
