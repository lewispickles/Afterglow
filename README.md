<div align="center">

![AFTERGLOW](Docs/Banner.jpg)

**A modern take on the desktop music visualisers of the early 2000s.**<br>
Play something, go fullscreen and turn the lights down.

[![Latest release](https://img.shields.io/github/v/release/lewispickles/Afterglow?label=release&color=e92cc0)](https://github.com/lewispickles/Afterglow/releases/latest)
[![Windows 10 and 11](https://img.shields.io/badge/Windows-10%20%7C%2011-2de2c5)](#download)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-5a3cff)](#built-with)
[![OpenGL 4.1](https://img.shields.io/badge/OpenGL-4.1-ff6a5c)](#built-with)
[![Licence: AGPL v3](https://img.shields.io/badge/licence-AGPL%20v3-ffb347)](LICENSE)

[**Download**](#download) · [Visuals](#visuals) · [Ableton](#ableton-and-other-daws) · [Shortcuts](#shortcuts) · [How it works](#how-it-works) · [Build it](#build-it-yourself)

<img src="Docs/Demo.webp" width="800" alt="Several visuals reacting to music">

</div>

## Features

- **17 visuals**, from neon tunnels to liquid metal, all drawn live on your graphics card.
- **Hears what you hear.** It reacts to anything playing on your PC, so there's nothing to set up.
- **Works with Ableton and other DAWs**, even through ASIO.
- **Follows the beat.** Auto mode finds the tempo and changes visual in time with the music.
- **Yours to tune.** Ten palettes, plus sensitivity, bloom and speed for each visual. Star your favourites.
- **CRT mode**, with scanlines, curved glass and vignette.
- **Christmas mode**, with fairy lights, snow and the occasional sleigh.
- **Updates itself** in the background, and never in the middle of a show.

## Download

<div align="center">

### [Download AFTERGLOW for Windows](https://github.com/lewispickles/Afterglow/releases/latest)

Free, for 64-bit Windows 10 and 11

</div>

- **`AFTERGLOW-…-Setup.exe`** installs the app and keeps it up to date.
- **`AFTERGLOW-…-Portable.zip`** runs without installing. Unzip it first.

> [!NOTE]
> The app isn't code-signed, so Windows SmartScreen may warn about it the first time.
> Choose **More info**, then **Run anyway**.

## Visuals

<table>
<tr>
<td width="33%"><img src="Docs/Visuals/SunsetDrive.webp" alt="Sunset Drive"><br><b>Sunset Drive</b><br>A neon grid rushing towards a striped sun</td>
<td width="33%"><img src="Docs/Visuals/NeonTunnel.webp" alt="Neon Tunnel"><br><b>Neon Tunnel</b><br>A tube whose panels light up with the spectrum</td>
<td width="33%"><img src="Docs/Visuals/LiquidFeedback.webp" alt="Liquid Feedback"><br><b>Liquid Feedback</b><br>Waveforms that dissolve into flowing trails</td>
</tr>
<tr>
<td><img src="Docs/Visuals/RetroBars.webp" alt="Retro Bars"><br><b>Retro Bars</b><br>LED spectrum bars with falling peak caps</td>
<td><img src="Docs/Visuals/SpectrumLandscape.webp" alt="Spectrum Landscape"><br><b>Spectrum Landscape</b><br>Mountains made from the last few seconds of music</td>
<td><img src="Docs/Visuals/ParticleStorm.webp" alt="Particle Storm"><br><b>Particle Storm</b><br>65,536 particles that burst on every beat</td>
</tr>
<tr>
<td><img src="Docs/Visuals/Kaleidoscope.webp" alt="Kaleidoscope"><br><b>Kaleidoscope</b><br>A mirrored fractal that morphs with the music</td>
<td><img src="Docs/Visuals/LiquidChrome.webp" alt="Liquid Chrome"><br><b>Liquid Chrome</b><br>Polished metal that swells, merges and flies apart</td>
<td><img src="Docs/Visuals/WarpStarfield.webp" alt="Warp Starfield"><br><b>Warp Starfield</b><br>Stars that streak faster as it gets louder</td>
</tr>
<tr>
<td><img src="Docs/Visuals/DemoPlasma.webp" alt="Demo Plasma"><br><b>Demo Plasma</b><br>Chunky, colour-cycling 1990s plasma</td>
<td><img src="Docs/Visuals/PixelFire.webp" alt="Pixel Fire"><br><b>Pixel Fire</b><br>Flames fed by the spectrum, in 25 colours</td>
<td><img src="Docs/Visuals/PhosphorScope.webp" alt="Phosphor Scope"><br><b>Phosphor Scope</b><br>A green-screen oscilloscope</td>
</tr>
<tr>
<td><img src="Docs/Visuals/ScopeRibbons.webp" alt="Scope Ribbons"><br><b>Scope Ribbons</b><br>Glowing loops of left against right</td>
<td colspan="2" align="center"><b>Your visual here?</b><br>Each one is mostly a single shader.<br><a href="#make-your-own-visual">Make your own</a></td>
</tr>
</table>

### Christmas mode

Press <kbd>X</kbd> to add four more visuals and decorate all the others with fairy lights that follow the
music, falling snow, a snowdrift and the occasional sleigh. Press it again to go back to normal.

<table>
<tr>
<td width="50%"><img src="Docs/Visuals/ChristmasTree.webp" alt="Christmas Tree"><br><b>Christmas Tree</b><br>16,000 lights, with a star that flares on the beat</td>
<td width="50%"><img src="Docs/Visuals/WinterVillage.webp" alt="Winter Village"><br><b>Winter Village</b><br>Windows that light up with the music, under an aurora</td>
</tr>
<tr>
<td><img src="Docs/Visuals/CrystalSnowflake.webp" alt="Crystal Snowflake"><br><b>Crystal Snowflake</b><br>Branches that grow with the spectrum</td>
<td><img src="Docs/Visuals/CandyCaneTunnel.webp" alt="Candy Cane Tunnel"><br><b>Candy Cane Tunnel</b><br>Flight down an endless striped tube</td>
</tr>
</table>

## Using it

![The controls, over Neon Tunnel](Docs/Controls.webp)

Move the mouse to show the controls. They disappear after three seconds.

### Where the sound comes from

| Source | What it hears |
| --- | --- |
| **PC sound** | Anything playing on your PC, such as Spotify or YouTube. Apps that use an ASIO driver bypass Windows, so they can't be heard here. |
| **Ableton / DAW** | What your DAW is playing through ASIO. [Set it up](#ableton-and-other-daws). |
| **Mic / line in** | A microphone, line-in or audio interface, with a choice of channels. It is never played back. |
| **Music files** | MP3, WAV, FLAC, OGG, AIFF, M4A, AAC and WMA, with a playlist. Drop files or folders anywhere on the window. |

### Shortcuts

| Key | Action | Key | Action |
| --- | --- | --- | --- |
| <kbd>←</kbd> <kbd>→</kbd> | Change visual | <kbd>F</kbd> or <kbd>F11</kbd> | Fullscreen |
| <kbd>↑</kbd> <kbd>↓</kbd> | Change palette | <kbd>Esc</kbd> | Leave fullscreen |
| <kbd>R</kbd> | Random visual and palette | <kbd>M</kbd> | Move to the next monitor |
| <kbd>A</kbd> | Auto on or off | <kbd>H</kbd> | Show or hide all controls |
| <kbd>L</kbd> | Favourite this visual | <kbd>S</kbd> | Source panel |
| <kbd>C</kbd> | CRT look | <kbd>T</kbd> | Tuning panel |
| <kbd>X</kbd> | Christmas mode | <kbd>Ctrl</kbd>+<kbd>O</kbd> | Open files |
| <kbd>Space</kbd> | Play or pause | <kbd>Delete</kbd> | Remove the selected track |

Double-clicking also goes fullscreen.

**To use a TV,** connect it with an HDMI cable, press <kbd>M</kbd> until AFTERGLOW is on it, then
<kbd>F</kbd>.

### Tuning, favourites and Auto

Press <kbd>T</kbd> for the tuning panel. Each visual remembers its own palette and settings:

- **Sensitivity:** how strongly it reacts to the music.
- **Bloom:** how much bright areas glow.
- **Speed:** how fast it moves.

With "Favourites only" ticked, Random and Auto choose only from the visuals you've starred. Auto can change:

- **On the beat:** after 16, 32, 64 or 128 beats, and when a new track starts. Music without a clear beat
  changes after a minute.
- **When a new track starts:** for live audio, that means sound after at least a second of silence.
- **Every 30 seconds.**

### Ableton and other DAWs

Choose **Ableton / DAW**, then one of these under "Through":

1. **Your interface's loopback input**, which needs no plug-in. Many interfaces can send what they're playing
   back to the PC, either as their own input (often named Loopback or Monitor) or as extra channels of their
   ASIO driver. You may need to turn it on first. On a PreSonus interface that supports it, set Loopback to
   Mix 1/2 in Universal Control.
2. **The AFTERGLOW Link plug-in**, for interfaces without loopback. Press "Install the plug-in", turn on VST3
   System Folders in Ableton's Settings > Plug-Ins and rescan, then drag AFTERGLOW Link onto the Main (master)
   track. It passes the sound through unchanged.

<details>
<summary><b>Nothing moving?</b></summary>

- Try the other channels next to the device.
- Some ASIO drivers only work with one app at a time. If opening it in AFTERGLOW silences your DAW, use
  the plug-in instead.
- As a last resort, set Ableton's Driver Type to MME/DirectX and choose "PC sound". This adds latency in
  Ableton.

</details>

### Updates

AFTERGLOW looks for a new version shortly after it starts and every six hours. It downloads it in the
background, checks it against the checksum GitHub publishes, and installs it when you close the app. You can
turn this off in the tuning panel. The portable version only shows a link to the download.

Your settings are saved in `%APPDATA%\AFTERGLOW`.

## How it works

```mermaid
flowchart LR
    A["PC sound<br>WASAPI loopback"] --> T
    B["DAW<br>loopback, ASIO or VST3"] --> T
    C["Mic / line in"] --> T
    D["Music files"] --> T
    T["Signal tap"] --> E["Analysis<br>spectrum, beats, tempo"]
    E --> R["Visuals<br>GLSL shaders"]
    R --> P["Bloom, tone mapping,<br>film grain, CRT"]
    P --> S["Your screen"]
```

- **Listening:** a 4,096-point FFT is split into 64 bands, spaced the way we hear pitch. Automatic gain keeps
  quiet and loud tracks equally lively.
- **Finding the beat:** a separate detector listens for sudden jumps in the low end, where kick drums live. It
  works out the tempo by finding how far the rhythm must shift to line up with itself.
- **Drawing:** the sound goes to the graphics card as textures, which every shader can read. The analysis
  passes its results to the renderer without locks, so neither ever waits for the other.
- **Finishing:** everything is drawn in high dynamic range, then given bloom, colour fringing, tone mapping and
  film grain.
- **The plug-in:** AFTERGLOW Link sends audio to the app through shared memory, without holding up the DAW.

## Built with

| | |
| --- | --- |
| **Language** | C++20 |
| **App, audio and plug-in** | [JUCE 8](https://juce.com) |
| **Graphics** | OpenGL 4.1 and GLSL |
| **Sound** | WASAPI, ASIO, Media Foundation and VST3 |
| **Build** | CMake and Visual Studio 2022 |
| **Installer** | [Inno Setup 6](https://jrsoftware.org/isinfo.php) |

## Build it yourself

You need 64-bit Windows 10 or 11, Git, CMake 3.22 or newer, and Visual Studio 2022 with the "Desktop
development with C++" workload. The first configure downloads JUCE.

```powershell
git clone https://github.com/lewispickles/Afterglow.git
cd Afterglow
cmake --preset vs2022
cmake --build --preset release
.\build\Afterglow_artefacts\Release\AFTERGLOW.exe
```

To work in the IDE, open `build\AFTERGLOW.sln`.

### Make your own visual

1. Write a fragment shader in `Shaders/` that includes `Common.glsl`, which gives you the spectrum, waveform,
   beat and palette.
2. Add a line to `createVisualModes()` in
   [`Source/Render/VisualMode.cpp`](Source/Render/VisualMode.cpp).
3. Run the Debug build (`cmake --build --preset debug`) and edit away. Saved shaders reload in about a quarter
   of a second, and mistakes are shown in the window while the last working version keeps running.

If it builds on its previous frame, use `FeedbackVisual`. For anything else, subclass `VisualMode`.

<details>
<summary><b>Run the tests</b></summary>

```powershell
cmake --build --preset debug
.\build\AfterglowTests_artefacts\Debug\AfterglowTests.exe
```

This covers the analyser, Auto, the playlist, every file format except WMA, resampling, seeking, tags,
updates and the plug-in link. These options test more:

- `--devices "Device name"` plays a quiet tone on that output and captures it back.
- `--plugin "path\to\AFTERGLOW Link.vst3"` loads the plug-in as a DAW would.
- `--asio` opens every ASIO driver. Close your DAW first.

</details>

<details>
<summary><b>Make a release</b></summary>

```powershell
.\Installer\package.ps1
```

This builds and tests the Release version, then writes the installer and a portable zip to `dist\`. It needs
Inno Setup 6. The version number is set at the top of `CMakeLists.txt`.

</details>

<details>
<summary><b>Find your way around</b></summary>

| Folder | What's in it |
| --- | --- |
| `Source/Analysis` | Turns sound into bands, beats and tempo |
| `Source/Audio` | Sources, playback and the playlist |
| `Source/Render` | The renderer, effects, palettes and visuals |
| `Source/UI` | The panels and controls |
| `Source/Link` | The VST3 plug-in and its shared memory |
| `Source/Update` | Automatic updates |
| `Shaders` | Every visual and effect |
| `Tests` | Automated tests |
| `Installer` | The installer and release script |

</details>

## Licence

AFTERGLOW is free software under the [GNU Affero General Public License v3](LICENSE). It uses JUCE 8 under the
same licence. VST is a registered trademark of Steinberg Media Technologies GmbH. ASIO is a trademark of
Steinberg Media Technologies GmbH.
