#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sonar/SonarRayTracing.h"
#include "SonarArrayComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSonarDataUpdated, const TArray<FAcousticRay>&, Rays);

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
	bool IsPinging() const { return bIsPinging; }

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

	UPROPERTY(BlueprintAssignable, Category = "Sonar|Array")
	FOnSonarDataUpdated OnSonarDataUpdated;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	float MinElevationAngleDeg = -60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	float MaxElevationAngleDeg = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	int32 NumElevationRays = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	float HorizontalBeamwidthDeg = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	int32 NumAzimuthAngles = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	float PingIntervalSeconds = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	FRayTracingConfig TracingConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	bool bAutoFire = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Array")
	FVector ArrayOffset = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Array")
	float LastPingTime = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Array")
	int32 TotalRaysTraced = 0;

	UPROPERTY()
	TObjectPtr<USoundSpeedProfile> SSP = nullptr;

	UPROPERTY()
	TObjectPtr<USonarRayTracing> RayTracer = nullptr;

protected:
	virtual void BeginPlay() override;

private:
	void ExecutePing();

	UPROPERTY()
	TArray<FAcousticRay> CurrentRays;

	bool bIsPinging = false;
	float TimeSinceLastPing = 0.0f;
};
