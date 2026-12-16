![AFTERGLOW](Assets/Icon.png)

# AFTERGLOW

A modern take on the early-2000s desktop music visualiser. C++20, JUCE 8, OpenGL 4.1.

## Visuals

| Visual | What it does |
| --- | --- |
| Retro Bars | LED spectrum bars with falling peak caps |
| Liquid Feedback | Waveforms dissolve into endless flowing trails |
| Scope Ribbons | Glowing loops of left against right, with a ribbon waveform |
| Kaleidoscope | A mirrored fractal that morphs with the music |
| Particle Storm | 65,536 particles burst on beats and swirl with the mid range |
| Neon Tunnel | Flight through a tube whose panels light up with the spectrum |
| Warp Starfield | Stars that streak faster as the music gets louder |
| Phosphor Scope | A green-screen oscilloscope |
| Demo Plasma | Chunky, colour-cycling 1990s plasma |
| Pixel Fire | Flames fed by the spectrum, in 25 colours |
| Spectrum Landscape | Flight over neon mountains made from the last few seconds of music |
| Sunset Drive | A neon grid rushing towards a striped sun, between mountains that follow the spectrum |
| Liquid Chrome | Polished metal blobs that swell, merge and fly apart |

Each visual remembers its own palette and tuning. The controls and the mouse pointer disappear after
three seconds without mouse movement.

To add a visual, write a fragment shader in `Shaders/` that includes `Common.glsl`, then add a
line to `createVisualModes()` in `Source/Render/VisualMode.cpp`. If it builds on its previous
frame, use `FeedbackVisual`. For anything else, subclass `VisualMode`.

## Tuning, favourites and Auto

Press T for the tuning panel. Its sliders belong to the visual being shown:

- **Sensitivity:** how strongly it reacts to the music.
- **Bloom:** how much bright areas glow.
- **Speed:** how fast it moves.

The star marks a visual as a favourite. With "Favourites only" ticked, Random and Auto choose
only from those.

Auto changes to a random visual and palette at one of these times:

- **On the beat:** after 16, 32, 64 or 128 detected beats, and when a new track starts. Music
  without a clear beat changes after a minute.
- **When a new track starts:** for live audio this means sound after at least a second of silence,
  so tracks that run straight into each other count as one.
- **Every 30 seconds.**

## Audio sources

- **System audio:** whatever is playing on a chosen output device. "Windows default" follows
  the default device when it changes.
- **Input:** a microphone, line-in or audio interface, with a choice of channels. It is not played back.
- **Music files:** MP3, WAV, FLAC, OGG, AIFF, M4A, AAC and WMA, with a playlist. Open them with the
  buttons, drag them onto the window, or pass them on the command line. Opened or dropped files
  play immediately. Files dropped on the playlist itself are added without interrupting.

Settings are saved in `%APPDATA%\AFTERGLOW`.

## Shortcuts

| Key | Action |
| --- | --- |
| Left / Right | Previous or next visual |
| Up / Down | Previous or next palette |
| R | Random visual and palette |
| A | Turn Auto on or off |
| L | Add or remove the visual as a favourite |
| T | Show or hide the tuning panel |
| C | CRT look: scanlines, curved glass and vignette |
| F, F11 or double-click | Fullscreen (Esc also leaves it) |
| M | Move to the next monitor |
| H | Show or hide all controls |
| S | Show or hide the source panel |
| Ctrl+O | Open files |
| Space | Play or pause |
| Delete | Remove the selected track (when the playlist has focus) |

## Install

Download the installer or the portable zip from the
[Releases page](https://github.com/lewispickles/Afterglow/releases). The app isn't code-signed,
so Windows SmartScreen may warn about it the first time. Choose "More info", then "Run anyway".

## Requirements to build

- Windows 10 or 11, 64-bit
- Visual Studio 2022 with the "Desktop development with C++" workload
- CMake 3.22 or newer, and Git

## Build

Run these in the project folder. The first configure downloads JUCE.

```powershell
cmake --preset vs2022
cmake --build --preset debug
cmake --build --preset release
```

The executables are written to:

- `build\Afterglow_artefacts\Debug\AFTERGLOW.exe`
- `build\Afterglow_artefacts\Release\AFTERGLOW.exe`

To work in the IDE, open `build\AFTERGLOW.sln`.

## Tests

```powershell
.\build\AfterglowTests_artefacts\Debug\AfterglowTests.exe
```

This covers the analyser, Auto, the playlist, every file format except WMA, resampling, seeking and tags. Add
`--devices "Device name"` to also play a quiet tone on that output and capture it back.

## Make a release

```powershell
.\Installer\package.ps1
```

This builds and tests the Release version, then writes the installer and a portable zip to `dist\`.
It needs [Inno Setup 6](https://jrsoftware.org/isinfo.php). The version number is set at the top
of `CMakeLists.txt`.

## Editing shaders live

Run the Debug build, then edit and save any file in `Shaders/`. The change appears within
about a quarter of a second. If the shader has an error, the message is shown in the window
and the last working version keeps running. Release builds use shaders embedded in the exe.

## Licence note

JUCE 8 is dual-licensed under AGPLv3 and the commercial JUCE licence. Check which applies
before distributing the app.
