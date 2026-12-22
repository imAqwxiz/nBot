# nBot
Geometry Dash 2.2091 macro recorder and player (Geode 6.1.0).

## Status
| Part | State |
|---|---|
| .nbm format, analyzer, engine | unit tested on Linux (g++) |
| Game hooks, UI, Windows and Android builds | written, NOT yet built or tested |
| Linux (Wine), macOS, iOS | untested |
| Editor, comparison, extensions, speed/seek controls | not implemented |

## Use
Open nBot from the main menu, type a name, press Record (or Play), close it and enter a level.
A recording saves on level complete, quit or Stop.

## Build
Push to GitHub and download the artifact from Actions, or run `geode build` with the SDK.

## Test
    g++ -std=c++20 tests/test.cpp shared/nbm.cpp src/core.cpp -o t && ./t
