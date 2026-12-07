# Architecture

## The crash

Modular Stations 2.0.6 (`GameVersion >=502094`) was compiled against the CL 502094 headers. Game 1.2.5.1 (CL 520140)
changed `AFGBuildableFactory`:

- a fourth interface base, `IFGFactoryConnectionStateOwner` (one more vtable pointer, at 0x620), and
- a replicated member `FFGFactoryConnectionStates mFactoryConnectionStates` (a `uint64`).

`IFGUseableInterface` also gained the native event `GetDependantHighPriorityReplicationActors`, which shifts that
interface's vtable slots.

`AFGBuildableFactory_sparkball` (the gantry pieces, e.g. `Build_GantryCargoRoundFreight_C`) derives from
`AFGBuildableFactory`. As compiled in 2.0.6:

- its registered size is 0x7B8, but the game's `AFGBuildableFactory` alone is now 0x7C0, so the base constructor
  writes past the allocation and the Blueprint subclasses lay out their variables over the base's last 8 bytes;
- its constructor installs 11 interface vtables built from the old headers. The game calls
  `IFGUseableInterface::UpdateUseState` through the stale table and lands on the deleting destructor:
  `Assertion failed: GetFName() == NAME_None` in `UObjectBase::~UObjectBase`, from
  `AFGCharacterPlayer::UpdateBestUsableActor`, as soon as a player looks at a gantry.

Everything else in 2.0.6 was checked against the header diff (CL 502094 to 520140) and the disassembly:

- The holograms (`AFGCarouselHologram`, `AFGCarouselHologramStation`, `AFGMiddleGantryHologram`,
  `AFGMiddleStationHologram`), `UFGAttachmentPoint_SelfAvoidant`, `UFGCDMustSnapToBase`/`ToGantry`,
  `AModularStationsSaveInterface`, `UMSBlueprintFunctionLibrary` and `UModStnsGameInstanceModule` derive from classes
  whose headers didn't change.
- The holograms only read their own and hologram-base fields. Their large offsets (0x860, 0xA28, 0xA50, 0xB08) are
  vtable slots of `AActor`/`AFGBuildable`/`USceneComponent`, which didn't change.
- The railroad hooks (`RefreshPlatformPowerConnectionsFromStation`, `UpdateTrainStation`) read only
  connection-component fields and call exported functions.
- No 2.0.6 code casts to the gantry class.

## The gantry's code

The class has no UPROPERTYs or UFUNCTIONs, and only overrides `BeginPlay`. From the disassembly:

1. `AFGBuildableFactory::BeginPlay()`.
2. Collect its `UFGPowerConnectionComponent`s and log the count (Verbose).
3. With authority (`Role == ROLE_Authority`, `[this+0x170] == 3`):
   - every connection other than the first gets `AddHiddenConnection(first)`;
   - for each hidden connection (`mIsHiddenConnection`, `[conn+0x285]`), ask `AFGBuildableSubsystem::GetNearestBuildables`
     around the connection's location, and for every other buildable's hidden power connection less than 1 cm away
     (squared distance < 1.0), call `AddHiddenConnection` on it.

The range passed to `GetNearestBuildables` is a `double` member at 0x7B0 (the class's only extra member) that nothing
writes, so it is always 0. The port passes 0 to keep the behaviour identical.

## The fix

`FMSGFGantry` is a plain C++ subclass of `AFGBuildableFactory` (no UCLASS, no members) with that `BeginPlay`, compiled
against the current headers. Before the gantry class gets its class default object, `MSGFGantryPatch` changes the
registered `UClass` in place:

- `ClassConstructor` builds an `FMSGFGantry` in the allocated object (placement new, as `InternalConstructor` does);
- `ClassVTableHelperCtorCaller` returns null (only hot reload calls it);
- `PropertiesSize` and `MinAlignment` become those of the current `AFGBuildableFactory`.

The class keeps its name, flags and place in the hierarchy, so the Blueprint subclasses, saves, replication and
Modular Stations' own code see the same class. Only its constructor, vtables and size change. Private `UClass` members
are written through the explicit-instantiation member-pointer idiom.

### Timing

`FCoreUObjectDelegates::CompiledInUObjectsRegisteredDelegate` broadcasts `PreCDO` after the registered classes exist
and before `UObjectLoadAllCompiledInDefaultProperties` runs `Z_Construct_UClass_*` (which doesn't touch the size) and
builds the class default objects. The mod subscribes from an `FDelayedAutoRegisterHelper` at `PreObjectSystemReady`,
which runs just before the engine's first `ProcessNewlyLoadedUObjects`, or immediately if that phase has passed.

In the packaged game the mod DLLs are loaded before that first batch: Modular Stations' class default objects are built
at about 21:52:17 in a typical log, its `StartupModule` runs at 21:52:19. So the patch lands in the same `PreCDO`
broadcast that precedes Modular Stations' class default objects.

`StartupModule` reports the outcome. If no registration was seen it retries once; if the class default object already
exists by then, it logs an error and changes nothing.

### When it acts

All of these must hold, or it logs why and changes nothing:

- `/Script/ModularStations.FGBuildableFactory_sparkball` exists and derives from `AFGBuildableFactory`;
- its registered size is smaller than the current `AFGBuildableFactory` (stale build). A Modular Stations build for the
  current game is at least that size, so the fix turns itself off;
- the Modular Stations plugin's `VersionName` is `2.0.6`, the version whose `BeginPlay` the port reproduces;
- the class default object doesn't exist yet.

## Logs

Category `LogModularStationsGantryFix`. At startup, one of:

- `Patched the Modular Stations 2.0.6 gantry class: size 1976 -> 1984 ...` then `Gantry fix active`;
- `... is built for this game version ... Nothing to fix.`;
- `Modular Stations is not loaded ... Nothing to fix.`;
- an Error saying why it didn't patch (other version, different parent, class default object already built).

`Gantry <name> began play with <n> power connections` is Verbose (`-LogCmds="LogModularStationsGantryFix Verbose"`).

## Blocked stations after a load

### What goes wrong

The game saves a station's docked locomotive (`mDockingLocomotive`) and its docked platforms (`mDockedPlatformList`),
but not the train's side of the dock (`AFGTrain::mDockingState`, `mDockedAtStation`). On load,
`AFGBuildableRailroadStation::PostLoadGame_Implementation` restores the train's side: with a locomotive and platforms it
calls `AFGTrain::OnDocked(station)` (docking state 2, docked at the station).

Modular Stations' left-hand station (`Build_BaseStationLeft_C`) overrides the `PostLoadGame` event in its Blueprint (it
prints `PostLoadGame called; FrontPos = ... BackPos = ...`) and does not call the parent, so that step never runs. The
train loads undocked and drives on; the station keeps the locomotive. `AFGBuildableRailroadStation::CanDock` only checks
that `mDockingLocomotive` is null, so no train can dock there until the stale platforms happen to finish their own
docking sequences, which can take hours. The right-hand station (`Build_BaseStationRight_C`) has no override and
re-docks correctly.

Evidence (IB server, 2026-12-06, SmartTrains 0.64.1 `DOCKLOCK` lines): at two loads, 39 and 43 stations held a docked
locomotive. Every left-hand one (20 and 22) came back with the train undocked; every right-hand one (19 and 21) came
back docked. No train came undocked one-sidedly while running: all stale locks came out of loads, and a station that
was docked correctly when the game saved came back stale if it was a left-hand one.

### The fix

`FMSGFDockFix` hooks `IFGSaveInterface::Execute_PostLoadGame` (called by `UFGSaveSession` for every loaded object) and,
after a train station's load event, on the server:

1. If the station holds no locomotive, or its train counts itself docked at this station, nothing happens. That is the
   state the game's own step leaves, so stations whose Blueprint does call the parent are never touched.
2. If the locomotive stands on the station's own track (`AFGRailroadVehicle::mTrackPosition.Track` equals the
   station's `mRailroadTrack`), it runs the game's own step, `AFGBuildableRailroadStation::PostLoadGame_Implementation`,
   which re-docks the train.
3. Otherwise the lock is stale: the train stands somewhere else. The station forgets the locomotive and runs the
   game's own step for a station without a locomotive (`FinishDockingSequence`, which clears its own docking fields and
   empties the platform list without telling any train). Platforms still in a docking sequence for this station get
   `CancelDockingSequence`; when they finish, their notice reaches a station with no locomotive, which ignores it. The
   train is never told to undock, because it may be docked correctly at another station.

Rule 3 frees the stations already blocked in a save. If a train that stands at its station were ever judged to stand
elsewhere, it would stop with its station freed and dock again through the normal path.
