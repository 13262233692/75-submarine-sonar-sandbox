#pragma once

#include "CoreMinimal.h"
#include "NiagaraDataInterface.h"
#include "Sonar/SonarRayTracing.h"
#include "NiagaraDataInterfaceSonarRays.generated.h"

class USonarArrayComponent;

USTRUCT(BlueprintType)
struct FNiagaraSonarRayData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Niagara|Sonar")
	FVector Position = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category = "Niagara|Sonar")
	float TransmissionLoss = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Niagara|Sonar")
	float TravelTime = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Niagara|Sonar")
	float Intensity = 1.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Niagara|Sonar")
	int32 RayIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Niagara|Sonar")
	float PointIndex = 0.0f;
};

UCLASS(EditInlineNew, Category = "Sonar", meta = (DisplayName = "Sonar Rays Data Interface"))
class SUBMARINESONAR_API UNiagaraDataInterfaceSonarRays : public UNiagaraDataInterface
{
	GENERATED_UCLASS_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar")
	TObjectPtr<USonarArrayComponent> SonarArraySource = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar", meta = (ClampMin = "1"))
	int32 MaxPointsPerRay = 200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar")
	float IntensityMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar")
	float MaxVisualizationLossDB = 80.0f;

	UFUNCTION(BlueprintCallable, Category = "Sonar")
	void UpdateRayDataFromSource();

	UFUNCTION(BlueprintCallable, Category = "Sonar")
	void SetRayData(const TArray<FAcousticRay>& Rays);

	UFUNCTION(BlueprintCallable, Category = "Sonar")
	int32 GetTotalPointCount() const;

	UFUNCTION(BlueprintCallable, Category = "Sonar")
	TArray<FNiagaraSonarRayData> GetFlattenedRayData() const;

	UFUNCTION(BlueprintCallable, Category = "Sonar")
	void GetEnvelopeTriangles(TArray<FVector>& OutVertices, TArray<int32>& OutIndices, TArray<FLinearColor>& OutColors) const;

	virtual bool Equals(const UNiagaraDataInterface* Other) const override;

protected:
	virtual void GetFunctions(TArray<FNiagaraFunctionSignature>& OutFunctions) override;

#if WITH_EDITORONLY_DATA
	virtual void GetCommonHLSL(FString& OutHLSL) override;
	virtual bool GetFunctionHLSL(const FNiagaraDataInterfaceGPUParamInfo& ParamInfo,
		const FNiagaraDataInterfaceGeneratedFunction& FunctionInfo,
		int32 FunctionInstanceIndex, FString& OutHLSL) override;
#endif

public:
	UPROPERTY()
	TArray<FNiagaraSonarRayData> CachedFlattenedData;

	UPROPERTY()
	TArray<FAcousticRay> CachedRays;

private:
	float ComputeIntensityFromLoss(float TransmissionLoss) const;
};
