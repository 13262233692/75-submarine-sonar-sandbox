#include "SonarGameMode.h"
#include "SubmarineSonar.h"
#include "Ocean/OceanManager.h"
#include "Submarine/SubmarinePawn.h"

ASonarGameMode::ASonarGameMode()
{
	DefaultOceanPresetIndex = 0;

	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/Blueprints/BP_SubmarinePawn"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
	else
	{
		DefaultPawnClass = ASubmarinePawn::StaticClass();
	}
}

void ASonarGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	OceanManager = UOceanManager::Get(this);
	if (OceanManager)
	{
		OceanManager->SetOceanPreset(DefaultOceanPresetIndex);
	}
}

void ASonarGameMode::StartPlay()
{
	Super::StartPlay();

	if (!OceanManager)
	{
		OceanManager = UOceanManager::Get(this);
	}

	UE_LOG(LogSubmarineSonar, Log, TEXT("SonarGameMode started - High-fidelity ocean sonar simulation ready"));
}
