# mp32qr

Lightweight C++17 CLI tool to convert **NUX Mighty Plug Pro (MP-3)** and **Mighty Space** preset files (`.mppropatch` / `.mspatch`) into `512x512` PNG QR codes compatible with **MightyAmp** and **Mightier Amp**.

## Features

- Converts a single patch file or recursively batch-converts a directory into `qr_png/`.
- Built-in ISO/IEC 18004 QR encoder and PNG writer (only depends on `zlib`).
- High-contrast `512x512` output with compact border for fast scanning.
- Cross-platform (Linux & Windows, supports drag-and-drop paths in terminal).

## Build

**Linux** (requires `cmake`, `clang++`/`g++`, `zlib1g-dev`):
```bash
cmake -S . -B build -DCMAKE_CXX_COMPILER=clang++
cmake --build build -j
strip -s build/mp32qr
```

**Windows** (`zlib` is fetched automatically via CMake if missing):
```bat
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```

## Usage

```bash
./build/mp32qr
```
Paste or drag-and-drop a path to a `.mppropatch`/`.mspatch` file or folder. Type `q` / `exit` or press `Ctrl+C` to quit.

## Credits & License

- Payload format (`nux://MightyAmp:`) based on reverse engineering by [Tuntorius](https://github.com/tuntorius/mighty-patch-convert).
- Licensed under **GNU GPLv3** (see `LICENSE`).
