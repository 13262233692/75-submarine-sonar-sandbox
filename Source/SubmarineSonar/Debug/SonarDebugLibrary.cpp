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

FLinearColor USonarDebugLibrary::GetDopplerColor(float DopplerShiftHz, float MaxDopplerHz)
{
	const float AbsShift = FMath::Abs(DopplerShiftHz);
	const float Normalized = FMath::Clamp(AbsShift / FMath::Max(MaxDopplerHz, 0.01f), 0.0f, 1.0f);
	const float Intensity = FMath::Lerp(0.5f, 1.0f, FMath::Sqrt(Normalized));

	if (DopplerShiftHz > 0.5f)
	{
		return FLinearColor(1.0f, 0.2f + 0.3f * (1.0f - Normalized), 0.2f, Intensity);
	}
	else if (DopplerShiftHz < -0.5f)
	{
		return FLinearColor(0.2f + 0.3f * (1.0f - Normalized), 0.5f, 1.0f, Intensity);
	}
	else
	{
		return FLinearColor(0.9f, 0.9f, 0.9f, Intensity);
	}
}

void USonarDebugLibrary::DrawDetectedTargets(const UObject* WorldContextObject,
	const TArray<FSonarEcho>& Echoes, float MarkerSize, float Duration)
{
	if (!WorldContextObject) return;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return;

	for (const FSonarEcho& Echo : Echoes)
	{
		const FLinearColor Color = GetDopplerColor(Echo.DopplerShiftHz, 50.0f);
		DrawDebugSphere(World, Echo.HitLocation, MarkerSize, 16, Color.ToFColor(true), false, Duration);
		DrawDebugCircle(World, Echo.HitLocation, MarkerSize * 1.5f, 16,
			Color.ToFColor(true), false, Duration, 0, 2.0f,
			FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
	}
}

void USonarDebugLibrary::DrawTargetVelocityVectors(const UObject* WorldContextObject,
	const TArray<FSonarEcho>& Echoes, float VectorScale, float Thickness, float Duration)
{
	if (!WorldContextObject) return;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return;

	for (const FSonarEcho& Echo : Echoes)
	{
		const FVector VelocityEnd = Echo.HitLocation + Echo.TargetVelocity * VectorScale;
		const FLinearColor Color = GetDopplerColor(Echo.DopplerShiftHz, 50.0f);

		DrawDebugDirectionalArrow(World, Echo.HitLocation, VelocityEnd,
			100.0f, Color.ToFColor(true), false, Duration, 0, Thickness);

		DrawDebugString(World, VelocityEnd + FVector(0, 0, 50.0f),
			FString::Printf(TEXT("%.1f kts"), Echo.RadialSpeedKnots),
			nullptr, Color.ToFColor(true), Duration, true);
	}
}

void USonarDebugLibrary::DrawTargetInfoLabels(const UObject* WorldContextObject,
	const TArray<FSonarEcho>& Echoes, float FontScale, float Duration)
{
	if (!WorldContextObject) return;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return;

	for (const FSonarEcho& Echo : Echoes)
	{
		const FLinearColor Color = GetDopplerColor(Echo.DopplerShiftHz, 50.0f);
		const FString Label = FString::Printf(
			TEXT("TGT#%d\nRNG:%.1fkm\nDOP:%+.1fHz\n%+.1f kts %s"),
			Echo.TargetID, Echo.OneWayRangeMeters / 1000.0f,
			Echo.DopplerShiftHz, Echo.RadialSpeedKnots,
			Echo.bIsClosing ? TEXT("CLOSING") : Echo.bIsOpening ? TEXT("OPENING") : TEXT("STAT"));

		DrawDebugString(World, Echo.HitLocation + FVector(0, 0, 80.0f), Label,
			nullptr, Color.ToFColor(true), Duration, false, FontScale);
	}
}

void USonarDebugLibrary::DrawDopplerColorLegend(const UObject* WorldContextObject,
	FVector ScreenPosition, float MaxDopplerHz, float Scale, float Duration)
{
	if (!WorldContextObject) return;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return;

	const float BarWidth = 200.0f * Scale;
	const float BarHeight = 20.0f * Scale;
	const int32 NumSteps = 20;

	for (int32 i = 0; i < NumSteps; i++)
	{
		const float T = static_cast<float>(i) / (NumSteps - 1);
		const float Doppler = FMath::Lerp(-MaxDopplerHz, MaxDopplerHz, T);
		const FLinearColor Color = GetDopplerColor(Doppler, MaxDopplerHz);

		const FVector Start = ScreenPosition + FVector(T * BarWidth, 0, 0);
		const FVector End = ScreenPosition + FVector((T + 1.0f / NumSteps) * BarWidth, 0, 0);

		DrawDebugSolidBox(World, FMath::Lerp(Start, End, 0.5f),
			FVector(BarWidth / NumSteps * 0.5f, BarHeight * 0.5f, 1.0f),
			Color.ToFColor(true), false, Duration);
	}

	DrawDebugString(World, ScreenPosition + FVector(-30.0f * Scale, -30.0f * Scale, 0),
		TEXT("RED: CLOSING"), nullptr, FColor::Red, Duration, true, Scale);
	DrawDebugString(World, ScreenPosition + FVector(BarWidth - 30.0f * Scale, -30.0f * Scale, 0),
		TEXT("BLUE: OPENING"), nullptr, FColor::Blue, Duration, true, Scale);
	DrawDebugString(World, ScreenPosition + FVector(BarWidth * 0.5f - 40.0f * Scale, -30.0f * Scale, 0),
		TEXT("WHITE: STATIONARY"), nullptr, FColor::White, Duration, true, Scale);
}

FString USonarDebugLibrary::GetTargetClassificationString(EEchoClassification Classification)
{
	switch (Classification)
	{
	case EEchoClassification::Unknown: return TEXT("Unknown");
	case EEchoClassification::Friendly: return TEXT("Friendly");
	case EEchoClassification::Hostile: return TEXT("Hostile");
	case EEchoClassification::Neutral: return TEXT("Neutral");
	case EEchoClassification::Decoy: return TEXT("Decoy");
	case EEchoClassification::Biologic: return TEXT("Biologic");
	case EEchoClassification::Clutter: return TEXT("Clutter");
	default: return TEXT("Unknown");
	}
}

FString USonarDebugLibrary::GetTargetTypeString(ESonarTargetType TargetType)
{
	switch (TargetType)
	{
	case ESonarTargetType::Submarine: return TEXT("Submarine");
	case ESonarTargetType::SurfaceShip: return TEXT("Surface Ship");
	case ESonarTargetType::Torpedo: return TEXT("Torpedo");
	case ESonarTargetType::Mine: return TEXT("Naval Mine");
	case ESonarTargetType::Decoy: return TEXT("Decoy");
	case ESonarTargetType::Biologic: return TEXT("Biologic");
	case ESonarTargetType::Unknown: return TEXT("Unknown");
	default: return TEXT("Unknown");
	}
}

FString USonarDebugLibrary::GetEchoSummaryString(const FSonarEcho& Echo)
{
	return FString::Printf(
		TEXT("TGT#%d | Type: %s | Class: %s | Range: %.2fkm | ")
		TEXT("Bearing: %.1f° | Doppler: %+.1fHz (%.1f kts %s) | SNR: %.1fdB"),
		Echo.TargetID,
		*GetTargetTypeString(Echo.TargetType),
		*GetTargetClassificationString(Echo.Classification),
		Echo.OneWayRangeMeters / 1000.0f,
		Echo.BearingDeg,
		Echo.DopplerShiftHz,
		FMath::Abs(Echo.RadialSpeedKnots),
		Echo.bIsClosing ? TEXT("CLOSING") : Echo.bIsOpening ? TEXT("OPENING") : TEXT("STATIONARY"),
		Echo.SNRDB);
}

FString USonarDebugLibrary::GetEchoStatisticsString(const TArray<FSonarEcho>& Echoes)
{
	if (Echoes.Num() == 0) return TEXT("No targets detected");

	int32 Hostile = 0, Friendly = 0, Neutral = 0, Decoy = 0, Biologic = 0;
	int32 Closing = 0, Opening = 0, Stationary = 0;
	float AvgRange = 0.0f, AvgDoppler = 0.0f, AvgSNR = 0.0f;
	float MaxClosingSpeed = 0.0f;

	for (const FSonarEcho& Echo : Echoes)
	{
		switch (Echo.Classification)
		{
		case EEchoClassification::Hostile: Hostile++; break;
		case EEchoClassification::Friendly: Friendly++; break;
		case EEchoClassification::Neutral: Neutral++; break;
		case EEchoClassification::Decoy: Decoy++; break;
		case EEchoClassification::Biologic: Biologic++; break;
		default: break;
		}

		if (Echo.bIsClosing) Closing++;
		else if (Echo.bIsOpening) Opening++;
		else Stationary++;

		AvgRange += Echo.OneWayRangeMeters;
		AvgDoppler += Echo.DopplerShiftHz;
		AvgSNR += Echo.SNRDB;

		if (Echo.bIsClosing)
		{
			MaxClosingSpeed = FMath::Max(MaxClosingSpeed, FMath::Abs(Echo.RadialSpeedKnots));
		}
	}

	return FString::Printf(
		TEXT("=== Sonar Detection Report: %d targets ===\n")
		TEXT("Classification: %d Hostile, %d Friendly, %d Neutral, %d Decoy, %d Biologic\n")
		TEXT("Motion: %d Closing, %d Opening, %d Stationary\n")
		TEXT("Avg Range: %.2f km | Avg Doppler: %+.1f Hz | Avg SNR: %.1f dB\n")
		TEXT("Max Closing Speed: %.1f knots"),
		Echoes.Num(),
		Hostile, Friendly, Neutral, Decoy, Biologic,
		Closing, Opening, Stationary,
		AvgRange / Echoes.Num() / 1000.0f,
		AvgDoppler / Echoes.Num(),
		AvgSNR / Echoes.Num(),
		MaxClosingSpeed);
}

int32 USonarDebugLibrary::CountEchoesByClassification(const TArray<FSonarEcho>& Echoes,
	EEchoClassification Classification)
{
	int32 Count = 0;
	for (const FSonarEcho& Echo : Echoes)
	{
		if (Echo.Classification == Classification) Count++;
	}
	return Count;
}

float USonarDebugLibrary::GetAverageDopplerShift(const TArray<FSonarEcho>& Echoes)
{
	if (Echoes.Num() == 0) return 0.0f;
	float Total = 0.0f;
	for (const FSonarEcho& Echo : Echoes) Total += Echo.DopplerShiftHz;
	return Total / Echoes.Num();
}

float USonarDebugLibrary::GetMaxClosingSpeedKnots(const TArray<FSonarEcho>& Echoes)
{
	float MaxSpeed = 0.0f;
	for (const FSonarEcho& Echo : Echoes)
	{
		if (Echo.bIsClosing)
		{
			MaxSpeed = FMath::Max(MaxSpeed, FMath::Abs(Echo.RadialSpeedKnots));
		}
	}
	return MaxSpeed;
}
