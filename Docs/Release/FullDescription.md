# Modular Stations Gantry Fix

Modular Stations 2.0.6 was built before game update 1.2.5.1. Since that update the game crashes as soon as you look at
one of its gantry pieces. Underneath, the gantry is built with the old layout of a game class that changed.

This mod rebuilds that one piece of Modular Stations against the current game files, so gantries work again. It does
nothing else:

- Your stations, gantries and saves stay exactly as they are. You can remove the mod at any time.
- When Modular Stations is updated for the current game, this mod notices and switches itself off.
- It only acts on Modular Stations **2.0.6**. With any other version it changes nothing and says so in the log.

## Install

Next to Modular Stations 2.0.6, on the **server and every client**.

## Credits

Modular Stations is made by **narybelieve**. This mod contains none of its assets or code. It carries a rewrite of the
gantry's one function, made by reading the 2.0.6 binary, so the gantry behaves exactly as it does in Modular Stations.
Please report Modular Stations problems to its author, and problems with this fix here:
https://github.com/benvrakas/ModularStationsGantryFix/issues
