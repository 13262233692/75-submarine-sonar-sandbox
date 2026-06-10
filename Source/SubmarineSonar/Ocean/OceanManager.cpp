#include "Ocean/OceanManager.h"
#include "SubmarineSonar.h"
#include "Engine/World.h"
#include "Engine/Engine.h"

TMap<TWeakObjectPtr<UWorld>, TWeakObjectPtr<UOceanManager>> UOceanManager::WorldManagers;

UOceanManager* UOceanManager::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TWeakObjectPtr<UOceanManager>* Existing = WorldManagers.Find(World);
	if (Existing && Existing->IsValid())
	{
		UOceanManager* Mgr = Existing->Get();
		if (!Mgr->bInitialized)
		{
			Mgr->Initialize();
		}
		return Mgr;
	}

	UOceanManager* NewManager = NewObject<UOceanManager>();
	NewManager->Initialize();
	WorldManagers.Add(World, NewManager);
	return NewManager;
}

void UOceanManager::Initialize()
{
	if (bInitialized)
	{
		return;
	}

	SSP = NewObject<USoundSpeedProfile>(this);
	SSP->InitializeWithPreset(0);
	OceanFloorDepth = 4000.0f;
	SurfaceWaveAmplitude = 1.5f;
	bInitialized = true;

	UE_LOG(LogSubmarineSonar, Log, TEXT("OceanManager initialized: SOFAR axis at %.1fm, speed %.1fm/s"),
		SSP->GetSOFARAxisDepth(), SSP->GetSoundSpeedAtSOFARAxis());
}

void UOceanManager::SetOceanPreset(int32 PresetIndex)
{
	if (SSP)
	{
		SSP->InitializeWithPreset(PresetIndex);
	}
}

float UOceanManager::GetSoundSpeedAtDepth(float DepthMeters) const
{
	if (SSP)
	{
		return SSP->GetSoundSpeedAtDepth(DepthMeters);
	}
	return 1500.0f;
}
