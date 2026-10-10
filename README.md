# aamp

aamp stands for An Accurate Module Player and aims to be just that.

![aamp screenshot](doc/screenshot.png)

## Features

- Plays MOD, S3M, IT and XM modules
- Plays WAV, MP3 and FLAC audio files
- Supports playing directly from ZIP archives
- Built-in brickwall limiter at -0.3 dBFS preventing clipping
- Optional auto volume system where volume is reduced when limiter is pushed hard
- GUI with playlist, search, starred songs and a pattern view
- Different visualization modes using channel RMS or a spectrum analyzer with optional peak indicators
- Command-line version for playback and rendering
- Render songs to WAV files with optional loudness normalization
- OpenGL 3 and Vulkan 1.3 renderer

## History

I started the project around 2001 as a MOD player and added XM support a few years later. I spend way too many hours creating test modules in trackers and trying to understand the replayer logic. Version 1 was purely text based and version 2 introduced a custom graphical user interface. Version 3 is the first public release. It stays close to version 2 but adds a Vulkan renderer, accurate IT playback and a number of bug fixes and improvements.

## Platforms

Main platforms tested are Windows and FreeBSD, but Linux should work as well.

## Building

The build tool is [bam](https://github.com/matricks/bam). A Windows binary is included in `framework/tools`, on other platforms use a system installed `bam`. Run from the repository root:

```
framework\tools\bam.exe config=release
```

Output goes to `.bam/<config>/<target>/exe/`

`script/bam-workspace.bat` will generate a Visual Studio 2026 solution and project files, Visual Studio Code and Zed json files needed to build and debug. I personally use VS on Windows and VSCode or Zed on FreeBSD.

## Command-line

```
# Play all modules in a directory and its subdirectories
aamp-cli "<directory>/**"

# Render to WAV files normalized to -16 LUFS
aamp-cli --render-wav=<dir> --render-normalize=-16 <files>
```

## Repository

The source repository is a Mercurial multi-repository. The git repo is a flattened mono-repo built from the source repo. The history is merged which makes commit messages look out of context.

## License

aamp is released under the 2-clause BSD license. See [LICENSE](LICENSE).

## Author

Marcus Buretorp

[https://github.com/mburetorp](https://github.com/mburetorp)
