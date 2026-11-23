# aamp

aamp (An Accurate Module Player) aims to be the best MOD player available. Built with a focus on quality above all else, it combines accurate custom replayers, a custom high-framerate interface and a portable codebase.

![aamp screenshot](doc/screenshot.png)

[![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20FreeBSD%20%7C%20Linux-blue)]()
[![License: MPL 2.0](https://img.shields.io/badge/License-MPL%202.0-brightgreen.svg)](LICENSE)

## Features

### Formats and Playback
- Support for 12 tracker formats (see [full list](#supported-formats))
- Support for WAV, MP3, and FLAC audio files
- Support for subsongs common in video game modules
- Direct playback from ZIP archives
- Command-line version for playback and rendering

### Audio and Exporting
- Built-in brickwall limiter to prevent clipping, with optional auto volume that lowers the volume when limiter is pushed
- Playlist export to ZIP archives
- Playlist rendering to WAV, with optional loudness normalization (ITU-R BS.1770-4 / EBU R128)
- Per-channel WAV rendering (stems)

### Interface and Visuals
- Responsive GUI supporting both OpenGL and Vulkan
- Dedicated playlist for favorite songs
- GUI styles inspired by Fasttracker II, Impulse Tracker, and Digitrakker
- Custom GUI styles with user-defined colors and fonts
- Live pattern view with notes, instrument numbers, volume column, and effects
- Visualization modes from level meters to retro pixel effects

## Supported Formats

- MOD (Protracker / NoiseTracker / The Ultimate Soundtracker / FastTracker and more)
- XM (Fasttracker II)
- S3M (Scream Tracker 3)
- STM (Scream Tracker 2)
- IT (Impulse Tracker)
- MTM (MultiTracker)
- 669 (Composer 669 / Unis669)
- PTM (PolyTracker)
- MDL (Digitrakker)
- ULT (Ultra Tracker)
- DMF (X-Tracker)
- PSM (Epic MegaGames MASI, 2 different formats)

## Platforms

Tested platforms are Windows, FreeBSD and Linux.

## Building

### Prerequisites

- **Windows:** Visual Studio 2026 and [Vulkan SDK](https://vulkan.lunarg.com/)
- **FreeBSD and Linux:** Clang or GCC and the development packages of SDL3, FreeType and Vulkan headers

### Build

The build tool is [bam](https://github.com/matricks/bam). A Windows binary is included in `framework/tools`, on other platforms use a system-installed `bam`. Run from the repository root:

```
framework\tools\bam.exe config=release
```

Output goes to `.bam/<config>/<target>/exe/`.

`script/bam-workspace.bat` will generate a Visual Studio 2026 solution and project files. Additionally it will generate Visual Studio Code and Zed JSON files needed to build and debug.

### Package

`script/create-package.bat` builds a Windows release package with clang-cl. It needs [uv](https://docs.astral.sh/uv/) installed.

## Repository

The source repository is a Mercurial multi-repository. The git repo is a flattened monorepo built from the source repo. The history is therefore merged, which can make commit messages look out of context.

## History

I started this project around 2001 as a MOD player for DOS using Borland C++. I then ported it over to Windows and started with XM support, followed by S3M support. I've spent way too many hours creating test modules in trackers trying to understand the replayer logic. Version 1 was a text-based CLI application and version 2 introduced a custom graphical user interface using OpenGL. Version 3 is the first public release. It looks very similar to version 2, but adds lots of new features such as a Vulkan renderer, accurate IT playback, accurate support for less common DOS tracker formats, a WAV renderer and many other improvements. See [CHANGES.md](CHANGES.md) for the changes in each release.

## License

aamp is released under the Mozilla Public License 2.0. See [LICENSE](LICENSE). Third-party code in `framework/sdk` is covered by its own licenses. See [THIRD-PARTY-NOTICES.md](framework/sdk/THIRD-PARTY-NOTICES.md).

## Author

Marcus Buretorp

[https://github.com/mburetorp](https://github.com/mburetorp)
