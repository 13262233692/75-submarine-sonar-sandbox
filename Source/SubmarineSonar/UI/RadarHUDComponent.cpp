#include "UI/RadarHUDComponent.h"
#include "SubmarineSonar.h"

URadarHUDComponent::URadarHUDComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	MaxDopplerShiftForColor = 50.0f;
	TrackTimeoutSeconds = 10.0f;
	MinTrackConfidence = 0.3f;
	bUseDopplerColoring = true;
	bShowTrackHistory = true;
	MaxHistoryPointsPerTrack = 10;
	DotSizePixels = 8.0f;
	VelocityIndicatorLength = 30.0f;

	ClosingColor = FLinearColor(1.0f, 0.2f, 0.2f, 1.0f);
	OpeningColor = FLinearColor(0.2f, 0.5f, 1.0f, 1.0f);
	StationaryColor = FLinearColor(0.9f, 0.9f, 0.9f, 1.0f);
	UnknownColor = FLinearColor(0.8f, 0.8f, 0.0f, 1.0f);

	NumClosingTracks = 0;
	NumOpeningTracks = 0;
	NumStationaryTracks = 0;
}

void URadarHUDComponent::BeginPlay()
{
	Super::BeginPlay();
}

void URadarHUDComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TArray<int32> TimedOutTracks;

	for (auto& Pair : TrackTimers)
	{
		Pair.Value += DeltaTime;
		if (Pair.Value > TrackTimeoutSeconds)
		{
			TimedOutTracks.Add(Pair.Key);
		}
	}

	for (int32 TrackID : TimedOutTracks)
	{
		TrackMap.Remove(TrackID);
		TrackTimers.Remove(TrackID);
		TrackHistories.Remove(TrackID);
	}

	UpdateTrackCounts();
}

FLinearColor URadarHUDComponent::GetDopplerColor(float DopplerShiftHz) const
{
	if (!bUseDopplerColoring)
	{
		return StationaryColor;
	}

	const float AbsShift = FMath::Abs(DopplerShiftHz);
	const float Normalized = FMath::Clamp(AbsShift / FMath::Max(MaxDopplerShiftForColor, 0.01f), 0.0f, 1.0f);
	const float Intensity = FMath::Lerp(0.5f, 1.0f, FMath::Sqrt(Normalized));

	if (DopplerShift > 0.5f)
	{
		return FLinearColor(
			ClosingColor.R,
			ClosingColor.G * (0.3f + 0.7f * (1.0f - Normalized)),
			ClosingColor.B * (0.3f + 0.7f * (1.0f - Normalized)),
			Intensity
		);
	}
	else if (DopplerShift < -0.5f)
	{
		return FLinearColor(
			OpeningColor.R * (0.3f + 0.7f * (1.0f - Normalized)),
			OpeningColor.G * (0.6f + 0.4f * (1.0f - Normalized)),
			OpeningColor.B,
			Intensity
		);
	}
	else
	{
		return StationaryColor;
	}
}

FVector2D URadarHUDComponent::GetRadarScreenPosition(float RangeMeters, float BearingDeg,
	FVector2D ScreenCenter, float PixelsPerKilometer) const
{
	const float RangeKm = RangeMeters / 1000.0f;
	const float BearingRad = FMath::DegreesToRadians(BearingDeg - 90.0f);
	const float Radius = RangeKm * PixelsPerKilometer;

	return FVector2D(
		ScreenCenter.X + FMath::Cos(BearingRad) * Radius,
		ScreenCenter.Y - FMath::Sin(BearingRad) * Radius
	);
}

void URadarHUDComponent::UpdateRadarTracks(const TArray<FSonarEcho>& NewEchoes)
{
	for (const FSonarEcho& Echo : NewEchoes)
	{
		FSonarEcho* Existing = TrackMap.Find(Echo.TargetID);
		if (Existing)
		{
			*Existing = Echo;
			TrackTimers[Echo.TargetID] = 0.0f;

			if (bShowTrackHistory)
			{
				TArray<FVector>* History = TrackHistories.Find(Echo.TargetID);
				if (History)
				{
					History->Add(Echo.HitLocation);
					while (History->Num() > MaxHistoryPointsPerTrack)
					{
						History->RemoveAt(0);
					}
				}
			}
		}
		else
		{
			TrackMap.Add(Echo.TargetID, Echo);
			TrackTimers.Add(Echo.TargetID, 0.0f);

			if (bShowTrackHistory)
			{
				TArray<FVector> NewHistory;
				NewHistory.Add(Echo.HitLocation);
				TrackHistories.Add(Echo.TargetID, NewHistory);
			}
		}
	}

	ActiveTracks.Empty();
	for (auto& Pair : TrackMap)
	{
		FSonarEcho& Echo = Pair.Value;
		if (bUseDopplerColoring)
		{
			Echo.DopplerColor = GetDopplerColor(Echo.DopplerShiftHz);
		}
		ActiveTracks.Add(Echo);
	}

	UpdateTrackCounts();

	UE_LOG(LogSubmarineSonar, Log,
		TEXT("Radar HUD: %d active tracks (%d closing, %d opening, %d stationary)"),
		ActiveTracks.Num(), NumClosingTracks, NumOpeningTracks, NumStationaryTracks);
}

void URadarHUDComponent::ClearAllTracks()
{
	TrackMap.Empty();
	TrackTimers.Empty();
	TrackHistories.Empty();
	ActiveTracks.Empty();
	UpdateTrackCounts();
}

void URadarHUDComponent::UpdateTrackCounts()
{
	NumClosingTracks = 0;
	NumOpeningTracks = 0;
	NumStationaryTracks = 0;

	for (const FSonarEcho& Echo : ActiveTracks)
	{
		if (Echo.bIsClosing)
		{
			NumClosingTracks++;
		}
		else if (Echo.bIsOpening)
		{
			NumOpeningTracks++;
		}
		else
		{
			NumStationaryTracks++;
		}
	}
}
