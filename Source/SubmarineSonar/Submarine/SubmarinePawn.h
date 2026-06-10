#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SubmarinePawn.generated.h"

class USonarArrayComponent;
class UStaticMeshComponent;
class UCameraComponent;
class USpringArmComponent;

UCLASS()
class SUBMARINESONAR_API ASubmarinePawn : public APawn
{
	GENERATED_BODY()

public:
	ASubmarinePawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category = "Submarine")
	void SetCurrentDepth(float NewDepth);

	UFUNCTION(BlueprintCallable, Category = "Submarine")
	void SetDesiredDepth(float Depth) { DesiredDepth = FMath::Clamp(Depth, 0.0f, MaxOperatingDepth); }

	UFUNCTION(BlueprintCallable, Category = "Submarine")
	float GetCurrentDepth() const { return CurrentDepth; }

	UFUNCTION(BlueprintCallable, Category = "Submarine")
	void SetSpeed(float NewSpeedKnots);

	UFUNCTION(BlueprintCallable, Category = "Submarine")
	float GetSpeedKnots() const { return CurrentSpeedKnots; }

	UFUNCTION(BlueprintCallable, Category = "Submarine")
	void FireSonarPing();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|Components")
	TObjectPtr<UStaticMeshComponent> HullMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|Components")
	TObjectPtr<USonarArrayComponent> BowSonarArray = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|Components")
	TObjectPtr<USpringArmComponent> SpringArm = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|Components")
	TObjectPtr<UCameraComponent> FollowCamera = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Submarine|Performance")
	float MaxOperatingDepth = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Submarine|Performance")
	float MaxSpeedKnots = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Submarine|Performance")
	float DepthRateMetersPerSecond = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Submarine|Performance")
	float TurnRateDegPerSecond = 5.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|State")
	float CurrentDepth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|State")
	float DesiredDepth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|State")
	float CurrentSpeedKnots = 5.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|State")
	float DesiredSpeedKnots = 5.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|State")
	float CurrentHeadingDeg = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Submarine|State")
	float DesiredHeadingDeg = 0.0f;

protected:
	virtual void BeginPlay() override;

private:
	void MoveForward(float Value);
	void TurnRight(float Value);
	void Dive(float Value);
	void AdjustSpeed(float Value);

	static float KnotsToMetersPerSecond(float Knots);
};
