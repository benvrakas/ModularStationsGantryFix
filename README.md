# Modular Stations Gantry Fix

A Satisfactory mod with fixes for **Modular Stations**:

- Its left-hand train station skips the game's load step that re-docks the saved train, so the station stays blocked
  after every load. This mod re-docks the train, or frees a station whose train stands elsewhere.
- It stops the crash when you look at a Modular Stations 2.0.6 gantry on game 1.2.5.1 (CL 520140), by rebuilding the
  one broken class against the current game files. With any other Modular Stations version that part does nothing.

Install it on the server and on every client, next to Modular Stations.

- Player-facing text: [Docs/Release/FullDescription.md](Docs/Release/FullDescription.md)
- How it works: [Docs/Architecture.md](Docs/Architecture.md)
- Changes: [Docs/Release/Changelog.md](Docs/Release/Changelog.md)

Modular Stations is made by narybelieve. This mod contains none of its assets or code. It carries a rewrite of one
function, made from reading the 2.0.6 binary.

Package: `Tools\BuildScripts\sfmod package ModularStationsGantryFix [local]` in the modding workspace.
