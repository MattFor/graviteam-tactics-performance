# Graviteam Tactics Performance

[![CI](https://github.com/MattFor/graviteam-tactics-performance/actions/workflows/ci.yml/badge.svg)](https://github.com/MattFor/graviteam-tactics-performance/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/MattFor/graviteam-tactics-performance)](https://github.com/MattFor/graviteam-tactics-performance/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![|](https://img.shields.io/badge/-6e7681?style=flat)
[![Discord](https://img.shields.io/badge/Discord-5865F2?logo=discord&logoColor=white)](https://discord.gg/T2yNra8A9x)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-FF5E5B?logo=kofi&logoColor=white)](https://ko-fi.com/mattfor)

Mod for Graviteam Tactics that shows more pictures per second and draws the sky with less work.

![The same tank with both options off (30.0 FPS) and on (36.1 FPS), a battle with 209 men, and the options page](docs/images/showcase.png)

## Features

- Free frame rate: each picture is shown at the next refresh of the screen. The game itself holds it for a whole number of
  refreshes, so 17 ms of work becomes 33 ms on a 60 Hz screen.
- Steady work for the sky: its slow parts are drawn when the light, the weather or the place of the camera changes, and
  otherwise not in each picture. The graphics card then needs 18.6 ms instead of 20.9 ms.
- The picture keeps its quality. No graphics setting changes, and no game file.
- The battle stays the same. The mod does not touch the simulation.

Measured at 2560x1440 and 60 Hz with an RTX 2070 SUPER, while other programs loaded the PC:

| Scene                        | Both options off | Both options on |
|------------------------------|------------------|-----------------|
| The map view                 | 30.0 FPS         | 47.9 FPS        |
| A tank that fires            | 29.0 FPS         | 36.3 FPS        |
| A battle with 209 men        | 28.1 FPS         | 30.5 FPS        |
| Mius-Front, tanks in a field | 22.5 FPS         | 24.2 FPS        |

The counter of the game is enlarged in the picture. How it was measured, and what was not: [docs/measurements.md](docs/measurements.md).

## Requirements

- Tunisia 1943 or Mius-Front from Steam, on Windows 11 or on Linux with Proton.
- [Graviteam Tactics Modkit](https://github.com/MattFor/graviteam-tactics-modkit) 1.5.0 or later, which loads the mod.

## Install

Run this in the game folder (Steam: Manage, Browse local files). The first zip is the modkit:

```sh
curl -LO https://github.com/MattFor/graviteam-tactics-modkit/releases/latest/download/graviteam-tactics-modkit.zip
curl -LO https://github.com/MattFor/graviteam-tactics-performance/releases/latest/download/graviteam-tactics-performance.zip
unzip graviteam-tactics-modkit.zip
unzip graviteam-tactics-performance.zip
```

On Windows, extract both zips into the game folder and start the game as usual.

On Linux, set the Steam launch options to `WINEDLLOVERRIDES="dinput8,dbghelp=n,b" %command%` for the first start.
The modkit saves this setting. Then clear them.

## Usage

Both options are on after the install. `Insert` opens the options of all mods, and the page `Performance` has these two:

| Option                  | On                                                   | Off                                    |
|-------------------------|------------------------------------------------------|----------------------------------------|
| Steady work for the sky | The slow parts of the sky are drawn when they change | The game draws them in each frame      |
| Free frame rate         | More pictures, at less even steps                    | Fewer pictures, each for the same time |

The mod changes nothing when a game update brings an engine that it does not know. `modkit/modkit.log` then says so.

## Building

With CMake and MinGW-w64:

```sh
cmake --preset mingw && cmake --build --preset mingw
cmake --install build --prefix "GAME FOLDER"
tests/battle    # switches both parts in the saved battle; needs the modkit's gtctl on PATH
```

## Removal

Delete `performance.dll` and `performance.ini` from `modkit/mods` in the game folder.

## License

MIT, see [LICENSE](LICENSE). By [MattFor](https://github.com/MattFor).

This project is not affiliated with [Graviteam](https://graviteam.com/). It holds no game files.
