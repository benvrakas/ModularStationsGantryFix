#include "MSGFGantryPatch.h"

#include "Buildables/FGBuildableFactory.h"
#include "FGBuildableSubsystem.h"
#include "FGPowerConnectionComponent.h"
#include "GameFramework/Actor.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/DelayedAutoRegister.h"
#include "ModularStationsGantryFixModule.h"
#include "UObject/Class.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	const TCHAR* const GantryClassPath = TEXT("/Script/ModularStations.FGBuildableFactory_sparkball");
	const TCHAR* const ModularStationsPluginName = TEXT("ModularStations");
	const TCHAR* const SupportedVersion = TEXT("2.0.6");

	// Range Modular Stations 2.0.6 passes to GetNearestBuildables (its range field is never set).
	constexpr float NearbySearchRange = 0.0f;
	// Squared distance (cm^2) below which two hidden power connections count as the same spot.
	constexpr double SameSpotDistanceSquared = 1.0;

	// Gives write access to private UClass members through explicit template instantiation.
	template <auto Member, typename Tag>
	struct TPrivateMember
	{
		friend constexpr auto GetPrivateMember(Tag) { return Member; }
	};

	struct FClassConstructorTag
	{
		friend constexpr auto GetPrivateMember(FClassConstructorTag);
	};

	struct FVTableHelperCtorCallerTag
	{
		friend constexpr auto GetPrivateMember(FVTableHelperCtorCallerTag);
	};

	template struct TPrivateMember<&UClass::ClassConstructor, FClassConstructorTag>;
	template struct TPrivateMember<&UClass::ClassVTableHelperCtorCaller, FVTableHelperCtorCallerTag>;

	// Modular Stations 2.0.6's AFGBuildableFactory_sparkball, compiled against the current game headers.
	class FMSGFGantry final : public AFGBuildableFactory
	{
	public:
		FMSGFGantry() = default;

		virtual void BeginPlay() override;
	};

	static_assert(sizeof(FMSGFGantry) == sizeof(AFGBuildableFactory), "The gantry must not add members to AFGBuildableFactory");

	// Joins the gantry's own power connections, then joins each hidden one to hidden connections of other buildables at the same spot.
	void FMSGFGantry::BeginPlay()
	{
		AFGBuildableFactory::BeginPlay();

		TInlineComponentArray<UFGPowerConnectionComponent*> Connections;
		GetComponents(Connections);
		UE_LOG(LogModularStationsGantryFix, Verbose, TEXT("Gantry %s began play with %d power connections"), *GetName(), Connections.Num());

		if (!HasAuthority() || Connections.Num() == 0)
		{
			return;
		}

		UFGPowerConnectionComponent* const FirstConnection = Connections[0];
		for (UFGPowerConnectionComponent* Connection : Connections)
		{
			if (Connection != FirstConnection)
			{
				Connection->AddHiddenConnection(FirstConnection);
			}
		}

		AFGBuildableSubsystem* const BuildableSubsystem = AFGBuildableSubsystem::Get(GetWorld());
		if (!BuildableSubsystem)
		{
			UE_LOG(LogModularStationsGantryFix, Warning, TEXT("Gantry %s: no buildable subsystem, so it is not joined to neighbouring power connections"), *GetName());
			return;
		}

		for (UFGPowerConnectionComponent* Connection : Connections)
		{
			if (!Connection->IsHidden())
			{
				continue;
			}

			const FVector Location = Connection->GetComponentLocation();
			TArray<AFGBuildable*> NearbyBuildables;
			BuildableSubsystem->GetNearestBuildables(NearbyBuildables, Location, NearbySearchRange);

			for (AFGBuildable* Buildable : NearbyBuildables)
			{
				if (!Buildable || Buildable == this)
				{
					continue;
				}

				TInlineComponentArray<UFGPowerConnectionComponent*> OtherConnections;
				Buildable->GetComponents(OtherConnections);
				for (UFGPowerConnectionComponent* Other : OtherConnections)
				{
					if (Other->IsHidden() && FVector::DistSquared(Other->GetComponentLocation(), Location) < SameSpotDistanceSquared)
					{
						Connection->AddHiddenConnection(Other);
					}
				}
			}
		}
	}

	// Class constructor installed on the gantry class: builds an FMSGFGantry in the allocated object.
	void ConstructGantry(const FObjectInitializer& ObjectInitializer)
	{
		new ((EInternal*)ObjectInitializer.GetObj()) FMSGFGantry;
	}

	// Vtable helper installed on the gantry class; only hot reload calls it, which a packaged game doesn't have.
	UObject* ConstructGantryForVTable(FVTableHelper& Helper)
	{
		return nullptr;
	}

	enum class EPatchState : uint8
	{
		NotSeen,
		Patched,
		NotNeeded,
		Refused,
	};

	EPatchState PatchState = EPatchState::NotSeen;
	FDelegateHandle RegisteredHandle;

	FString GetModularStationsVersion()
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(ModularStationsPluginName);
		return Plugin.IsValid() ? Plugin->GetDescriptor().VersionName : FString();
	}

	// Patches the gantry class if it is registered, stale and has no class default object yet. Returns false if the class isn't registered.
	bool TryPatch()
	{
		UClass* const GantryClass = FindObject<UClass>(nullptr, GantryClassPath);
		if (!GantryClass)
		{
			return false;
		}

		const int32 RegisteredSize = GantryClass->GetPropertiesSize();
		const int32 CurrentSize = static_cast<int32>(sizeof(FMSGFGantry));
		const FString Version = GetModularStationsVersion();

		if (GantryClass->GetSuperClass() != AFGBuildableFactory::StaticClass())
		{
			PatchState = EPatchState::Refused;
			UE_LOG(LogModularStationsGantryFix, Error, TEXT("Modular Stations %s: %s no longer derives from AFGBuildableFactory (parent %s). Not patched."),
				*Version, GantryClassPath, *GetNameSafe(GantryClass->GetSuperClass()));
			return true;
		}

		if (RegisteredSize >= CurrentSize)
		{
			PatchState = EPatchState::NotNeeded;
			UE_LOG(LogModularStationsGantryFix, Log, TEXT("Modular Stations %s is built for this game version (gantry size %d, game factory size %d). Nothing to fix."),
				*Version, RegisteredSize, CurrentSize);
			return true;
		}

		if (Version != SupportedVersion)
		{
			PatchState = EPatchState::Refused;
			UE_LOG(LogModularStationsGantryFix, Error, TEXT("Modular Stations %s has a stale gantry class (size %d, needs %d), but this fix only carries the gantry code of %s. Not patched: looking at a gantry can still crash."),
				*Version, RegisteredSize, CurrentSize, SupportedVersion);
			return true;
		}

		if (GantryClass->GetDefaultObject(false))
		{
			PatchState = EPatchState::Refused;
			UE_LOG(LogModularStationsGantryFix, Error, TEXT("The gantry class default object was built before this fix loaded. Not patched: looking at a gantry can still crash."));
			return true;
		}

		GantryClass->*GetPrivateMember(FClassConstructorTag{}) = &ConstructGantry;
		GantryClass->*GetPrivateMember(FVTableHelperCtorCallerTag{}) = &ConstructGantryForVTable;
		GantryClass->PropertiesSize = CurrentSize;
		GantryClass->MinAlignment = static_cast<int16>(alignof(FMSGFGantry));

		PatchState = EPatchState::Patched;
		UE_LOG(LogModularStationsGantryFix, Log, TEXT("Patched the Modular Stations %s gantry class: size %d -> %d, constructor rebuilt against the current game."),
			*Version, RegisteredSize, CurrentSize);
		return true;
	}

	void OnCompiledInObjectsRegistered(FName Package, ECompiledInUObjectsRegisteredStatus Status)
	{
		if (Status == ECompiledInUObjectsRegisteredStatus::PreCDO && PatchState == EPatchState::NotSeen)
		{
			TryPatch();
		}
	}

	FDelayedAutoRegisterHelper RegisterGantryPatch(EDelayedRegisterRunPhase::PreObjectSystemReady, []
	{
		RegisteredHandle = FCoreUObjectDelegates::CompiledInUObjectsRegisteredDelegate.AddStatic(&OnCompiledInObjectsRegistered);
	});
}

void MSGFGantryPatch::ReportAtStartup()
{
	if (PatchState == EPatchState::NotSeen && !TryPatch())
	{
		UE_LOG(LogModularStationsGantryFix, Warning, TEXT("Modular Stations is not loaded (%s not found). Nothing to fix."), GantryClassPath);
		return;
	}
	if (PatchState == EPatchState::Patched)
	{
		UE_LOG(LogModularStationsGantryFix, Log, TEXT("Gantry fix active"));
	}
}

void MSGFGantryPatch::Unregister()
{
	FCoreUObjectDelegates::CompiledInUObjectsRegisteredDelegate.Remove(RegisteredHandle);
	RegisteredHandle.Reset();
}
