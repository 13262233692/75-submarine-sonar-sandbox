#include "Debug/SonarDebugLibrary.h"
#include "SubmarineSonar.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

void USonarDebugLibrary::DrawRayPaths(const UObject* WorldContextObject, const TArray<FAcousticRay>& Rays,
	FLinearColor Color, float Thickness, float Duration, bool bDepthTest)
{
	if (!WorldContextObject) return;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return;

	for (const FAcousticRay& Ray : Rays)
	{
		for (int32 i = 0; i < Ray.PathPoints.Num() - 1; i++)
		{
			const FVector& P1 = Ray.PathPoints[i].Position;
			const FVector& P2 = Ray.PathPoints[i + 1].Position;
			DrawDebugLine(World, P1, P2, Color.ToFColor(bDepthTest), bDepthTest, Duration, 0, Thickness);
		}
	}
}

void USonarDebugLibrary::DrawRayPoints(const UObject* WorldContextObject, const TArray<FAcousticRay>& Rays,
	float PointSize, float Duration)
{
	if (!WorldContextObject) return;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return;

	for (const FAcousticRay& Ray : Rays)
	{
		for (int32 i = 0; i < Ray.PathPoints.Num(); i += 10)
		{
			const FVector& Pos = Ray.PathPoints[i].Position;
			DrawDebugPoint(World, Pos, PointSize, FColor::Cyan, false, Duration);
		}
	}
}

void USonarDebugLibrary::DrawTurningPoints(const UObject* WorldContextObject, const TArray<FAcousticRay>& Rays,
	FLinearColor Color, float Size, float Duration)
{
	if (!WorldContextObject) return;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return;

	int32 TotalTurningPoints = 0;

	for (const FAcousticRay& Ray : Rays)
	{
		for (const FRayPoint& Pt : Ray.PathPoints)
		{
			if (Pt.bIsTurningPoint)
			{
				DrawDebugSphere(World, Pt.Position, Size, 12, Color.ToFColor(true), false, Duration);
				TotalTurningPoints++;
			}
		}
	}
}

void USonarDebugLibrary::DrawTransmissionLossColors(const UObject* WorldContextObject,
	const TArray<FAcousticRay>& Rays, float MaxLossDB, float Thickness, float Duration)
{
	if (!WorldContextObject) return;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return;

	for (const FAcousticRay& Ray : Rays)
	{
		for (int32 i = 0; i < Ray.PathPoints.Num() - 1; i++)
		{
			const FRayPoint& Pt = Ray.PathPoints[i];
			const FVector& P1 = Pt.Position;
			const FVector& P2 = Ray.PathPoints[i + 1].Position;
			const FLinearColor Color = GetLossColor(Pt.TransmissionLoss, MaxLossDB);
			DrawDebugLine(World, P1, P2, Color.ToFColor(true), false, Duration, 0, Thickness);
		}
	}
}

FString USonarDebugLibrary::GetRayTerminationReasonString(ERayTerminationReason Reason)
{
	switch (Reason)
	{
	case ERayTerminationReason::None: return TEXT("None");
	case ERayTerminationReason::MaxRangeReached: return TEXT("Max Range");
	case ERayTerminationReason::MaxDepthReached: return TEXT("Max Depth");
	case ERayTerminationReason::SurfaceReflectionLimit: return TEXT("Surface Reflection Limit");
	case ERayTerminationReason::BottomReflectionLimit: return TEXT("Bottom Reflection Limit");
	case ERayTerminationReason::ShadowZone: return TEXT("Shadow Zone");
	case ERayTerminationReason::InvalidRay: return TEXT("Invalid Ray");
	case ERayTerminationReason::TransmissionLossThreshold: return TEXT("TL Threshold");
	case ERayTerminationReason::MaxTravelTime: return TEXT("Max Travel Time");
	case ERayTerminationReason::MaxStepCount: return TEXT("Max Step Count");
	case ERayTerminationReason::SOFARChannelCycleDetected: return TEXT("SOFAR Cycle Limit");
	case ERayTerminationReason::CriticalAngleReflection: return TEXT("Critical Angle");
	default: return TEXT("Unknown");
	}
}

FString USonarDebugLibrary::GetRayStatisticsString(const TArray<FAcousticRay>& Rays)
{
	if (Rays.Num() == 0)
	{
		return TEXT("No rays");
	}

	int32 TotalSteps = 0;
	float TotalRange = 0.0f;
	float TotalTL = 0.0f;
	int32 TotalTurningPoints = 0;
	int32 MaxSteps = 0;
	int32 MinSteps = INT32_MAX;

	TMap<ERayTerminationReason, int32> TerminationCounts;

	for (const FAcousticRay& Ray : Rays)
	{
		TotalSteps += Ray.TotalSteps;
		TotalRange += Ray.TotalRange;
		TotalTL += Ray.TotalTransmissionLoss;
		TotalTurningPoints += Ray.GetNumTurningPoints();
		MaxSteps = FMath::Max(MaxSteps, Ray.TotalSteps);
		MinSteps = FMath::Min(MinSteps, Ray.TotalSteps);

		int32* Count = TerminationCounts.Find(Ray.TerminationReason);
		if (Count) (*Count)++;
		else TerminationCounts.Add(Ray.TerminationReason, 1);
	}

	FString Stats;
	Stats += FString::Printf(TEXT("=== Sonar Ray Stats: %d rays ===\n"), Rays.Num());
	Stats += FString::Printf(TEXT("Total steps: %d (avg %.0f, min %d, max %d)\n"),
		TotalSteps, (float)TotalSteps / Rays.Num(), MinSteps, MaxSteps);
	Stats += FString::Printf(TEXT("Avg range: %.2f km\n"), TotalRange / Rays.Num() / 1000.0f);
	Stats += FString::Printf(TEXT("Avg TL: %.1f dB\n"), TotalTL / Rays.Num());
	Stats += FString::Printf(TEXT("Total turning points: %d\n"), TotalTurningPoints);
	Stats += TEXT("Termination reasons:\n");

	for (auto& Pair : TerminationCounts)
	{
		Stats += FString::Printf(TEXT("  %s: %d\n"),
			*GetRayTerminationReasonString(Pair.Key), Pair.Value);
	}

	return Stats;
}

int32 USonarDebugLibrary::CountRaysByTermination(const TArray<FAcousticRay>& Rays,
	ERayTerminationReason Reason)
{
	int32 Count = 0;
	for (const FAcousticRay& Ray : Rays)
	{
		if (Ray.TerminationReason == Reason)
		{
			Count++;
		}
	}
	return Count;
}

float USonarDebugLibrary::GetAverageStepsPerRay(const TArray<FAcousticRay>& Rays)
{
	if (Rays.Num() == 0) return 0.0f;
	int32 Total = 0;
	for (const FAcousticRay& Ray : Rays) Total += Ray.TotalSteps;
	return (float)Total / Rays.Num();
}

float USonarDebugLibrary::GetAverageRangeKm(const TArray<FAcousticRay>& Rays)
{
	if (Rays.Num() == 0) return 0.0f;
	float Total = 0.0f;
	for (const FAcousticRay& Ray : Rays) Total += Ray.TotalRange;
	return Total / Rays.Num() / 1000.0f;
}

float USonarDebugLibrary::GetMaxRangeKm(const TArray<FAcousticRay>& Rays)
{
	float MaxRange = 0.0f;
	for (const FAcousticRay& Ray : Rays)
	{
		MaxRange = FMath::Max(MaxRange, Ray.TotalRange);
	}
	return MaxRange / 1000.0f;
}

float USonarDebugLibrary::GetAverageTransmissionLoss(const TArray<FAcousticRay>& Rays)
{
	if (Rays.Num() == 0) return 0.0f;
	float Total = 0.0f;
	for (const FAcousticRay& Ray : Rays) Total += Ray.TotalTransmissionLoss;
	return Total / Rays.Num();
}

FLinearColor USonarDebugLibrary::GetLossColor(float TransmissionLossDB, float MaxLossDB)
{
	const float Normalized = FMath::Clamp(TransmissionLossDB / MaxLossDB, 0.0f, 1.0f);
	const float Hue = FMath::Lerp(240.0f / 360.0f, 0.0f, Normalized);
	return FLinearColor::MakeFromHSV8(static_cast<uint8>(Hue * 255), 255, 255);
}
