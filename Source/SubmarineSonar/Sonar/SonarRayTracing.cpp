#include "Sonar/SonarRayTracing.h"
#include "SubmarineSonar.h"

float FAcousticRay::GetCurvatureRadiusAtPoint(int32 PointIndex) const
{
	if (PointIndex < 0 || PointIndex >= PathPoints.Num() - 1)
	{
		return 0.0f;
	}

	const FRayPoint& P0 = PathPoints[FMath::Max(0, PointIndex - 1)];
	const FRayPoint& P1 = PathPoints[PointIndex];
	const FRayPoint& P2 = PathPoints[FMath::Min(PathPoints.Num() - 1, PointIndex + 1)];

	const FVector& A = P0.Position;
	const FVector& B = P1.Position;
	const FVector& C = P2.Position;

	const float AB = FVector::Dist(A, B);
	const float BC = FVector::Dist(B, C);
	const float AC = FVector::Dist(A, C);

	if (AB < KINDA_SMALL_NUMBER || BC < KINDA_SMALL_NUMBER || AC < KINDA_SMALL_NUMBER)
	{
		return 0.0f;
	}

	const float SemiPerim = (AB + BC + AC) * 0.5f;
	const float AreaSq = SemiPerim * (SemiPerim - AB) * (SemiPerim - BC) * (SemiPerim - AC);

	if (AreaSq <= 0.0f)
	{
		return 0.0f;
	}

	const float Area = FMath::Sqrt(AreaSq);
	return (AB * BC * AC) / (4.0f * Area);
}

USonarRayTracing::USonarRayTracing()
{
	Config.StepSizeMeters = 0.5f;
	Config.MaxRangeKilometers = 50.0f;
	Config.MaxDepthMeters = 5000.0f;
	Config.MaxSurfaceReflections = 5;
	Config.MaxBottomReflections = 5;
	Config.SurfaceReflectionLossDB = 3.0f;
	Config.BottomReflectionLossDB = 8.0f;
	Config.AbsorptionCoefficientDBperKm = 0.15f;
	Config.SpreadingLossCoefficient = 15.0f;
	Config.bEnableGeometricSpreading = true;
	Config.bEnableAbsorption = true;
}

void USonarRayTracing::Initialize(USoundSpeedProfile* InSSP, const FRayTracingConfig& InConfig)
{
	SSP = InSSP;
	Config = InConfig;
}

float USonarRayTracing::ComputeSnellConstant(float Depth, float LaunchAngleDeg) const
{
	if (!SSP)
	{
		return 0.0f;
	}

	const float C0 = SSP->GetSoundSpeedAtDepth(Depth);
	const float Theta0 = FMath::DegreesToRadians(90.0f - LaunchAngleDeg);
	return FMath::Cos(Theta0) / C0;
}

float USonarRayTracing::ComputeGrazingAngle(float CurrentAngleRad) const
{
	return 90.0f - FMath::RadiansToDegrees(CurrentAngleRad);
}

float USonarRayTracing::ComputeTransmissionLoss(float RangeKm, float Depth) const
{
	float Loss = 0.0f;

	if (Config.bEnableGeometricSpreading && RangeKm > 0.001f)
	{
		Loss += Config.SpreadingLossCoefficient * FMath::LogX(10.0f, RangeKm * 1000.0f);
	}

	if (Config.bEnableAbsorption)
	{
		Loss += Config.AbsorptionCoefficientDBperKm * RangeKm;
	}

	return Loss;
}

void USonarRayTracing::AdvanceRayStep(FRayPoint& CurrentPoint, float& CurrentAngleRad, float SnellConstant,
	int32& SurfaceBounces, int32& BottomBounces, float& CumulativeLoss) const
{
	if (!SSP)
	{
		return;
	}

	const float StepSize = Config.StepSizeMeters;

	const float C = SSP->GetSoundSpeedAtDepth(CurrentPoint.Depth);
	const float dCdz = SSP->GetSoundSpeedGradientAtDepth(CurrentPoint.Depth);

	const float CosTheta = SnellConstant * C;
	const float Theta = FMath::Acos(FMath::Clamp(CosTheta, -1.0f, 1.0f));
	CurrentAngleRad = Theta;

	const float Curvature = -dCdz * CosTheta / C;
	const float Radius = FMath::Abs(Curvature) > KINDA_SMALL_NUMBER ? 1.0f / Curvature : 1e6f;

	const float dRange = StepSize * FMath::Sin(Theta);
	const float dDepth = StepSize * FMath::Cos(Theta);

	const float NewRange = CurrentPoint.Range + dRange;
	const float NewDepth = CurrentPoint.Depth + dDepth;

	CurrentPoint.Range = NewRange;
	CurrentPoint.Depth = NewDepth;
	CurrentPoint.Position.X += dRange;
	CurrentPoint.Position.Z += dDepth;

	CurrentPoint.SoundSpeed = SSP->GetSoundSpeedAtDepth(NewDepth);
	CurrentPoint.TravelTime += StepSize / CurrentPoint.SoundSpeed;
	CurrentPoint.GrazingAngleDeg = ComputeGrazingAngle(CurrentAngleRad);

	const float RangeKm = NewRange / 1000.0f;
	CurrentPoint.TransmissionLoss = ComputeTransmissionLoss(RangeKm, NewDepth) + CumulativeLoss;

	if (CurrentPoint.Depth <= 0.0f)
	{
		HandleSurfaceReflection(CurrentPoint, CurrentAngleRad, SurfaceBounces, CumulativeLoss);
	}
	else if (CurrentPoint.Depth >= Config.MaxDepthMeters)
	{
		HandleBottomReflection(CurrentPoint, CurrentAngleRad, BottomBounces, CumulativeLoss);
	}

	CurrentPoint.SurfaceBounces = SurfaceBounces;
	CurrentPoint.BottomBounces = BottomBounces;
}

void USonarRayTracing::HandleSurfaceReflection(FRayPoint& Point, float& AngleRad, int32& BounceCount, float& Loss) const
{
	BounceCount++;
	Loss += Config.SurfaceReflectionLossDB;
	Point.Depth = 0.0f;
	Point.Position.Z = 0.0f;

	const float Grazing = ComputeGrazingAngle(AngleRad);
	AngleRad = FMath::DegreesToRadians(90.0f + FMath::Abs(Grazing));
}

void USonarRayTracing::HandleBottomReflection(FRayPoint& Point, float& AngleRad, int32& BounceCount, float& Loss) const
{
	BounceCount++;
	Loss += Config.BottomReflectionLossDB;
	Point.Depth = Config.MaxDepthMeters;
	Point.Position.Z = -Config.MaxDepthMeters;

	const float Grazing = ComputeGrazingAngle(AngleRad);
	AngleRad = FMath::DegreesToRadians(90.0f - FMath::Abs(Grazing));
}

bool USonarRayTracing::CheckTermination(const FRayPoint& Point, int32 SurfaceBounces, int32 BottomBounces,
	ERayTerminationReason& OutReason) const
{
	const float MaxRangeMeters = Config.MaxRangeKilometers * 1000.0f;

	if (Point.Range >= MaxRangeMeters)
	{
		OutReason = ERayTerminationReason::MaxRangeReached;
		return true;
	}

	if (SurfaceBounces > Config.MaxSurfaceReflections)
	{
		OutReason = ERayTerminationReason::SurfaceReflectionLimit;
		return true;
	}

	if (BottomBounces > Config.MaxBottomReflections)
	{
		OutReason = ERayTerminationReason::BottomReflectionLimit;
		return true;
	}

	OutReason = ERayTerminationReason::None;
	return false;
}

FAcousticRay USonarRayTracing::TraceSingleRay(const FVector& LaunchPosition, float LaunchAngleDeg, float AzimuthAngleDeg)
{
	FAcousticRay Ray;
	Ray.RayID = 0;
	Ray.LaunchAngleDeg = LaunchAngleDeg;
	Ray.TerminationReason = ERayTerminationReason::None;

	if (!SSP)
	{
		Ray.TerminationReason = ERayTerminationReason::InvalidRay;
		UE_LOG(LogSubmarineSonar, Warning, TEXT("Cannot trace ray: SSP not initialized"));
		return Ray;
	}

	const float LaunchDepth = FMath::Abs(LaunchPosition.Z);
	const float SnellConstant = ComputeSnellConstant(LaunchDepth, LaunchAngleDeg);
	const float CosAzimuth = FMath::Cos(FMath::DegreesToRadians(AzimuthAngleDeg));
	const float SinAzimuth = FMath::Sin(FMath::DegreesToRadians(AzimuthAngleDeg));

	FRayPoint StartPoint;
	StartPoint.Position = LaunchPosition;
	StartPoint.Depth = LaunchDepth;
	StartPoint.Range = 0.0f;
	StartPoint.TravelTime = 0.0f;
	StartPoint.GrazingAngleDeg = LaunchAngleDeg;
	StartPoint.SoundSpeed = SSP->GetSoundSpeedAtDepth(LaunchDepth);
	StartPoint.TransmissionLoss = 0.0f;
	StartPoint.SurfaceBounces = 0;
	StartPoint.BottomBounces = 0;
	Ray.PathPoints.Add(StartPoint);

	FRayPoint CurrentPoint = StartPoint;
	float CurrentAngleRad = FMath::DegreesToRadians(90.0f - LaunchAngleDeg);
	int32 SurfaceBounces = 0;
	int32 BottomBounces = 0;
	float CumulativeLoss = 0.0f;

	const float MaxRangeMeters = Config.MaxRangeKilometers * 1000.0f;
	const int32 MaxSteps = FMath::CeilToInt(MaxRangeMeters / Config.StepSizeMeters) + 100;
	const int32 MaxStepsClamped = FMath::Min(MaxSteps, 500000);

	for (int32 Step = 0; Step < MaxStepsClamped; Step++)
	{
		AdvanceRayStep(CurrentPoint, CurrentAngleRad, SnellConstant, SurfaceBounces, BottomBounces, CumulativeLoss);

		FRayPoint ProjectedPoint = CurrentPoint;
		ProjectedPoint.Position.X = LaunchPosition.X + CurrentPoint.Range * CosAzimuth;
		ProjectedPoint.Position.Y = LaunchPosition.Y + CurrentPoint.Range * SinAzimuth;

		Ray.PathPoints.Add(ProjectedPoint);

		ERayTerminationReason TermReason;
		if (CheckTermination(ProjectedPoint, SurfaceBounces, BottomBounces, TermReason))
		{
			Ray.TerminationReason = TermReason;
			break;
		}
	}

	if (Ray.PathPoints.Num() > 0)
	{
		const FRayPoint& LastPoint = Ray.PathPoints.Last();
		Ray.TotalRange = LastPoint.Range;
		Ray.TotalTravelTime = LastPoint.TravelTime;
		Ray.TotalTransmissionLoss = LastPoint.TransmissionLoss;
	}

	return Ray;
}

TArray<FAcousticRay> USonarRayTracing::TraceRayFan(const FVector& LaunchPosition,
	float MinAngleDeg, float MaxAngleDeg, int32 NumRays, float AzimuthAngleDeg)
{
	TArray<FAcousticRay> Rays;

	if (NumRays <= 0)
	{
		return Rays;
	}

	Rays.Reserve(NumRays);

	const float AngleStep = (NumRays == 1) ? 0.0f : (MaxAngleDeg - MinAngleDeg) / (NumRays - 1);

	for (int32 i = 0; i < NumRays; i++)
	{
		const float LaunchAngle = MinAngleDeg + i * AngleStep;
		FAcousticRay Ray = TraceSingleRay(LaunchPosition, LaunchAngle, AzimuthAngleDeg);
		Ray.RayID = i;
		Rays.Add(Ray);
	}

	return Rays;
}

TArray<FVector> USonarRayTracing::GenerateEnvelopeSurfacePoints(const TArray<FAcousticRay>& Rays, int32 Subdivisions) const
{
	TArray<FVector> EnvelopePoints;

	if (Rays.Num() < 2)
	{
		return EnvelopePoints;
	}

	int32 MaxPointsPerRay = 0;
	for (const FAcousticRay& Ray : Rays)
	{
		MaxPointsPerRay = FMath::Max(MaxPointsPerRay, Ray.PathPoints.Num());
	}

	if (MaxPointsPerRay == 0)
	{
		return EnvelopePoints;
	}

	EnvelopePoints.Reserve(MaxPointsPerRay * Rays.Num() * (Subdivisions + 1));

	for (int32 RayIdx = 0; RayIdx < Rays.Num() - 1; RayIdx++)
	{
		const FAcousticRay& RayA = Rays[RayIdx];
		const FAcousticRay& RayB = Rays[RayIdx + 1];

		if (RayA.PathPoints.Num() < 2 || RayB.PathPoints.Num() < 2)
		{
			continue;
		}

		const int32 NumSamples = FMath::Min(RayA.PathPoints.Num(), RayB.PathPoints.Num());

		for (int32 PtIdx = 0; PtIdx < NumSamples; PtIdx++)
		{
			const FVector& PA = RayA.PathPoints[PtIdx].Position;
			const FVector& PB = RayB.PathPoints[PtIdx].Position;

			for (int32 Sub = 0; Sub <= Subdivisions; Sub++)
			{
				const float Alpha = Subdivisions > 0 ? static_cast<float>(Sub) / Subdivisions : 0.0f;
				EnvelopePoints.Add(FMath::Lerp(PA, PB, Alpha));
			}
		}
	}

	return EnvelopePoints;
}
