#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SonarTargetComponent.generated.h"

UENUM(BlueprintType)
enum class ESonarTargetType : uint8
{
	Submarine UMETA(DisplayName = "Submarine"),
	SurfaceShip UMETA(DisplayName = "Surface Ship"),
	Torpedo UMETA(DisplayName = "Torpedo"),
	Mine UMETA(DisplayName = "Naval Mine"),
	Decoy UMETA(DisplayName = "Decoy"),
	Biologic UMETA(DisplayName = "Biologic"),
	Unknown UMETA(DisplayName = "Unknown")
};

USTRUCT(BlueprintType)
struct FSonarTargetSignature
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target")
	ESonarTargetType TargetType = ESonarTargetType::Submarine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target", meta = (ClampMin = "-50.0", ClampMax = "50.0"))
	float TargetStrengthDB = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target", meta = (ClampMin = "0.1", ClampMax = "1000.0"))
	float LengthMeters = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target", meta = (ClampMin = "0.1", ClampMax = "100.0"))
	float WidthMeters = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target", meta = (ClampMin = "0.1", ClampMax = "50.0"))
	float HeightMeters = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target")
	bool bIsAnimate = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target")
	bool bIsSilentRunning = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target")
	FLinearColor DisplayColor = FLinearColor(1.0f, 1.0f, 1.0f);
};

UCLASS(ClassGroup = (SonarSim), meta = (BlueprintSpawnableComponent))
class SUBMARINESONAR_API USonarTargetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USonarTargetComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	FVector GetTargetVelocity() const { return CurrentVelocity; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	FVector GetRelativeVelocity(const FVector& ObserverLocation, const FVector& ObserverVelocity) const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	float GetRadialSpeed(const FVector& FromLocation) const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	float GetTargetStrengthAtAspect(const FVector& IncidentDirection) const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	float GetCollisionRadius() const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	FBoxSphereBounds GetWorldBounds() const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	bool GetRayIntersection(const FVector& RayOrigin, const FVector& RayDirection,
		float RayMaxRange, float& OutHitDistance, FVector& OutHitPoint, FVector& OutHitNormal) const;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	void SetTargetSignature(const FSonarTargetSignature& NewSignature) { TargetSignature = NewSignature; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	const FSonarTargetSignature& GetTargetSignature() const { return TargetSignature; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	void SetSilentRunning(bool bSilent) { TargetSignature.bIsSilentRunning = bSilent; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Target")
	int32 GetTargetID() const { return TargetID; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target")
	FSonarTargetSignature TargetSignature;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Target")
	float VelocitySmoothingTime = 0.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Target")
	FVector CurrentVelocity = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Target")
	FVector PreviousPosition = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Target")
	float CurrentSpeedKnots = 0.0f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	int32 TargetID = 0;

	UPROPERTY()
	TArray<FVector> VelocityHistory;

	static int32 NextTargetID;
};
