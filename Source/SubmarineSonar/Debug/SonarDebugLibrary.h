#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Sonar/SonarRayTracing.h"
#include "SonarDebugLibrary.generated.h"

UCLASS()
class SUBMARINESONAR_API USonarDebugLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug", meta = (WorldContext = "WorldContextObject"))
	static void DrawRayPaths(const UObject* WorldContextObject, const TArray<FAcousticRay>& Rays,
		FLinearColor Color = FLinearColor(0.0f, 1.0f, 0.3f, 1.0f),
		float Thickness = 2.0f, float Duration = -1.0f, bool bDepthTest = true);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug", meta = (WorldContext = "WorldContextObject"))
	static void DrawRayPoints(const UObject* WorldContextObject, const TArray<FAcousticRay>& Rays,
		float PointSize = 5.0f, float Duration = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug", meta = (WorldContext = "WorldContextObject"))
	static void DrawTurningPoints(const UObject* WorldContextObject, const TArray<FAcousticRay>& Rays,
		FLinearColor Color = FLinearColor(1.0f, 0.5f, 0.0f, 1.0f),
		float Size = 20.0f, float Duration = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug", meta = (WorldContext = "WorldContextObject"))
	static void DrawTransmissionLossColors(const UObject* WorldContextObject, const TArray<FAcousticRay>& Rays,
		float MaxLossDB = 100.0f, float Thickness = 3.0f, float Duration = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug")
	static FString GetRayTerminationReasonString(ERayTerminationReason Reason);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug")
	static FString GetRayStatisticsString(const TArray<FAcousticRay>& Rays);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug")
	static int32 CountRaysByTermination(const TArray<FAcousticRay>& Rays, ERayTerminationReason Reason);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug")
	static float GetAverageStepsPerRay(const TArray<FAcousticRay>& Rays);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug")
	static float GetAverageRangeKm(const TArray<FAcousticRay>& Rays);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug")
	static float GetMaxRangeKm(const TArray<FAcousticRay>& Rays);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug")
	static float GetAverageTransmissionLoss(const TArray<FAcousticRay>& Rays);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug")
	static FLinearColor GetLossColor(float TransmissionLossDB, float MaxLossDB = 100.0f);
};
