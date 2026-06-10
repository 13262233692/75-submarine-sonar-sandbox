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
	InvalidRay,
	TransmissionLossThreshold UMETA(DisplayName = "Transmission Loss Threshold"),
	MaxTravelTime UMETA(DisplayName = "Max Travel Time"),
	MaxStepCount UMETA(DisplayName = "Max Step Count"),
	SOFARChannelCycleDetected UMETA(DisplayName = "SOFAR Channel Cycle"),
	CriticalAngleReflection UMETA(DisplayName = "Critical Angle Reflection")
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

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	int32 TurningPoints = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	bool bIsTurningPoint = false;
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

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Ray")
	int32 TotalSteps = 0;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Ray")
	float GetCurvatureRadiusAtPoint(int32 PointIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Ray")
	int32 GetNumTurningPoints() const;
};

USTRUCT(BlueprintType)
struct FRayTracingConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "0.1", ClampMax = "50.0"))
	float StepSizeMeters = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "0.01", ClampMax = "5.0"))
	float MinStepSizeMeters = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "1", ClampMax = "200.0"))
	float MaxRangeKilometers = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "10.0", ClampMax = "10000.0"))
	float MaxDepthMeters = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "0", ClampMax = "20"))
	int32 MaxSurfaceReflections = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "0", ClampMax = "20"))
	int32 MaxBottomReflections = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "0", ClampMax = "30"))
	int32 MaxTurningPoints = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "0", ClampMax = "1000"))
	int32 MaxStepsPerRay = 50000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "1.0", ClampMax = "200.0"))
	float MaxTravelTimeSeconds = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "30.0", ClampMax = "200.0"))
	float MaxTransmissionLossDB = 100.0f;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	bool bEnableAdaptiveStepSize = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "1.1", ClampMax = "5.0"))
	float StepSizeGrowthFactor = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing", meta = (ClampMin = "0.001", ClampMax = "0.1"))
	float CriticalAngleThreshold = 0.005f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	bool bEnableTurningPointRefinement = true;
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
	void SetTracingConfig(const FRayTracingConfig& NewConfig) { Config = NewConfig; ValidateConfig(); }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Tracing")
	FRayTracingConfig GetTracingConfig() const { return Config; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Tracing")
	int32 GetLastTraceTotalSteps() const { return LastTraceTotalSteps; }

	UPROPERTY()
	TObjectPtr<USoundSpeedProfile> SSP = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Tracing")
	FRayTracingConfig Config;

private:
	struct FAdvanceResult
	{
		bool bHitSurface = false;
		bool bHitBottom = false;
		bool bHitTurningPoint = false;
		bool bTerminated = false;
		ERayTerminationReason TermReason = ERayTerminationReason::None;
		float ActualStepSize = 0.0f;
	};

	float ComputeSnellConstant(float Depth, float LaunchAngleDeg) const;
	float ComputeGrazingAngleFromTheta(float ThetaRad, bool bIsAscending) const;
	float ComputeTransmissionLoss(float RangeKm, float Depth) const;

	FAdvanceResult AdvanceRayAdaptive(FRayPoint& CurrentPoint, float& CurrentThetaRad, bool& bIsAscending,
		float SnellConstant, int32& SurfaceBounces, int32& BottomBounces,
		int32& TurningPoints, float& CumulativeLoss, float CurrentStepSize) const;

	FAdvanceResult AdvanceRayStep(FRayPoint& CurrentPoint, float& CurrentThetaRad, bool& bIsAscending,
		float SnellConstant, int32& SurfaceBounces, int32& BottomBounces,
		int32& TurningPoints, float& CumulativeLoss, float StepSize) const;

	void HandleSurfaceReflection(FRayPoint& Point, float& ThetaRad, bool& bIsAscending,
		int32& BounceCount, float& Loss) const;
	void HandleBottomReflection(FRayPoint& Point, float& ThetaRad, bool& bIsAscending,
		int32& BounceCount, float& Loss) const;

	bool RefineTurningPoint(FRayPoint& CurrentPoint, float& ThetaRad, bool& bIsAscending,
		float SnellConstant, float StepSize, int32& TurningPoints) const;

	bool CheckTermination(const FRayPoint& Point, int32 SurfaceBounces, int32 BottomBounces,
		int32 TurningPoints, int32 StepCount, ERayTerminationReason& OutReason) const;

	float GetAdaptiveStepSize(float CurrentStepSize, float Curvature, float Depth) const;
	void ValidateConfig();

	int32 LastTraceTotalSteps = 0;
};
