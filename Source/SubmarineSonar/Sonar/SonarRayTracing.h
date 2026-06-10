#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "SoundSpeedProfile.h"
#include "SonarRayTracing.generated.h"

UENUM(BlueprintType)
enum class ERayTerminationReason : uint8
{
	None UMETA(Hidden),
	MaxRangeReached,
	MaxDepthReached,
	SurfaceReflectionLimit,
	BottomReflectionLimit,
	ShadowZone,
	InvalidRay
};

USTRUCT(BlueprintType)
struct FRayPoint
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	FVector Position = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float Depth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float Range = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float TravelTime = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float GrazingAngleDeg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float SoundSpeed = 1500.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float TransmissionLoss = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	int32 SurfaceBounces = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	int32 BottomBounces = 0;
};

USTRUCT(BlueprintType)
struct FAcousticRay
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	int32 RayID = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float LaunchAngleDeg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	TArray<FRayPoint> PathPoints;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	ERayTerminationReason TerminationReason = ERayTerminationReason::None;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float TotalRange = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float TotalTravelTime = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	float TotalTransmissionLoss = 0.0f;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Ray")
	float GetCurvatureRadiusAtPoint(int32 PointIndex) const;
};

USTRUCT(BlueprintType)
struct FRayTracingConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	float StepSizeMeters = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	float MaxRangeKilometers = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	float MaxDepthMeters = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	int32 MaxSurfaceReflections = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	int32 MaxBottomReflections = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	float SurfaceReflectionLossDB = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	float BottomReflectionLossDB = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	float AbsorptionCoefficientDBperKm = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	float SpreadingLossCoefficient = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	bool bEnableGeometricSpreading = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	bool bEnableAbsorption = true;
};

UCLASS(BlueprintType, ClassGroup = (SonarSim))
class SUBMARINESONAR_API USonarRayTracing : public UObject
{
	GENERATED_BODY()

public:
	USonarRayTracing();

	UFUNCTION(BlueprintCallable, Category = "Sonar|Tracing")
	void Initialize(USoundSpeedProfile* InSSP, const FRayTracingConfig& InConfig);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Tracing")
	FAcousticRay TraceSingleRay(const FVector& LaunchPosition, float LaunchAngleDeg, float AzimuthAngleDeg = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Tracing")
	TArray<FAcousticRay> TraceRayFan(const FVector& LaunchPosition,
		float MinAngleDeg, float MaxAngleDeg, int32 NumRays,
		float AzimuthAngleDeg = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Tracing")
	TArray<FVector> GenerateEnvelopeSurfacePoints(const TArray<FAcousticRay>& Rays, int32 Subdivisions = 4) const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Tracing")
	void SetTracingConfig(const FRayTracingConfig& NewConfig) { Config = NewConfig; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Tracing")
	FRayTracingConfig GetTracingConfig() const { return Config; }

	UPROPERTY()
	TObjectPtr<USoundSpeedProfile> SSP = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	FRayTracingConfig Config;

private:
	void AdvanceRayStep(FRayPoint& CurrentPoint, float& CurrentAngleRad, float SnellConstant,
		int32& SurfaceBounces, int32& BottomBounces, float& CumulativeLoss) const;

	float ComputeSnellConstant(float Depth, float LaunchAngleDeg) const;
	float ComputeGrazingAngle(float CurrentAngleRad) const;
	float ComputeTransmissionLoss(float RangeKm, float Depth) const;
	bool CheckTermination(const FRayPoint& Point, int32 SurfaceBounces, int32 BottomBounces,
		ERayTerminationReason& OutReason) const;
	void HandleSurfaceReflection(FRayPoint& Point, float& AngleRad, int32& BounceCount, float& Loss) const;
	void HandleBottomReflection(FRayPoint& Point, float& AngleRad, int32& BounceCount, float& Loss) const;
};
