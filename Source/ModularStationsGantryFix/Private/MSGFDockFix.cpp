#include "MSGFDockFix.h"

#include "Buildables/FGBuildableRailroadStation.h"
#include "Buildables/FGBuildableRailroadTrack.h"
#include "FGLocomotive.h"
#include "FGSaveInterface.h"
#include "FGTrain.h"
#include "FGTrainStationIdentifier.h"
#include "ModularStationsGantryFixModule.h"
#include "Patching/NativeHookManager.h"

namespace
{
	FString StationName(const AFGBuildableRailroadStation* Station)
	{
		const AFGTrainStationIdentifier* Id = Station->GetStationIdentifier();
		return Id ? FString::Printf(TEXT("%s (%s)"), *Id->GetStationName().ToString(), *Station->GetName()) : Station->GetName();
	}

	FString TrainName(const AFGTrain* Train, const AFGLocomotive* Locomotive)
	{
		return Train ? FString::Printf(TEXT("%s (%s)"), *Train->GetTrainName().ToString(), *Locomotive->GetName()) : Locomotive->GetName();
	}
}

void FMSGFDockFix::Install()
{
#if WITH_EDITOR
	UE_LOG(LogModularStationsGantryFix, Log, TEXT("Editor build: station load fix not installed"));
#else
	static bool bInstalled = false;
	if (bInstalled)
	{
		return;
	}
	bInstalled = true;

	SUBSCRIBE_METHOD_AFTER(IFGSaveInterface::Execute_PostLoadGame, [](UObject* Object, int32 SaveVersion, int32 GameVersion)
	{
		if (AFGBuildableRailroadStation* Station = Cast<AFGBuildableRailroadStation>(Object))
		{
			AfterStationLoad(Station, SaveVersion, GameVersion);
		}
	});
	UE_LOG(LogModularStationsGantryFix, Log, TEXT("Station load fix installed"));
#endif
}

void FMSGFDockFix::AfterStationLoad(AFGBuildableRailroadStation* Station, int32 SaveVersion, int32 GameVersion)
{
	if (!IsValid(Station) || !Station->HasAuthority())
	{
		return;
	}
	AFGLocomotive* Locomotive = Station->mDockingLocomotive;
	if (!IsValid(Locomotive))
	{
		return;
	}
	AFGTrain* Train = Locomotive->GetTrain();
	if (IsValid(Train) && Train->IsDocked() && Train->mDockedAtStation == Station)
	{
		return;
	}
	const AFGBuildableRailroadTrack* StationTrack = Station->GetTrackPosition().Track.Get();
	const bool bStandsHere = StationTrack && Locomotive->GetTrackPosition().Track.Get() == StationTrack;
	if (bStandsHere && IsValid(Train))
	{
		Station->AFGBuildableRailroadStation::PostLoadGame_Implementation(SaveVersion, GameVersion);
		UE_LOG(LogModularStationsGantryFix, Log, TEXT("Station %s: re-docked %s, which stands at it (%d platforms waiting)"),
			*StationName(Station), *TrainName(Train, Locomotive), Station->mDockedPlatformList.Num());
		return;
	}
	const TArray<TObjectPtr<AFGBuildableTrainPlatform>> Platforms = Station->mDockedPlatformList;
	Station->mDockingLocomotive = nullptr;
	Station->AFGBuildableRailroadStation::PostLoadGame_Implementation(SaveVersion, GameVersion);
	int32 Cancelled = 0;
	for (AFGBuildableTrainPlatform* Platform : Platforms)
	{
		if (IsValid(Platform) && Platform != Station && Platform->mStationDockingMaster == Station)
		{
			Platform->CancelDockingSequence();
			++Cancelled;
		}
	}
	UE_LOG(LogModularStationsGantryFix, Warning, TEXT("Station %s: released its dock of %s, which stands elsewhere (%d platforms cancelled)"),
		*StationName(Station), *TrainName(IsValid(Train) ? Train : nullptr, Locomotive), Cancelled);
}
