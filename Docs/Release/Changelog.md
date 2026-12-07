# 1.1.0

- Fix: Modular Stations' left-hand train station no longer stays blocked after a save loads. That station forgot the
  train docked at it, so the train drove off while the station still counted it as docked and no train could dock
  there again. On load the mod now re-docks the train standing at the station, or frees a station whose train stands
  elsewhere. Stations already blocked in a save are freed on the next load. Works with any Modular Stations version.

# 1.0.0

- First release: stops the crash when looking at a Modular Stations 2.0.6 gantry on game 1.2.5.1. The gantry's code is
  rebuilt against the current game files before the game creates any gantry. Does nothing once Modular Stations is
  updated for the current game. Needed on the server and every client.
