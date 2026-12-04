# ascii-vn-engine

a really lightweight terminal visual novel engine (more of a template for a vn) written in c for windows
*by sphdot\**

-- im not sure about its usability or anything tbh - this is one of my first projects

## features

- **external scripting:** all scenes, branching paths, and ASCII art live in `info.txt` —no recompiling or anything required to edit or write stories.
- **typewriter rendering:** character-by-character output for both dialogue and ASCII art with adjustable speed multipliers (`0` for instant) and keypress skipping feature.
- **per-element colors:** individual Windows console color flags for ASCII blocks, scene text, and each choice option.
- **profile save system:** 3 binary save slots stored under `saves/` with load, create, and delete support. each save has its own data file.
- **its got wabi-sabi:** i like how mines a little off-centre

## build & run

requires GCC (MinGW) on Windows:

```bash
gcc ascii-vn-engine.c -o ascii-vn-engine.exe
ascii-vn-engine.exe
