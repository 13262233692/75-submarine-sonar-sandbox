#include "Sonar/SonarRayTracing.h"
#include "SubmarineSonar.h"
#include "Sonar/SonarTargetComponent.h"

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

int32 FAcousticRay::GetNumTurningPoints() const
{
	int32 Count = 0;
	for (const FRayPoint& Pt : PathPoints)
	{
		if (Pt.bIsTurningPoint)
		{
			Count++;
		}
	}
	return Count;
}

USonarRayTracing::USonarRayTracing()
{
	Config.StepSizeMeters = 2.0f;
	Config.MinStepSizeMeters = 0.2f;
	Config.MaxRangeKilometers = 30.0f;
	Config.MaxDepthMeters = 5000.0f;
	Config.MaxSurfaceReflections = 3;
	Config.MaxBottomReflections = 3;
	Config.MaxTurningPoints = 10;
	Config.MaxStepsPerRay = 50000;
	Config.MaxTravelTimeSeconds = 60.0f;
	Config.MaxTransmissionLossDB = 100.0f;
	Config.SurfaceReflectionLossDB = 3.0f;
	Config.BottomReflectionLossDB = 8.0f;
	Config.AbsorptionCoefficientDBperKm = 0.15f;
	Config.SpreadingLossCoefficient = 15.0f;
	Config.bEnableGeometricSpreading = true;
	Config.bEnableAbsorption = true;
	Config.bEnableAdaptiveStepSize = true;
	Config.StepSizeGrowthFactor = 1.5f;
	Config.CriticalAngleThreshold = 0.005f;
	Config.bEnableTurningPointRefinement = true;
	Config.bEnableTargetDetection = true;
	Config.TargetDetectionRangeKilometers = 30.0f;
	Config.MinDetectionSNRDB = 6.0f;
	Config.SourceFrequencyHz = 1500.0f;
	Config.AmbientNoiseDB = 60.0f;
	Config.bTerminateRayOnHit = true;
	Config.MaxTargetsPerRay = 1;

	EchoProcessor = NewObject<USonarEchoProcessor>(this);
}

void USonarRayTracing::Initialize(USoundSpeedProfile* InSSP, const FRayTracingConfig& InConfig)
{
	SSP = InSSP;
	Config = InConfig;
	ValidateConfig();
}

void USonarRayTracing::ValidateConfig()
{
	Config.StepSizeMeters = FMath::Clamp(Config.StepSizeMeters, 0.1f, 500.0f);
	Config.MinStepSizeMeters = FMath::Clamp(Config.MinStepSizeMeters, 0.01f, Config.StepSizeMeters);
	Config.MaxStepsPerRay = FMath::Clamp(Config.MaxStepsPerRay, 100, 1000000);
	Config.MaxTurningPoints = FMath::Clamp(Config.MaxTurningPoints, 0, 100);
}

float USonarRayTracing::ComputeSnellConstant(float Depth, float LaunchAngleDeg) const
{
	if (!SSP)
	{
		return 0.0f;
	}

	const float C0 = SSP->GetSoundSpeedAtDepth(Depth);
	const float Gamma0 = FMath::DegreesToRadians(LaunchAngleDeg);
	return FMath::Cos(Gamma0) / C0;
}

float USonarRayTracing::ComputeGrazingAngleFromTheta(float GammaMagRad, bool bIsAscending) const
{
	const float Sign = bIsAscending ? 1.0f : -1.0f;
	return FMath::RadiansToDegrees(Sign * GammaMagRad);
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

float USonarRayTracing::GetAdaptiveStepSize(float CurrentStepSize, float Curvature, float Depth) const
{
	if (!Config.bEnableAdaptiveStepSize)
	{
		return Config.StepSizeMeters;
	}

	const float AbsCurvature = FMath::Abs(Curvature);

	if (AbsCurvature < KINDA_SMALL_NUMBER)
	{
		return FMath::Min(CurrentStepSize * Config.StepSizeGrowthFactor, Config.StepSizeMeters * 5.0f);
	}

	const float Radius = 1.0f / AbsCurvature;
	const float MinRadiusFraction = 0.05f;
	const float DesiredStep = Radius * MinRadiusFraction;

	const float NewStep = FMath::Clamp(DesiredStep, Config.MinStepSizeMeters, Config.StepSizeMeters * 3.0f);
	return NewStep;
}

USonarRayTracing::FAdvanceResult USonarRayTracing::AdvanceRayStep(FRayPoint& CurrentPoint,
	float& CurrentGammaRad, bool& bIsAscending,
	float SnellConstant, int32& SurfaceBounces, int32& BottomBounces,
	int32& TurningPoints, float& CumulativeLoss, float StepSize) const
{
	FAdvanceResult Result;
	Result.ActualStepSize = StepSize;

	if (!SSP)
	{
		Result.bTerminated = true;
		Result.TermReason = ERayTerminationReason::InvalidRay;
		return Result;
	}

	const float CurrentDepth = CurrentPoint.Depth;
	const float C = SSP->GetSoundSpeedAtDepth(CurrentDepth);
	const float dCdz = SSP->GetSoundSpeedGradientAtDepth(CurrentDepth);

	float CosGamma = SnellConstant * C;
	const float AbsCosGamma = FMath::Abs(CosGamma);

	if (AbsCosGamma > 1.0f + Config.CriticalAngleThreshold)
	{
		if (Config.bEnableTurningPointRefinement)
		{
			const bool bRefined = RefineTurningPoint(CurrentPoint, CurrentGammaRad, bIsAscending,
				SnellConstant, StepSize, TurningPoints);
			if (bRefined)
			{
				Result.bHitTurningPoint = true;
				Result.ActualStepSize *= 0.5f;
				return Result;
			}
		}

		CosGamma = FMath::Clamp(CosGamma, -1.0f, 1.0f);
		bIsAscending = !bIsAscending;
		TurningPoints++;
		Result.bHitTurningPoint = true;

		if (TurningPoints >= Config.MaxTurningPoints && Config.MaxTurningPoints > 0)
		{
			Result.bTerminated = true;
			Result.TermReason = ERayTerminationReason::SOFARChannelCycleDetected;
			return Result;
		}
	}
	else if (AbsCosGamma > 1.0f - Config.CriticalAngleThreshold)
	{
		const float Blend = (AbsCosGamma - (1.0f - Config.CriticalAngleThreshold)) / Config.CriticalAngleThreshold;
		const float Smoothed = FMath::Lerp(AbsCosGamma, 1.0f, FMath::SmoothStep(0.0f, 1.0f, Blend));
		CosGamma = FMath::Sign(CosGamma) * Smoothed;
	}
	else
	{
		CosGamma = FMath::Clamp(CosGamma, -1.0f, 1.0f);
	}

	const float GammaMag = FMath::Acos(CosGamma);
	CurrentGammaRad = bIsAscending ? GammaMag : -GammaMag;

	const float Curvature = -(1.0f / C) * dCdz * CosGamma;

	const float dRange = FMath::Abs(CosGamma) * StepSize;
	const float dDepth = -FMath::Sin(CurrentGammaRad) * StepSize;

	CurrentPoint.Range += dRange;
	CurrentPoint.Depth += dDepth;
	CurrentPoint.Position.X += dRange;
	CurrentPoint.Position.Z += -dDepth;

	CurrentPoint.SoundSpeed = SSP->GetSoundSpeedAtDepth(CurrentPoint.Depth);
	CurrentPoint.TravelTime += StepSize / CurrentPoint.SoundSpeed;
	CurrentPoint.GrazingAngleDeg = FMath::RadiansToDegrees(CurrentGammaRad);
	CurrentPoint.bIsTurningPoint = false;
	CurrentPoint.TurningPoints = TurningPoints;

	const float RangeKm = CurrentPoint.Range / 1000.0f;
	CurrentPoint.TransmissionLoss = ComputeTransmissionLoss(RangeKm, CurrentPoint.Depth) + CumulativeLoss;

	if (CurrentPoint.Depth <= 0.0f)
	{
		HandleSurfaceReflection(CurrentPoint, CurrentGammaRad, bIsAscending, SurfaceBounces, CumulativeLoss);
		Result.bHitSurface = true;

		if (SurfaceBounces > Config.MaxSurfaceReflections && Config.MaxSurfaceReflections > 0)
		{
			Result.bTerminated = true;
			Result.TermReason = ERayTerminationReason::SurfaceReflectionLimit;
			return Result;
		}
	}
	else if (CurrentPoint.Depth >= Config.MaxDepthMeters)
	{
		HandleBottomReflection(CurrentPoint, CurrentGammaRad, bIsAscending, BottomBounces, CumulativeLoss);
		Result.bHitBottom = true;

		if (BottomBounces > Config.MaxBottomReflections && Config.MaxBottomReflections > 0)
		{
			Result.bTerminated = true;
			Result.TermReason = ERayTerminationReason::BottomReflectionLimit;
			return Result;
		}
	}

	CurrentPoint.SurfaceBounces = SurfaceBounces;
	CurrentPoint.BottomBounces = BottomBounces;

	return Result;
}

bool USonarRayTracing::RefineTurningPoint(FRayPoint& CurrentPoint, float& GammaRad, bool& bIsAscending,
	float SnellConstant, float StepSize, int32& TurningPoints) const
{
	if (!SSP)
	{
		return false;
	}

	const int32 MaxBisectionSteps = 20;
	const float Tolerance = 0.001f;

	float LowDepth = CurrentPoint.Depth;
	float HighDepth = CurrentPoint.Depth;

	const float DirSign = bIsAscending ? -1.0f : 1.0f;
	float TestDepth = CurrentPoint.Depth;

	for (int32 i = 0; i < 10; i++)
	{
		TestDepth += DirSign * StepSize * 0.1f;
		const float CTest = SSP->GetSoundSpeedAtDepth(FMath::Max(0.0f, FMath::Min(Config.MaxDepthMeters, TestDepth)));
		const float CosTest = SnellConstant * CTest;

		if (bIsAscending)
		{
			if (FMath::Abs(CosTest) < 1.0f)
			{
				LowDepth = TestDepth;
			}
			else
			{
				HighDepth = TestDepth;
				break;
			}
		}
		else
		{
			if (FMath::Abs(CosTest) < 1.0f)
			{
				HighDepth = TestDepth;
			}
			else
			{
				LowDepth = TestDepth;
				break;
			}
		}
	}

	float MidDepth = (LowDepth + HighDepth) * 0.5f;
	float BestGamma = 0.0f;
	float BestDepth = MidDepth;

	for (int32 i = 0; i < MaxBisectionSteps; i++)
	{
		MidDepth = (LowDepth + HighDepth) * 0.5f;
		const float CMid = SSP->GetSoundSpeedAtDepth(MidDepth);
		const float CosMid = SnellConstant * CMid;
		const float AbsCosMid = FMath::Abs(CosMid);

		if (AbsCosMid <= 1.0f)
		{
			BestGamma = FMath::Acos(FMath::Clamp(CosMid, -1.0f, 1.0f));
			BestDepth = MidDepth;
			if (bIsAscending)
			{
				HighDepth = MidDepth;
			}
			else
			{
				LowDepth = MidDepth;
			}
		}
		else
		{
			if (bIsAscending)
			{
				LowDepth = MidDepth;
			}
			else
			{
				HighDepth = MidDepth;
			}
		}

		if (FMath::Abs(HighDepth - LowDepth) < Tolerance)
		{
			break;
		}
	}

	const float CBest = SSP->GetSoundSpeedAtDepth(BestDepth);
	const float dRange = FMath::Abs(StepSize * 0.3f);

	CurrentPoint.Depth = BestDepth;
	CurrentPoint.Position.Z = -BestDepth;
	CurrentPoint.Range += dRange;
	CurrentPoint.Position.X += dRange;
	CurrentPoint.SoundSpeed = CBest;
	CurrentPoint.TravelTime += StepSize * 0.3f / CBest;
	CurrentPoint.bIsTurningPoint = true;
	CurrentPoint.GrazingAngleDeg = 0.0f;
	CurrentPoint.TurningPoints = TurningPoints + 1;

	bIsAscending = !bIsAscending;
	GammaRad = bIsAscending ? BestGamma : -BestGamma;
	TurningPoints++;

	const float RangeKm = CurrentPoint.Range / 1000.0f;
	const float BaseLoss = ComputeTransmissionLoss(RangeKm, BestDepth);

	return true;
}

void USonarRayTracing::HandleSurfaceReflection(FRayPoint& Point, float& GammaRad, bool& bIsAscending,
	int32& BounceCount, float& Loss) const
{
	BounceCount++;
	Loss += Config.SurfaceReflectionLossDB;
	Point.Depth = 0.0f;
	Point.Position.Z = 0.0f;

	const float AbsGamma = FMath::Abs(GammaRad);
	GammaRad = -AbsGamma;
	bIsAscending = false;

	Point.GrazingAngleDeg = FMath::RadiansToDegrees(GammaRad);
}

void USonarRayTracing::HandleBottomReflection(FRayPoint& Point, float& GammaRad, bool& bIsAscending,
	int32& BounceCount, float& Loss) const
{
	BounceCount++;
	Loss += Config.BottomReflectionLossDB;
	Point.Depth = Config.MaxDepthMeters;
	Point.Position.Z = -Config.MaxDepthMeters;

	const float AbsGamma = FMath::Abs(GammaRad);
	GammaRad = AbsGamma;
	bIsAscending = true;

	Point.GrazingAngleDeg = FMath::RadiansToDegrees(GammaRad);
}

bool USonarRayTracing::CheckTermination(const FRayPoint& Point, int32 SurfaceBounces,
	int32 BottomBounces, int32 TurningPoints, int32 StepCount,
	ERayTerminationReason& OutReason) const
{
	const float MaxRangeMeters = Config.MaxRangeKilometers * 1000.0f;

	if (Point.Range >= MaxRangeMeters)
	{
		OutReason = ERayTerminationReason::MaxRangeReached;
		return true;
	}

	if (Point.TravelTime >= Config.MaxTravelTimeSeconds)
	{
		OutReason = ERayTerminationReason::MaxTravelTime;
		return true;
	}

	if (Point.TransmissionLoss >= Config.MaxTransmissionLossDB)
	{
		OutReason = ERayTerminationReason::TransmissionLossThreshold;
		return true;
	}

	if (StepCount >= Config.MaxStepsPerRay)
	{
		OutReason = ERayTerminationReason::MaxStepCount;
		return true;
	}

	if (Config.MaxTurningPoints > 0 && TurningPoints >= Config.MaxTurningPoints)
	{
		OutReason = ERayTerminationReason::SOFARChannelCycleDetected;
		return true;
	}

	OutReason = ERayTerminationReason::None;
	return false;
}

FAcousticRay USonarRayTracing::TraceSingleRay(const FVector& LaunchPosition,
	float LaunchAngleDeg, float AzimuthAngleDeg)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(SonarRayTracing_TraceSingleRay);

	FAcousticRay Ray;
	Ray.RayID = 0;
	Ray.LaunchAngleDeg = LaunchAngleDeg;
	Ray.TerminationReason = ERayTerminationReason::None;

	if (!SSP)
	{
		Ray.TerminationReason = ERayTerminationReason::InvalidRay;
		return Ray;
	}

	const float LaunchDepth = FMath::Abs(LaunchPosition.Z);
	const float SnellConstant = ComputeSnellConstant(LaunchDepth, LaunchAngleDeg);
	const float CosAzimuth = FMath::Cos(FMath::DegreesToRadians(AzimuthAngleDeg));
	const float SinAzimuth = FMath::Sin(FMath::DegreesToRadians(AzimuthAngleDeg));

	if (FMath::IsNearlyZero(SnellConstant) && FMath::IsNearlyZero(LaunchAngleDeg))
	{
		UE_LOG(LogSubmarineSonar, VeryVerbose,
			TEXT("Ray at %.1fm depth with 0° launch angle - SOFAR channel mode"), LaunchDepth);
	}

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
	StartPoint.TurningPoints = 0;
	StartPoint.bIsTurningPoint = false;
	Ray.PathPoints.Add(StartPoint);

	FRayPoint CurrentPoint = StartPoint;
	float CurrentGammaRad = FMath::DegreesToRadians(LaunchAngleDeg);
	bool bIsAscending = LaunchAngleDeg >= 0.0f;
	int32 SurfaceBounces = 0;
	int32 BottomBounces = 0;
	int32 TurningPoints = 0;
	float CumulativeLoss = 0.0f;
	float CurrentStepSize = Config.StepSizeMeters;

	Ray.PathPoints.Reserve(FMath::Min(Config.MaxStepsPerRay, 10000));

	int32 StepCount = 0;
	int32 HitsOnThisRay = 0;

	for (; StepCount < Config.MaxStepsPerRay; StepCount++)
	{
		const float C = SSP->GetSoundSpeedAtDepth(CurrentPoint.Depth);
		const float dCdz = SSP->GetSoundSpeedGradientAtDepth(CurrentPoint.Depth);
		const float CosGamma = SnellConstant * C;
		const float Curvature = -(1.0f / C) * dCdz * FMath::Abs(CosGamma);

		if (Config.bEnableAdaptiveStepSize)
		{
			CurrentStepSize = GetAdaptiveStepSize(CurrentStepSize, Curvature, CurrentPoint.Depth);
		}

		FRayPoint PrevPoint = CurrentPoint;
		FRayPoint PrevProjected;
		PrevProjected.Position = LaunchPosition + FVector(PrevPoint.Range * CosAzimuth, PrevPoint.Range * SinAzimuth, 0);
		PrevProjected.Position.Z = PrevPoint.Position.Z;

		FAdvanceResult Result = AdvanceRayStep(CurrentPoint, CurrentGammaRad, bIsAscending,
			SnellConstant, SurfaceBounces, BottomBounces, TurningPoints, CumulativeLoss, CurrentStepSize);

		FRayPoint ProjectedPoint = CurrentPoint;
		ProjectedPoint.Position.X = LaunchPosition.X + CurrentPoint.Range * CosAzimuth;
		ProjectedPoint.Position.Y = LaunchPosition.Y + CurrentPoint.Range * SinAzimuth;

		FAdvanceResult TargetHitResult = CheckSegmentForTargets(PrevProjected, ProjectedPoint);
		if (TargetHitResult.bHitTarget && HitsOnThisRay < Config.MaxTargetsPerRay)
		{
			ProcessRayHit(Ray, TargetHitResult, LaunchPosition);
			HitsOnThisRay++;

			if (Ray.bHasHit)
			{
				ProjectedPoint.bHitTarget = true;
				ProjectedPoint.HitTargetID = Ray.HitEcho.TargetID;
			}

			if (Config.bTerminateRayOnHit)
			{
				Ray.TerminationReason = ERayTerminationReason::TargetHit;
				Ray.PathPoints.Add(ProjectedPoint);
				StepCount++;
				break;
			}
		}

		Ray.PathPoints.Add(ProjectedPoint);

		ERayTerminationReason TermReason;
		if (CheckTermination(ProjectedPoint, SurfaceBounces, BottomBounces,
			TurningPoints, StepCount, TermReason))
		{
			Ray.TerminationReason = TermReason;
			break;
		}

		if (Result.bTerminated)
		{
			Ray.TerminationReason = Result.TermReason;
			break;
		}
	}

	Ray.TotalSteps = StepCount + 1;
	LastTraceTotalSteps += Ray.TotalSteps;

	if (Ray.PathPoints.Num() > 0)
	{
		const FRayPoint& LastPoint = Ray.PathPoints.Last();
		Ray.TotalRange = LastPoint.Range;
		Ray.TotalTravelTime = LastPoint.TravelTime;
		Ray.TotalTransmissionLoss = LastPoint.TransmissionLoss;
	}

	if (Ray.TerminationReason == ERayTerminationReason::None)
	{
		Ray.TerminationReason = ERayTerminationReason::MaxStepCount;
	}

	return Ray;
}

TArray<FAcousticRay> USonarRayTracing::TraceRayFan(const FVector& LaunchPosition,
	float MinAngleDeg, float MaxAngleDeg, int32 NumRays, float AzimuthAngleDeg)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(SonarRayTracing_TraceRayFan);

	TArray<FAcousticRay> Rays;

	if (NumRays <= 0 || !SSP)
	{
		return Rays;
	}

	LastTraceTotalSteps = 0;
	LastDetectedEchoes.Empty();
	SourceLocation = LaunchPosition;
	Rays.Reserve(NumRays);

	const float AngleStep = (NumRays == 1) ? 0.0f : (MaxAngleDeg - MinAngleDeg) / (NumRays - 1);

	const float LaunchDepth = FMath::Abs(LaunchPosition.Z);
	const float SOFARAxisDepth = SSP->GetSOFARAxisDepth();
	const float SOFARDistance = FMath::Abs(LaunchDepth - SOFARAxisDepth);

	if (SOFARDistance < 200.0f)
	{
		UE_LOG(LogSubmarineSonar, Log,
			TEXT("TraceRayFan: Launch depth %.1fm is near SOFAR axis (%.1fm). ")
			TEXT("Will use SOFAR-optimized tracing parameters."),
			LaunchDepth, SOFARAxisDepth);
	}

	for (int32 i = 0; i < NumRays; i++)
	{
		const float LaunchAngle = MinAngleDeg + i * AngleStep;
		FAcousticRay Ray = TraceSingleRay(LaunchPosition, LaunchAngle, AzimuthAngleDeg);
		Ray.RayID = i;
		Rays.Add(Ray);
	}

	int32 TotalSteps = 0;
	int32 TerminatedByTL = 0;
	int32 TerminatedByRange = 0;
	int32 TerminatedBySOFAR = 0;
	int32 TerminatedByTarget = 0;
	int32 NumTargetsDetected = 0;
	float ClosestTargetRange = MAX_FLT;
	float ClosingTargets = 0;
	float OpeningTargets = 0;

	for (const FAcousticRay& Ray : Rays)
	{
		TotalSteps += Ray.TotalSteps;
		switch (Ray.TerminationReason)
		{
		case ERayTerminationReason::TransmissionLossThreshold: TerminatedByTL++; break;
		case ERayTerminationReason::MaxRangeReached: TerminatedByRange++; break;
		case ERayTerminationReason::SOFARChannelCycleDetected: TerminatedBySOFAR++; break;
		case ERayTerminationReason::TargetHit: TerminatedByTarget++; break;
		default: break;
		}

		if (Ray.bHasHit)
		{
			NumTargetsDetected++;
			ClosestTargetRange = FMath::Min(ClosestTargetRange, Ray.HitEcho.OneWayRangeMeters);
			if (Ray.HitEcho.bIsClosing) ClosingTargets++;
			if (Ray.HitEcho.bIsOpening) OpeningTargets++;
		}
	}

	UE_LOG(LogSubmarineSonar, Log,
		TEXT("Ping complete: %d rays, %d total steps, avg %.0f steps/ray. ")
		TEXT("Terminations: %d range, %d TL, %d SOFAR, %d target. ")
		TEXT("Detections: %d targets (%.0f closing, %.0f opening), closest %.1fkm"),
		Rays.Num(), TotalSteps, Rays.Num() > 0 ? (float)TotalSteps / Rays.Num() : 0.0f,
		TerminatedByRange, TerminatedByTL, TerminatedBySOFAR, TerminatedByTarget,
		NumTargetsDetected, ClosingTargets, OpeningTargets,
		ClosestTargetRange < MAX_FLT ? ClosestTargetRange / 1000.0f : 0.0f);

	return Rays;
}

TArray<FVector> USonarRayTracing::GenerateEnvelopeSurfacePoints(const TArray<FAcousticRay>& Rays,
	int32 Subdivisions) const
{
	TArray<FVector> EnvelopePoints;

	if (Rays.Num() < 2)
	{
		return EnvelopePoints;
	}

	int32 MinPoints = INT32_MAX;
	for (const FAcousticRay& Ray : Rays)
	{
		MinPoints = FMath::Min(MinPoints, Ray.PathPoints.Num());
	}

	if (MinPoints < 2)
	{
		return EnvelopePoints;
	}

	EnvelopePoints.Reserve((Rays.Num() - 1) * MinPoints * (Subdivisions + 1));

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

void USonarRayTracing::RegisterTarget(USonarTargetComponent* Target)
{
	if (!Target || RegisteredTargets.Contains(Target))
	{
		return;
	}

	RegisteredTargets.Add(Target);
	UE_LOG(LogSubmarineSonar, Log,
		TEXT("Registered sonar target #%d (type=%d)"),
		Target->GetTargetID(), (int32)Target->GetTargetSignature().TargetType);
}

void USonarRayTracing::UnregisterTarget(USonarTargetComponent* Target)
{
	if (!Target)
	{
		return;
	}

	RegisteredTargets.Remove(Target);
}

void USonarRayTracing::ClearAllTargets()
{
	RegisteredTargets.Empty();
	LastDetectedEchoes.Empty();
}

bool USonarRayTracing::CheckTargetIntersection(const FVector& RayOrigin,
	const FVector& RayDir, float RayMaxRange, FAdvanceResult& OutResult) const
{
	if (!Config.bEnableTargetDetection || RegisteredTargets.Num() == 0)
	{
		return false;
	}

	const float MaxRange = FMath::Min(RayMaxRange, Config.TargetDetectionRangeKilometers * 1000.0f);

	USonarTargetComponent* ClosestTarget = nullptr;
	float ClosestDistance = MAX_FLT;
	FVector ClosestPoint = FVector::ZeroVector;
	FVector ClosestNormal = FVector::ZeroVector;

	for (USonarTargetComponent* Target : RegisteredTargets)
	{
		if (!Target || !Target->GetOwner())
		{
			continue;
		}

		const FSonarTargetSignature& Sig = Target->GetTargetSignature();
		if (Sig.bIsSilentRunning)
		{
			continue;
		}

		float HitDistance = 0.0f;
		FVector HitPoint = FVector::ZeroVector;
		FVector HitNormal = FVector::ZeroVector;

		if (Target->GetRayIntersection(RayOrigin, RayDir, MaxRange, HitDistance, HitPoint, HitNormal))
		{
			if (HitDistance < ClosestDistance)
			{
				ClosestDistance = HitDistance;
				ClosestTarget = Target;
				ClosestPoint = HitPoint;
				ClosestNormal = HitNormal;
			}
		}
	}

	if (ClosestTarget)
	{
		OutResult.bHitTarget = true;
		OutResult.HitTarget = ClosestTarget;
		OutResult.HitPoint = ClosestPoint;
		OutResult.HitNormal = ClosestNormal;
		OutResult.HitDistance = ClosestDistance;
		return true;
	}

	return false;
}

USonarRayTracing::FAdvanceResult USonarRayTracing::CheckSegmentForTargets(
	const FRayPoint& StartPoint, const FRayPoint& EndPoint) const
{
	FAdvanceResult Result;

	if (!Config.bEnableTargetDetection || RegisteredTargets.Num() == 0)
	{
		return Result;
	}

	const FVector SegmentDir = EndPoint.Position - StartPoint.Position;
	const float SegmentLength = SegmentDir.Size();

	if (SegmentLength < KINDA_SMALL_NUMBER)
	{
		return Result;
	}

	const FVector Dir = SegmentDir / SegmentLength;
	CheckTargetIntersection(StartPoint.Position, Dir, SegmentLength, Result);

	return Result;
}

void USonarRayTracing::ProcessRayHit(FAcousticRay& Ray, const FAdvanceResult& HitResult,
	const FVector& LaunchPosition)
{
	if (!EchoProcessor || !HitResult.bHitTarget)
	{
		return;
	}

	if (HitResult.HitTarget)
	{
		EchoProcessor->SetSourceFrequency(Config.SourceFrequencyHz);
	}

	FSonarEcho Echo = EchoProcessor->ProcessEcho(
		LaunchPosition,
		SourceVelocity,
		HitResult.HitPoint,
		HitResult.HitNormal,
		Ray,
		HitResult.HitTarget,
		Config.AmbientNoiseDB
	);

	Echo.EchoID = NextEchoID++;
	Echo.SourceRayID = Ray.RayID;

	if (Echo.SNRDB >= Config.MinDetectionSNRDB)
	{
		Ray.bHasHit = true;
		Ray.HitEcho = Echo;
		LastDetectedEchoes.Add(Echo);

		FRayPoint HitPoint;
		HitPoint.Position = HitResult.HitPoint;
		HitPoint.Depth = FMath::Abs(HitResult.HitPoint.Z);
		HitPoint.Range = FVector::Dist2D(LaunchPosition, HitResult.HitPoint);
		HitPoint.TravelTime = Echo.RoundTripTimeSeconds * 0.5f;
		HitPoint.TransmissionLoss = Echo.ReturnLossDB * 0.5f;
		HitPoint.bHitTarget = true;
		HitPoint.HitTargetID = Echo.TargetID;
		HitPoint.HitNormal = HitResult.HitNormal;

		if (Ray.PathPoints.Num() > 0)
		{
			const FRayPoint& LastPt = Ray.PathPoints.Last();
			HitPoint.GrazingAngleDeg = LastPt.GrazingAngleDeg;
			HitPoint.SoundSpeed = LastPt.SoundSpeed;
			HitPoint.SurfaceBounces = LastPt.SurfaceBounces;
			HitPoint.BottomBounces = LastPt.BottomBounces;
			HitPoint.TurningPoints = LastPt.TurningPoints;
		}

		Ray.PathPoints.Add(HitPoint);
	}
}
