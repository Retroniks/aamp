# Framework

A modular C++ framework for building cross-platform (Windows, FreeBSD and Linux) game and multimedia applications. It is organized as a set of modules with a custom build system.

## Project Structure

- **`app/`** - Application and windowing abstraction
- **`audio/`** - Audio mixing, DSP effects and module playback
- **`base/`** - Containers, math library, concurrency, IO, logging and more
- **`buildsystem/`** - Custom Lua buildsystem built on bam
- **`driver/`** - Platform implementations of other units
- **`graphics/`** - GPU abstraction, rasterization and text rendering
- **`input/`** - Input abstraction for keyboard, mouse and game controllers
- **`network/`** - Network socket abstraction and networking utilities
- **`sdk/`** - Third-party SDK dependencies
- **`tests/`** - Contains test applications, unittests and benchmarks
- **`tools/`** - Tools and utilities
- **`ui/`** - Custom graphical user interface

## Building

This repository uses a Lua-based buildsystem on top of [bam](https://github.com/matricks/bam). On Windows, a precompiled `bam.exe` is included in `tools/bam.exe`. The root `bam.lua` defines the framework modules and must be included by any application's build script. See `tests/bam.lua` for an example.

To build a project (tests as an example):

```
# Running without arguments prints help
bam -s tests/bam.lua
# For detailed information
bam -s tests/bam.lua info=1
# Minimal build command requires a config, but may also require a target depending on the platform:
bam config=debug -s tests/bam.lua

# Build multiple configs at once
bam config=debug,release -s tests/bam.lua

# Build multiple targets at once (if available)
bam config=debug,release target=win,win-clang -s tests/bam.lua
```

Build outputs are placed under `.bam/<target>/<config>/` (executables in `.bam/<target>/<config>/exe/`).

## IDE Integration

The buildsystem can generate workspace files for various IDEs:

```
# Interactive mode - prompts you to select workspace types
bam -s tests/bam.lua workspace=interactive

# Generate specific workspace types
bam -s tests/bam.lua workspace=vs       # Visual Studio
bam -s tests/bam.lua workspace=vscode   # VS Code
bam -s tests/bam.lua workspace=zed      # Zed editor

# Generate multiple workspaces at once
bam -s tests/bam.lua workspace=vs,vscode,zed
```

## License

The framework is released under the Mozilla Public License 2.0. See [LICENSE](LICENSE). Third-party code in `sdk/` is covered by its own licenses. See [THIRD-PARTY-NOTICES.md](sdk/THIRD-PARTY-NOTICES.md).

## Author

Marcus Buretorp

[https://github.com/mburetorp](https://github.com/mburetorp)
