# Modular Stations Gantry Fix

A Satisfactory mod that stops the crash when you look at a **Modular Stations** 2.0.6 gantry on game 1.2.5.1
(CL 520140). It rebuilds the one broken Modular Stations class against the current game files. When Modular Stations
is updated for the current game, this mod detects it and does nothing.

Install it on the server and on every client, next to Modular Stations 2.0.6.

- Player-facing text: [Docs/Release/FullDescription.md](Docs/Release/FullDescription.md)
- How it works: [Docs/Architecture.md](Docs/Architecture.md)
- Changes: [Docs/Release/Changelog.md](Docs/Release/Changelog.md)

Modular Stations is made by narybelieve. This mod contains none of its assets or code. It carries a rewrite of one
function, made from reading the 2.0.6 binary.

Package: `Tools\BuildScripts\sfmod package ModularStationsGantryFix [local]` in the modding workspace.
