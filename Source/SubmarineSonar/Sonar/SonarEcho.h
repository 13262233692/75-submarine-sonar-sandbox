#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Sonar/SonarRayTracing.h"
#include "Sonar/SonarTargetComponent.h"
#include "SonarEcho.generated.h"

UENUM(BlueprintType)
enum class EEchoClassification : uint8
{
	Unknown UMETA(DisplayName = "Unknown"),
	Friendly UMETA(DisplayName = "Friendly"),
	Hostile UMETA(DisplayName = "Hostile"),
	Neutral UMETA(DisplayName = "Neutral"),
	Decoy UMETA(DisplayName = "Decoy"),
	Biologic UMETA(DisplayName = "Biologic"),
	Clutter UMETA(DisplayName = "Clutter")
};

USTRUCT(BlueprintType)
struct FSonarEcho
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	int32 EchoID = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	int32 TargetID = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	int32 SourceRayID = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	ESonarTargetType TargetType = ESonarTargetType::Unknown;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	EEchoClassification Classification = EEchoClassification::Unknown;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	FVector HitLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	FVector TargetVelocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float OneWayRangeMeters = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float RoundTripRangeMeters = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float RoundTripTimeSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float TransmitFrequencyHz = 1000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float DopplerShiftHz = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float ReceivedFrequencyHz = 1000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float RadialSpeedMPS = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float RadialSpeedKnots = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float BearingDeg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float ElevationDeg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float TargetStrengthDB = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float ReturnLossDB = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float SNRDB = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float SignalAmplitude = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	FLinearColor DopplerColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	float TimeSinceDetected = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	bool bIsClosing = false;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	bool bIsOpening = false;

	UPROPERTY(BlueprintReadOnly, Category = "Sonar|Echo")
	bool bIsStationary = false;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	FString ToString() const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	FString GetDopplerDescription() const;
};

UCLASS(BlueprintType, ClassGroup = (SonarSim))
class SUBMARINESONAR_API USonarEchoProcessor : public UObject
{
	GENERATED_BODY()

public:
	USonarEchoProcessor();

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	void SetSourceFrequency(float FrequencyHz) { SourceFrequencyHz = FrequencyHz; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	float GetSourceFrequency() const { return SourceFrequencyHz; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	FSonarEcho ProcessEcho(const FVector& SourceLocation, const FVector& SourceVelocity,
		const FVector& HitLocation, const FVector& HitNormal,
		const FAcousticRay& Ray, USonarTargetComponent* Target,
		float AmbientNoiseDB = 60.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	float ComputeDopplerShift(float SourceFrequency, float RadialSpeed, float SoundSpeed);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	FLinearColor GetDopplerColor(float DopplerShift, float MaxShift = 50.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	float ComputeReturnLoss(float OneWayRange, float TargetStrength,
		float FrequencyHz, float WaterTempC = 10.0f);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Echo")
	float ThorpAbsorption(float FrequencykHz, float RangeKm, float WaterTempC);

private:
	UPROPERTY(EditAnywhere, Category = "Sonar|Echo")
	float SourceFrequencyHz = 1500.0f;

	UPROPERTY(EditAnywhere, Category = "Sonar|Echo")
	float MinDopplerThresholdHz = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Sonar|Echo")
	float SpeedOfSound = 1500.0f;

	UPROPERTY(EditAnywhere, Category = "Sonar|Echo")
	float MinDetectableSNRDB = 6.0f;
};
