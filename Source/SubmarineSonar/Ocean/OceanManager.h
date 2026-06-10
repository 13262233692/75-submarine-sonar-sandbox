#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Ocean/SoundSpeedProfile.h"
#include "OceanManager.generated.h"

UCLASS()
class SUBMARINESONAR_API UOceanManager : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ocean", meta = (WorldContext = "WorldContextObject"))
	static UOceanManager* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Ocean")
	USoundSpeedProfile* GetSoundSpeedProfile() { return SSP; }

	UFUNCTION(BlueprintCallable, Category = "Ocean")
	void SetOceanPreset(int32 PresetIndex);

	UFUNCTION(BlueprintCallable, Category = "Ocean")
	float GetSoundSpeedAtDepth(float DepthMeters) const;

	UFUNCTION(BlueprintCallable, Category = "Ocean")
	float GetOceanFloorDepth() const { return OceanFloorDepth; }

	UFUNCTION(BlueprintCallable, Category = "Ocean")
	void SetOceanFloorDepth(float Depth) { OceanFloorDepth = FMath::Max(10.0f, Depth); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean")
	float OceanFloorDepth = 4000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean")
	float SurfaceWaveAmplitude = 1.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ocean")
	TObjectPtr<USoundSpeedProfile> SSP = nullptr;

private:
	void Initialize();
	bool bInitialized = false;

	static TMap<TWeakObjectPtr<UWorld>, TWeakObjectPtr<UOceanManager>> WorldManagers;
};
