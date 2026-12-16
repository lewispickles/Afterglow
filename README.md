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

Each visual remembers its own palette. The controls and the mouse pointer disappear after
three seconds without mouse movement.

To add a visual, write a fragment shader in `Shaders/` that includes `Common.glsl`, then add a
line to `createVisualModes()` in `Source/Render/VisualMode.cpp`. If it builds on its previous
frame, use `FeedbackVisual`. For anything else, subclass `VisualMode`.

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
| A | Change to a random visual every 30 seconds |
| C | CRT look: scanlines, curved glass and vignette |
| F, F11 or double-click | Fullscreen (Esc also leaves it) |
| M | Move to the next monitor |
| H | Show or hide all controls |
| S | Show or hide the source panel |
| Ctrl+O | Open files |
| Space | Play or pause |
| Delete | Remove the selected track (when the playlist has focus) |

## Requirements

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

This covers the analyser, the playlist, every file format except WMA, resampling, seeking and tags. Add
`--devices "Device name"` to also play a quiet tone on that output and capture it back.

## Editing shaders live

Run the Debug build, then edit and save any file in `Shaders/`. The change appears within
about a quarter of a second. If the shader has an error, the message is shown in the window
and the last working version keeps running. Release builds use shaders embedded in the exe.

## Licence note

JUCE 8 is dual-licensed under AGPLv3 and the commercial JUCE licence. Check which applies
before distributing the app.
