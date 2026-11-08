# aamp

aamp stands for "An Accurate Module Player" and aims to be the best MOD player available. It features custom accurate replayers, a custom high-framerate user interface and a portable codebase.

![aamp screenshot](doc/screenshot.png)

[![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20FreeBSD%20%7C%20Linux-blue)]()
[![License: MPL 2.0](https://img.shields.io/badge/License-MPL%202.0-brightgreen.svg)](LICENSE)

## Features

- Plays 12 tracker formats, see [Formats](#formats)
- Also plays WAV, MP3 and FLAC audio files
- Supports playing directly from ZIP archives
- Supports song sections typical in video game modules
- Export playlist to ZIP
- Render playlist to WAV with optional loudness normalization (ITU-R BS.1770-4 / EBU R128)
- Render each channel of a song to its own WAV file (stems)
- Built-in brickwall limiter preventing clipping
- Optional auto volume system where volume is reduced when limiter is pushed
- Responsive GUI with playlist, search and starred songs
- Live pattern view showing notes, instrument number, volume column and effects
- Various visualization modes from level meters to retro pixel effects
- OpenGL and Vulkan renderers
- Command-line version for playback and rendering

## Supported Formats

- MOD (ProTracker / NoiseTracker / Ultimate SoundTracker / FastTracker and more)
- XM (FastTracker 2)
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

## History

I started this project around 2001 as a MOD player for DOS using Borland C++. I then ported it over to Windows and started adding XM support, followed by S3M support. I've spent way too many hours creating test modules in trackers and trying to understand the replayer logic. Version 1 was a text-based CLI application and version 2 introduced a custom graphical user interface using OpenGL. Version 3 is the first public release. It looks similar to version 2, but adds lots of new features such as a Vulkan renderer, accurate IT playback, accurate support for less common DOS tracker formats, a WAV renderer and many other improvements. See [CHANGES.md](CHANGES.md) for the changes in each release.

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

## Command-line

```
# Play all modules in a directory and its subdirectories
aamp-cli "<directory>/**"

# Render to WAV files normalized to -16 LUFS
aamp-cli --render-wav=<dir> --render-normalize=-16 <files>
```

## Repository

The source repository is a Mercurial multi-repository. The git repo is a flattened monorepo built from the source repo. The history is therefore merged, which can make commit messages look out of context.

## License

aamp is released under the Mozilla Public License 2.0. See [LICENSE](LICENSE). Third-party code in `framework/sdk` is covered by its own licenses. See [THIRD-PARTY-NOTICES.md](framework/sdk/THIRD-PARTY-NOTICES.md).

## Author

Marcus Buretorp

[https://github.com/mburetorp](https://github.com/mburetorp)
