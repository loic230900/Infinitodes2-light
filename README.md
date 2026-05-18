# Infinitode 2 Light

A tower-defense game in C++20 / SDL2 with a map editor, custom file formats for maps and waves, a doctest-based unit suite, and a Valgrind-clean build. Final project for the "Advanced Programming" course, M1 SIRIS.

> **project disclaimer.** This is a non-commercial student project whose name and theme are inspired by **Infinitode 2**, a tower-defense game developed and published by [Prineside](https://prineside.com/). All trademarks, art, characters, level designs, and game-balance choices from Infinitode 2 belong to Prineside; this repository contains **no assets and no code** from the original game. All sprites used here are CC0 from [Kenney.nl](https://kenney.nl/assets/tower-defense-top-down); all gameplay code is original work written from scratch for the M1 SIRIS Advanced Programming course. This project is not affiliated with, sponsored by, or endorsed by Prineside. If a Prineside representative objects to this repository, contact me and I will rename it or take it down.

## Highlights

- **C++20** with modern idioms (ranges, structured bindings, `std::optional`, RAII)
- **CMake** build, **Doxygen** docs, **doctest** unit suite, **Valgrind** sweep
- **In-engine map editor** — design and save new levels without recompiling
- **Custom map format** (ASCII grid) and **wave format** (one wave per line)
- **5 tower types** (Basic, Sniper, Cannon, Freezing, Antiair) with upgrades and 3 modifier types
- **6 enemy types** with distinct behaviors (Regular, Fast, Strong, Armored, Heli, Jet)

## Prerequisites

- CMake 3.16+
- C++20 compiler (g++ 10+, clang++ 13+)
- SDL2, SDL2_ttf, SDL2_image

```bash
sudo apt install cmake g++ libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev
```

## Build & run

```bash
make run               # build and launch the game
make run-tests         # build and run the test suite
make valgrind          # run the game under Valgrind
make valgrind-tests    # run tests under Valgrind (exits 1 on leak)
make editor [MAP=path] # launch the map editor
make doxygen           # generate API docs in docs/
```

Rebuild from scratch: `rm -rf build && make run`.

## Controls

| Input | Action |
|------|--------|
| Arrows / left click on grid | Select a tower slot |
| 1–5 | Place Basic / Sniper / Cannon / Freezing / Antiair |
| 6–8 | Place Damage / Range / AttackSpeed modifier |
| Right click | Cancel modifier placement |
| U | Upgrade selected tower |
| Enter | Start next wave / skip countdown |
| Space | Pause |
| R / N | Replay / next level (end screen) |
| Esc | Quit |

## File formats

### Maps (ASCII grid)

| Char | Cell |
|------|------|
| `.` | Grass |
| `#` | Path |
| `T` | Tower slot |
| `S` | Spawn (exactly one) |
| `E` | Exit (exactly one) |

`S` and `E` must be connected by walkable cells. Rows must have equal width.

### Waves (`<map>.waves`)

One wave per line. Format: `Type:count:interval` separated by spaces.

```
Regular:5:1.5
Regular:8:1.2 Fast:3:1.0
```

`count` is scaled by `tower_spots / 4`. Lines starting with `#` and blanks are ignored.

## Tests

doctest single-header in `external/doctest.h`, sources in `tests/`. `make run-tests` runs `ctest --output-on-failure`. `make valgrind-tests` runs under Valgrind and exits non-zero on any leak.

## Authors

Pair project: **Loïc Waltzing** & **Flavien Marteau**. See `git shortlog -sne` for the contribution breakdown.

## Credits

- Sprites: [Kenney — Tower Defense Top-Down](https://kenney.nl/assets/tower-defense-top-down) (CC0)
- Font: DejaVu Sans (DejaVu Fonts License)

## License

See [`LICENSE`](LICENSE).
