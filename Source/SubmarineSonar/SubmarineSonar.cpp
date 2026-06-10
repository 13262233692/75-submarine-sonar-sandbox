#include "SubmarineSonar.h"
#include "CoreMinimal.h"

DEFINE_LOG_CATEGORY(LogSubmarineSonar);

void FSubmarineSonarModule::StartupModule()
{
	UE_LOG(LogSubmarineSonar, Log, TEXT("SubmarineSonar module started - High-fidelity ocean sonar simulation"));
}

void FSubmarineSonarModule::ShutdownModule()
{
	UE_LOG(LogSubmarineSonar, Log, TEXT("SubmarineSonar module shutdown"));
}

IMPLEMENT_PRIMARY_GAME_MODULE(FSubmarineSonarModule, SubmarineSonar, "SubmarineSonar");
