#include "Sonar/SonarArrayComponent.h"
#include "SubmarineSonar.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "ProfilingDebugging/ScopedTimers.h"
#include "Sonar/SonarTargetComponent.h"
#include "UI/RadarHUDComponent.h"

USonarArrayComponent::USonarArrayComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;

	MinElevationAngleDeg = -60.0f;
	MaxElevationAngleDeg = 60.0f;
	NumElevationRays = 60;
	HorizontalBeamwidthDeg = 360.0f;
	NumAzimuthAngles = 1;
	PingIntervalSeconds = 5.0f;
	bAutoFire = true;
	ArrayOffset = FVector::ZeroVector;
	FrameTimeBudgetMs = 8.0f;
	bEnableInProgressUpdates = false;
	RaysPerFrameBatch = 10;
	LastPingTime = 0.0f;
	TotalRaysTraced = 0;
	LastPingDurationMs = 0.0f;
	LastPingTotalSteps = 0;

	PingState = ESonarPingState::Idle;
	PingProgress = 0.0f;
	TimeSinceLastPing = 0.0f;
	PingStartTime = 0.0;
	CurrentRayIndex = 0;
	TotalRaysToTrace = 0;
	CurrentAzimuth = 0.0f;
	AzimuthStart = 0.0f;
	AzimuthEnd = 0.0f;
	AzimuthStep = 0.0f;
	CurrentAzimuthIndex = 0;
	bWasNearSOFAR = false;
}

void USonarArrayComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner())
	{
		LastSourceLocation = GetOwner()->GetActorLocation();
		LastSourceVelocity = FVector::ZeroVector;
	}

	if (!RayTracer)
	{
		RayTracer = NewObject<USonarRayTracing>(this);
		if (SSP)
		{
			RayTracer->Initialize(SSP, TracingConfig);
		}
	}

	PreviouslyDetectedTargetIDs.Empty();
}

void USonarArrayComponent::InitializeSonar(USoundSpeedProfile* InSSP)
{
	SSP = InSSP;

	if (!RayTracer)
	{
		RayTracer = NewObject<USonarRayTracing>(this);
	}

	RayTracer->Initialize(SSP, TracingConfig);
	UE_LOG(LogSubmarineSonar, Log, TEXT("Sonar array initialized with SSP"));
}

int32 USonarArrayComponent::ComputeEstimatedTotalRays() const
{
	return NumAzimuthAngles * NumElevationRays;
}

float USonarArrayComponent::EstimatePingDurationMs() const
{
	const int32 TotalRays = ComputeEstimatedTotalRays();
	const float AvgStepsPerRay = 1500.0f;
	const float CostPerStepNs = 100.0f;
	const float EstimatedMs = (TotalRays * AvgStepsPerRay * CostPerStepNs) / 1e6f;
	return EstimatedMs;
}

void USonarArrayComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TimeSinceLastPing += DeltaTime;

	if (GetOwner() && DeltaTime > KINDA_SMALL_NUMBER)
	{
		const FVector CurrentLocation = GetOwner()->GetActorLocation();
		LastSourceVelocity = (CurrentLocation - LastSourceLocation) / DeltaTime;
		LastSourceLocation = CurrentLocation;
	}

	if (PingState == ESonarPingState::Computing)
	{
		ProcessPingBatch();
	}
	else if (bAutoFire && PingState == ESonarPingState::Idle && TimeSinceLastPing >= PingIntervalSeconds)
	{
		FirePing();
	}
}

void USonarArrayComponent::FirePing()
{
	if (!RayTracer || !SSP)
	{
		UE_LOG(LogSubmarineSonar, Warning, TEXT("Cannot fire ping: Sonar not fully initialized"));
		return;
	}

	if (PingState != ESonarPingState::Idle)
	{
		UE_LOG(LogSubmarineSonar, Verbose, TEXT("FirePing ignored - ping already in progress"));
		return;
	}

	StartPing();
}

void USonarArrayComponent::StartPing()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(SonarArray_StartPing);

	PingState = ESonarPingState::Computing;
	TimeSinceLastPing = 0.0f;
	LastPingTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	PingStartTime = FPlatformTime::Seconds();
	CurrentRayIndex = 0;
	CurrentAzimuthIndex = 0;
	LastPingTotalSteps = 0;
	PingProgress = 0.0f;

	TotalRaysToTrace = ComputeEstimatedTotalRays();
	PendingRays.Empty();
	PendingRays.Reserve(TotalRaysToTrace);

	const FVector OwnerLocation = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;

	if (RayTracer)
	{
		RayTracer->SetSourceLocation(OwnerLocation + ArrayOffset);
		RayTracer->SetSourceVelocity(LastSourceVelocity);
	}
	const FRotator OwnerRotation = GetOwner() ? GetOwner()->GetActorRotation() : FRotator::ZeroRotator;

	const float AzimuthBase = OwnerRotation.Yaw;
	if (HorizontalBeamwidthDeg >= 359.9f)
	{
		AzimuthStart = 0.0f;
		AzimuthEnd = 360.0f;
	}
	else
	{
		AzimuthStart = AzimuthBase - HorizontalBeamwidthDeg * 0.5f;
		AzimuthEnd = AzimuthBase + HorizontalBeamwidthDeg * 0.5f;
	}
	AzimuthStep = NumAzimuthAngles <= 1 ? 0.0f : (AzimuthEnd - AzimuthStart) / (NumAzimuthAngles - 1);
	CurrentAzimuth = AzimuthStart;

	const float LaunchDepth = FMath::Abs((OwnerLocation + ArrayOffset).Z);
	const float SOFARAxisDepth = SSP->GetSOFARAxisDepth();
	bWasNearSOFAR = FMath::Abs(LaunchDepth - SOFARAxisDepth) < 200.0f;

	const float EstimatedMs = EstimatePingDurationMs();
	OnPingStarted.Broadcast(EstimatedMs);

	UE_LOG(LogSubmarineSonar, Log,
		TEXT("Sonar ping started: %d elevation × %d azimuth = %d total rays, "
			 "estimated %.1f ms, depth %.1fm %s"),
		NumElevationRays, NumAzimuthAngles, TotalRaysToTrace, EstimatedMs,
		LaunchDepth, bWasNearSOFAR ? TEXT("[NEAR SOFAR AXIS]") : TEXT(""));

	ProcessPingBatch();
}

void USonarArrayComponent::ProcessPingBatch()
{
	if (!RayTracer || !SSP)
	{
		return;
	}

	TRACE_CPUPROFILER_EVENT_SCOPE(SonarArray_ProcessBatch);

	const FVector OwnerLocation = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	const FVector LaunchPos = OwnerLocation + ArrayOffset;

	const double BatchStartTime = FPlatformTime::Seconds();
	const double BudgetSeconds = FrameTimeBudgetMs / 1000.0;
	int32 RaysThisBatch = 0;

	const float ElevationStep = NumElevationRays <= 1 ? 0.0f :
		(MaxElevationAngleDeg - MinElevationAngleDeg) / (NumElevationRays - 1);

	while (CurrentAzimuthIndex < NumAzimuthAngles)
	{
		const float Azimuth = AzimuthStart + CurrentAzimuthIndex * AzimuthStep;

		while (CurrentRayIndex < NumElevationRays)
		{
			const float Elevation = MinElevationAngleDeg + CurrentRayIndex * ElevationStep;
			FAcousticRay Ray = RayTracer->TraceSingleRay(LaunchPos, Elevation, Azimuth);
			Ray.RayID = PendingRays.Num();
			PendingRays.Add(Ray);

			LastPingTotalSteps += Ray.TotalSteps;
			CurrentRayIndex++;
			RaysThisBatch++;

			const double Elapsed = FPlatformTime::Seconds() - BatchStartTime;
			if (Elapsed >= BudgetSeconds)
			{
				break;
			}
		}

		if (CurrentRayIndex >= NumElevationRays)
		{
			CurrentRayIndex = 0;
			CurrentAzimuthIndex++;
		}

		const double Elapsed = FPlatformTime::Seconds() - BatchStartTime;
		if (Elapsed >= BudgetSeconds)
		{
			break;
		}
	}

	const int32 TotalCompleted = PendingRays.Num();
	PingProgress = TotalRaysToTrace > 0 ? (float)TotalCompleted / TotalRaysToTrace : 1.0f;

	OnPingProgress.Broadcast(PingProgress, TotalCompleted);

	if (bEnableInProgressUpdates && RaysThisBatch > 0)
	{
		CurrentRays = PendingRays;
		OnSonarDataUpdated.Broadcast(CurrentRays);
	}

	if (CurrentAzimuthIndex >= NumAzimuthAngles)
	{
		CompletePing();
	}
}

void USonarArrayComponent::CompletePing()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(SonarArray_CompletePing);

	const double TotalSeconds = FPlatformTime::Seconds() - PingStartTime;
	LastPingDurationMs = (float)(TotalSeconds * 1000.0);

	CurrentRays = PendingRays;
	TotalRaysTraced += CurrentRays.Num();
	PingState = ESonarPingState::Completed;
	PingProgress = 1.0f;

	int32 SOFARTerminated = 0;
	int32 TLTerminated = 0;
	int32 RangeTerminated = 0;
	int32 TargetTerminated = 0;

	TSet<int32> UniqueTargetIDs;
	LastDetectedEchoes.Empty();
	NumClosingTargets = 0;
	NumOpeningTargets = 0;
	NumStationaryTargets = 0;

	for (const FAcousticRay& Ray : CurrentRays)
	{
		switch (Ray.TerminationReason)
		{
		case ERayTerminationReason::SOFARChannelCycleDetected: SOFARTerminated++; break;
		case ERayTerminationReason::TransmissionLossThreshold: TLTerminated++; break;
		case ERayTerminationReason::MaxRangeReached: RangeTerminated++; break;
		case ERayTerminationReason::TargetHit: TargetTerminated++; break;
		default: break;
		}

		if (Ray.bHasHit && !UniqueTargetIDs.Contains(Ray.HitEcho.TargetID))
		{
			UniqueTargetIDs.Add(Ray.HitEcho.TargetID);
			LastDetectedEchoes.Add(Ray.HitEcho);

			if (Ray.HitEcho.bIsClosing) NumClosingTargets++;
			else if (Ray.HitEcho.bIsOpening) NumOpeningTargets++;
			else NumStationaryTargets++;

			if (!PreviouslyDetectedTargetIDs.Contains(Ray.HitEcho.TargetID))
			{
				OnNewTargetDetected.Broadcast(Ray.HitEcho);
				UE_LOG(LogSubmarineSonar, Log,
					TEXT("New target detected! ID=%d, Range=%.1fkm, Doppler=%+.1fHz (%s), SNR=%.1fdB"),
					Ray.HitEcho.TargetID,
					Ray.HitEcho.OneWayRangeMeters / 1000.0f,
					Ray.HitEcho.DopplerShiftHz,
					*Ray.HitEcho.GetDopplerDescription(),
					Ray.HitEcho.SNRDB);
			}
		}
	}

	PreviouslyDetectedTargetIDs = UniqueTargetIDs;

	UE_LOG(LogSubmarineSonar, Log,
		TEXT("Sonar ping complete: %d rays in %.2f ms (avg %.2f μs/ray), ")
			 "%d total steps (avg %.0f steps/ray). "
			 "Terminations: %d range, %d TL, %d SOFAR, %d target. "
			 "Detections: %d unique targets (%d closing, %d opening, %d stationary)"),
		CurrentRays.Num(), LastPingDurationMs,
		CurrentRays.Num() > 0 ? LastPingDurationMs * 1000.0f / CurrentRays.Num() : 0.0f,
		LastPingTotalSteps,
		CurrentRays.Num() > 0 ? (float)LastPingTotalSteps / CurrentRays.Num() : 0.0f,
		RangeTerminated, TLTerminated, SOFARTerminated, TargetTerminated,
		LastDetectedEchoes.Num(), NumClosingTargets, NumOpeningTargets, NumStationaryTargets);

	OnSonarDataUpdated.Broadcast(CurrentRays);

	if (LastDetectedEchoes.Num() > 0)
	{
		OnTargetsDetected.Broadcast(LastDetectedEchoes);

		if (RadarHUD)
		{
			RadarHUD->UpdateRadarTracks(LastDetectedEchoes);
		}
	}

	OnPingComplete.Broadcast(LastPingDurationMs);

	PingState = ESonarPingState::Idle;
}

void USonarArrayComponent::ForcePingComplete()
{
	if (PingState == ESonarPingState::Computing)
	{
		CompletePing();
	}
}

TArray<FVector> USonarArrayComponent::GetRayPathPoints(int32 RayIndex) const
{
	TArray<FVector> Points;

	if (RayIndex < 0 || RayIndex >= CurrentRays.Num())
	{
		return Points;
	}

	const FAcousticRay& Ray = CurrentRays[RayIndex];
	Points.Reserve(Ray.PathPoints.Num());

	for (const FRayPoint& Pt : Ray.PathPoints)
	{
		Points.Add(Pt.Position);
	}

	return Points;
}

void USonarArrayComponent::RegisterTarget(USonarTargetComponent* Target)
{
	if (!Target || !RayTracer)
	{
		return;
	}

	RayTracer->RegisterTarget(Target);
}

void USonarArrayComponent::UnregisterTarget(USonarTargetComponent* Target)
{
	if (!Target || !RayTracer)
	{
		return;
	}

	RayTracer->UnregisterTarget(Target);
}

void USonarArrayComponent::ClearAllTargets()
{
	if (RayTracer)
	{
		RayTracer->ClearAllTargets();
	}

	LastDetectedEchoes.Empty();
	PreviouslyDetectedTargetIDs.Empty();
	NumClosingTargets = 0;
	NumOpeningTargets = 0;
	NumStationaryTargets = 0;

	if (RadarHUD)
	{
		RadarHUD->ClearAllTracks();
	}
}
