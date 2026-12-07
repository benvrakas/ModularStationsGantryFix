# Modular Stations Gantry Fix

Fixes two Modular Stations problems until Modular Stations itself fixes them.

## Blocked stations after a load

When a save loads, Modular Stations' **left-hand** train station forgets the train docked at it. The train drives off,
but the station still counts it as docked, so no train can dock there again. Trains queue in front of the station for
hours, or for good.

This mod checks every train station right after the save loads:

- If the station's train is standing at it, the train is docked again, as the game does for its own stations.
- If the station holds a train that stands somewhere else, the station is freed. The train is not touched.

Stations that are already blocked in your save are freed the next time it loads. This part works with every Modular
Stations version and only runs on the server (or the host). Each fix is written to the log.

## Gantry crash (Modular Stations 2.0.6)

Modular Stations 2.0.6 was built before game update 1.2.5.1. Since that update the game crashes as soon as you look at
one of its gantry pieces. Underneath, the gantry is built with the old layout of a game class that changed.

This mod rebuilds that one piece of Modular Stations against the current game files, so gantries work again:

- Your gantries and saves stay exactly as they are. You can remove the mod at any time.
- When Modular Stations is updated for the current game, this mod notices and switches itself off.
- It only acts on Modular Stations **2.0.6**. With any other version it changes nothing and says so in the log.

## Install

Next to Modular Stations, on the **server and every client**.

## Credits

Modular Stations is made by **narybelieve**. This mod contains none of its assets or code. It carries a rewrite of the
gantry's one function, made by reading the 2.0.6 binary, so the gantry behaves exactly as it does in Modular Stations.
The station fix runs the game's own station load step, which the left-hand station skips.
Please report Modular Stations problems to its author, and problems with this fix here:
https://github.com/benvrakas/ModularStationsGantryFix/issues
