#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sonar/SonarEcho.h"
#include "RadarHUDComponent.generated.h"

UCLASS(ClassGroup = (SonarSim), meta = (BlueprintSpawnableComponent))
class SUBMARINESONAR_API URadarHUDComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URadarHUDComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	void UpdateRadarTracks(const TArray<FSonarEcho>& NewEchoes);

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	void ClearAllTracks();

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	FLinearColor GetDopplerColor(float DopplerShiftHz) const;

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	FVector2D GetRadarScreenPosition(float RangeMeters, float BearingDeg,
		FVector2D ScreenCenter, float PixelsPerKilometer) const;

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	const TArray<FSonarEcho>& GetCurrentTracks() const { return ActiveTracks; }

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	int32 GetNumTracks() const { return ActiveTracks.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	int32 GetNumClosingTracks() const { return NumClosingTracks; }

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	int32 GetNumOpeningTracks() const { return NumOpeningTracks; }

	UFUNCTION(BlueprintCallable, Category = "Radar|HUD")
	int32 GetNumStationaryTracks() const { return NumStationaryTracks; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	float MaxDopplerShiftForColor = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	float TrackTimeoutSeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	float MinTrackConfidence = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	bool bUseDopplerColoring = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	bool bShowTrackHistory = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	int32 MaxHistoryPointsPerTrack = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	float DotSizePixels = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	float VelocityIndicatorLength = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	FLinearColor ClosingColor = FLinearColor(1.0f, 0.2f, 0.2f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	FLinearColor OpeningColor = FLinearColor(0.2f, 0.5f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	FLinearColor StationaryColor = FLinearColor(0.9f, 0.9f, 0.9f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar|Display")
	FLinearColor UnknownColor = FLinearColor(0.8f, 0.8f, 0.0f, 1.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Radar|Display")
	TArray<FSonarEcho> ActiveTracks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Radar|Display")
	int32 NumClosingTracks = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Radar|Display")
	int32 NumOpeningTracks = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Radar|Display")
	int32 NumStationaryTracks = 0;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TMap<int32, FSonarEcho> TrackMap;

	UPROPERTY()
	TMap<int32, float> TrackTimers;

	UPROPERTY()
	TMap<int32, TArray<FVector>> TrackHistories;

	void UpdateTrackCounts();
};
