#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SonarGameMode.generated.h"

class UOceanManager;

UCLASS()
class SUBMARINESONAR_API ASonarGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASonarGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Game")
	UOceanManager* GetOceanManager() const { return OceanManager; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Game")
	int32 DefaultOceanPresetIndex = 0;

protected:
	UPROPERTY()
	TObjectPtr<UOceanManager> OceanManager = nullptr;
};
