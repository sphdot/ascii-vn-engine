# ascii-vn-engine

a lightweight, data-driven terminal visual novel engine written in c for windows.  
*by sphdot\**

## features

- **external scripting:** all scenes, branching paths, and ASCII art live in `info.txt` —no recompiling or anything required to edit or write stories.
- **typewriter rendering:** character-by-character output for both dialogue and ASCII art with adjustable speed multipliers (`0` for instant) and keypress skipping feature.
- **per-element colors:** individual Windows console color flags for ASCII blocks, scene text, and each choice option.
- **profile save system:** 3 binary save slots stored under `saves/` with load, create, and delete support. each save has its own data file.

## build & run

requires GCC (MinGW) on Windows:

```bash
gcc main.c -o vn_engine.exe
vn_engine.exe
