#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sonar/SonarRayTracing.h"
#include "SonarArrayComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSonarDataUpdated, const TArray<FAcousticRay>&, Rays);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPingStarted, float, EstimatedDurationMs);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPingProgress, float, ProgressPercent, int32, RaysCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPingComplete, float, TotalDurationMs);

UENUM(BlueprintType)
enum class ESonarPingState : uint8
{
	Idle,
	Pending,
	Computing,
	Completed
};

UCLASS(ClassGroup = (SonarSim), meta = (BlueprintSpawnableComponent))
class SUBMARINESONAR_API USonarArrayComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USonarArrayComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void InitializeSonar(USoundSpeedProfile* InSSP);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void FirePing();

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void ForcePingComplete();

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	bool IsPinging() const { return PingState != ESonarPingState::Idle; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	ESonarPingState GetPingState() const { return PingState; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	float GetPingProgress() const { return PingProgress; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	const TArray<FAcousticRay>& GetCurrentRays() const { return CurrentRays; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	TArray<FVector> GetRayPathPoints(int32 RayIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void SetMinElevationAngle(float AngleDeg) { MinElevationAngleDeg = AngleDeg; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void SetMaxElevationAngle(float AngleDeg) { MaxElevationAngleDeg = AngleDeg; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void SetNumElevationRays(int32 Count) { NumElevationRays = FMath::Max(1, Count); }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void SetHorizontalBeamwidth(float AngleDeg) { HorizontalBeamwidthDeg = AngleDeg; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void SetNumAzimuthAngles(int32 Count) { NumAzimuthAngles = FMath::Max(1, Count); }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void SetPingInterval(float Seconds) { PingIntervalSeconds = FMath::Max(0.1f, Seconds); }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void SetFrameTimeBudgetMs(float BudgetMs) { FrameTimeBudgetMs = FMath::Max(0.5f, BudgetMs); }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	void SetInProgressUpdates(bool bEnable) { bEnableInProgressUpdates = bEnable; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	float GetLastPingDurationMs() const { return LastPingDurationMs; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Array")
	int32 GetLastPingTotalSteps() const { return LastPingTotalSteps; }

	UPROPERTY(BlueprintAssignable, Category = "Sonar|Array")
	FOnSonarDataUpdated OnSonarDataUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Sonar|Array")
	FOnPingStarted OnPingStarted;

	UPROPERTY(BlueprintAssignable, Category = "Sonar|Array")
	FOnPingProgress OnPingProgress;

	UPROPERTY(BlueprintAssignable, Category = "Sonar|Array")
	FOnPingComplete OnPingComplete;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	float MinElevationAngleDeg = -60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	float MaxElevationAngleDeg = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array", meta = (ClampMin = "1", ClampMax = "500"))
	int32 NumElevationRays = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	float HorizontalBeamwidthDeg = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array", meta = (ClampMin = "1", ClampMax = "360"))
	int32 NumAzimuthAngles = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array", meta = (ClampMin = "0.5"))
	float PingIntervalSeconds = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	FRayTracingConfig TracingConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	bool bAutoFire = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	FVector ArrayOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array", meta = (ClampMin = "0.5", ClampMax = "50.0"))
	float FrameTimeBudgetMs = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	bool bEnableInProgressUpdates = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array", meta = (ClampMin = "10", ClampMax = "1000"))
	int32 RaysPerFrameBatch = 10;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Array")
	float LastPingTime = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Array")
	int32 TotalRaysTraced = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Array")
	float LastPingDurationMs = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Array")
	int32 LastPingTotalSteps = 0;

	UPROPERTY()
	TObjectPtr<USoundSpeedProfile> SSP = nullptr;

	UPROPERTY()
	TObjectPtr<USonarRayTracing> RayTracer = nullptr;

protected:
	virtual void BeginPlay() override;

private:
	void StartPing();
	void ProcessPingBatch();
	void CompletePing();
	int32 ComputeEstimatedTotalRays() const;
	float EstimatePingDurationMs() const;

	UPROPERTY()
	TArray<FAcousticRay> CurrentRays;

	UPROPERTY()
	TArray<FAcousticRay> PendingRays;

	ESonarPingState PingState = ESonarPingState::Idle;
	float PingProgress = 0.0f;
	float TimeSinceLastPing = 0.0f;
	double PingStartTime = 0.0;
	int32 CurrentRayIndex = 0;
	int32 TotalRaysToTrace = 0;
	float CurrentAzimuth = 0.0f;
	float AzimuthStart = 0.0f;
	float AzimuthEnd = 0.0f;
	float AzimuthStep = 0.0f;
	int32 CurrentAzimuthIndex = 0;
	bool bWasNearSOFAR = false;
};
