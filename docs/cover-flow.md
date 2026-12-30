# Cover Flow

A fork of SummerStation64 v0.7b whose game picker looks and moves like the old iPod's Cover Flow. Local only for now: nothing is pushed.

## What it does

- Nine covers: the selected one facing forward, four angled on each side, reflections, black background, the game's name and nothing else.
- Left and right move one game. Holding speeds up (150, 95, then 60 ms a cover); after a second the name gives way to its first letter.
- A plays. Holding A opens Game info. START opens Settings, Z the game's options.
- L and R still change tab. The bar is hidden, so the tab's name shows for a second instead.
- With no folder added to Games, every folder at the top of the card is read, one level deep.
- Settings > Look > Style: **Cover Layout** goes back to Row, Grid or Shelf. **TV Shape** is Widescreen (for a TV that stretches 4:3) or 4:3.
- New defaults: Cover Flow, the Black theme, the Lexend font, the assistant off. An `options.ini` already on the card keeps its old values.

## Where it lives

| File | Holds |
|---|---|
| `src/menu/cover_flow_math.c` | positions, scrolling speed and load order; no console code, tested by `tests/cover_flow_test.c` |
| `src/menu/cover_flow.c` | drawing, the held-direction pace, the name and letter |
| `src/menu/cover_flow_shots.c` | test build only: scripted presses, frames sent out through the emulator's log |
| `tests/cover_flow_shots/shots.py` | makes the test files, runs ares, saves the frames |

Everything else is a small hook beside the Grid layout's own.

## Building

```bash
docker build -t summerstation64-build -f .devcontainer/local/Dockerfile libdragon
```

Then run `make sc64` in that image with this worktree and the main clone mounted at their own paths (the worktree's `.git` points into the clone). The menu is `output/sc64menu.n64`.

Two things a plain checkout gets wrong:

- The 580 game details (`filesystem/meta/`) are not in the repo, and Game info is blank without them. Unpack them from the v0.7b release's `sc64menu.n64` with libdragon's `dumpdfs -e`.
- The release was built with LF text files; the checkout has CRLF. Strip the CRs from `assets/**/*.txt` before a build for the card.

## Status

- [x] Unmodified v0.7b builds and boots in ares
- [x] Cover Flow layout, scrolling, loading ahead, reflections
- [x] Checked in ares with and without the Expansion Pak
- [x] On the SD card (2026-12-29), with `cover_layout = 3`, `assistant = 0`, `menu_font = 1` in its `options.ini`
- [x] Runs great on a real N64 (Kevin, 2026-12-29; an overall verdict, no frame rate measured)

Known: `tests/run.sh` reports one failure, the popular hacks list, which v0.7b has too.
