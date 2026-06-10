#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "SoundSpeedProfile.generated.h"

USTRUCT(BlueprintType)
struct FOceanLayerParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean|Layer")
	float LayerStartDepth = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean|Layer")
	float LayerEndDepth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean|Layer", meta = (ClampMin = "-2.0", ClampMax = "40.0"))
	float TemperatureCelsius = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean|Layer", meta = (ClampMin = "0.0", ClampMax = "42.0"))
	float SalinityPSU = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean|Layer")
	float TemperatureGradient = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean|Layer")
	float SalinityGradient = 0.0f;
};

USTRUCT(BlueprintType)
struct FSSPSamplePoint
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Ocean|SSP")
	float Depth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Ocean|SSP")
	float SoundSpeed = 1500.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Ocean|SSP")
	float Temperature = 15.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Ocean|SSP")
	float Salinity = 35.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Ocean|SSP")
	float SoundSpeedGradient = 0.0f;
};

UCLASS(BlueprintType, ClassGroup = (OceanSim), meta = (BlueprintSpawnableComponent))
class SUBMARINESONAR_API USoundSpeedProfile : public UObject
{
	GENERATED_BODY()

public:
	USoundSpeedProfile();

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	void InitializeWithPreset(int32 PresetIndex = 0);

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	void SetOceanLayers(const TArray<FOceanLayerParams>& InLayers);

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	float GetSoundSpeedAtDepth(float DepthMeters) const;

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	float GetSoundSpeedGradientAtDepth(float DepthMeters) const;

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	FSSPSamplePoint GetFullSampleAtDepth(float DepthMeters) const;

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	float GetSOFARAxisDepth() const;

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	float GetSoundSpeedAtSOFARAxis() const;

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	TArray<FSSPSamplePoint> GenerateProfileSamples(float MinDepth, float MaxDepth, float StepMeters = 1.0f) const;

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	void SetGlobalTemperatureOffset(float Offset) { GlobalTemperatureOffset = Offset; bProfileDirty = true; }

	UFUNCTION(BlueprintCallable, Category = "Ocean|SSP")
	void SetGlobalSalinityOffset(float Offset) { GlobalSalinityOffset = Offset; bProfileDirty = true; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean|SSP")
	TArray<FOceanLayerParams> OceanLayers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ocean|SSP")
	float MaxOceanDepth = 5000.0f;

private:
	void RebuildCachedProfile() const;
	void InitializeDefaultLayers();

	float MackenzieSoundSpeed(float Temperature, float Salinity, float Depth) const;
	float LinearInterpolateInLayer(float Depth, const FOceanLayerParams& Layer, float StartTemp, float StartSal) const;

	mutable TArray<FSSPSamplePoint> CachedProfile;
	mutable bool bProfileDirty = true;
	mutable float CachedSOFARAxisDepth = 1000.0f;
	mutable float CachedSOFARSpeed = 1480.0f;

	float GlobalTemperatureOffset = 0.0f;
	float GlobalSalinityOffset = 0.0f;

	static constexpr float SAMPLE_RESOLUTION = 0.5f;
};
