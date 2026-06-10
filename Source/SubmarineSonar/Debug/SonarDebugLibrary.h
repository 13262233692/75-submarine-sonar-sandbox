#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Sonar/SonarRayTracing.h"
#include "Sonar/SonarEcho.h"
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

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler", meta = (WorldContext = "WorldContextObject"))
	static void DrawDetectedTargets(const UObject* WorldContextObject, const TArray<FSonarEcho>& Echoes,
		float MarkerSize = 30.0f, float Duration = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler", meta = (WorldContext = "WorldContextObject"))
	static void DrawTargetVelocityVectors(const UObject* WorldContextObject, const TArray<FSonarEcho>& Echoes,
		float VectorScale = 1.0f, float Thickness = 3.0f, float Duration = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler", meta = (WorldContext = "WorldContextObject"))
	static void DrawTargetInfoLabels(const UObject* WorldContextObject, const TArray<FSonarEcho>& Echoes,
		float FontScale = 1.0f, float Duration = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler", meta = (WorldContext = "WorldContextObject"))
	static void DrawDopplerColorLegend(const UObject* WorldContextObject, FVector ScreenPosition,
		float MaxDopplerHz = 50.0f, float Scale = 1.0f, float Duration = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler")
	static FLinearColor GetDopplerColor(float DopplerShiftHz, float MaxDopplerHz = 50.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler")
	static FString GetTargetClassificationString(EEchoClassification Classification);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler")
	static FString GetTargetTypeString(ESonarTargetType TargetType);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler")
	static FString GetEchoSummaryString(const FSonarEcho& Echo);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler")
	static FString GetEchoStatisticsString(const TArray<FSonarEcho>& Echoes);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler")
	static int32 CountEchoesByClassification(const TArray<FSonarEcho>& Echoes,
		EEchoClassification Classification);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler")
	static float GetAverageDopplerShift(const TArray<FSonarEcho>& Echoes);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Debug|Doppler")
	static float GetMaxClosingSpeedKnots(const TArray<FSonarEcho>& Echoes);
};
