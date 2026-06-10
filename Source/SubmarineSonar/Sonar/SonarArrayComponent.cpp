#include "Sonar/SonarArrayComponent.h"
#include "SubmarineSonar.h"
#include "GameFramework/Actor.h"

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
	LastPingTime = 0.0f;
	TotalRaysTraced = 0;
	bIsPinging = false;
	TimeSinceLastPing = 0.0f;
}

void USonarArrayComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!RayTracer)
	{
		RayTracer = NewObject<USonarRayTracing>(this);
		if (SSP)
		{
			RayTracer->Initialize(SSP, TracingConfig);
		}
	}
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

void USonarArrayComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TimeSinceLastPing += DeltaTime;

	if (bAutoFire && !bIsPinging && TimeSinceLastPing >= PingIntervalSeconds)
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

	bIsPinging = true;
	TimeSinceLastPing = 0.0f;
	LastPingTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	ExecutePing();

	bIsPinging = false;
	OnSonarDataUpdated.Broadcast(CurrentRays);
}

void USonarArrayComponent::ExecutePing()
{
	CurrentRays.Empty();

	const FVector OwnerLocation = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	const FVector LaunchPos = OwnerLocation + ArrayOffset;
	const FRotator OwnerRotation = GetOwner() ? GetOwner()->GetActorRotation() : FRotator::ZeroRotator;

	float AzimuthBase = OwnerRotation.Yaw;
	float AzimuthStart, AzimuthEnd;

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

	const float AzimuthStep = NumAzimuthAngles <= 1 ? 0.0f : (AzimuthEnd - AzimuthStart) / (NumAzimuthAngles - 1);
	const float ElevationStep = NumElevationRays <= 1 ? 0.0f : (MaxElevationAngleDeg - MinElevationAngleDeg) / (NumElevationRays - 1);

	int32 RayCounter = 0;
	const int32 EstimatedTotal = NumAzimuthAngles * NumElevationRays;
	CurrentRays.Reserve(EstimatedTotal);

	for (int32 AzIdx = 0; AzIdx < NumAzimuthAngles; AzIdx++)
	{
		const float Azimuth = AzimuthStart + AzIdx * AzimuthStep;

		for (int32 ElIdx = 0; ElIdx < NumElevationRays; ElIdx++)
		{
			const float Elevation = MinElevationAngleDeg + ElIdx * ElevationStep;
			FAcousticRay Ray = RayTracer->TraceSingleRay(LaunchPos, Elevation, Azimuth);
			Ray.RayID = RayCounter++;
			CurrentRays.Add(Ray);
		}
	}

	TotalRaysTraced += CurrentRays.Num();
	UE_LOG(LogSubmarineSonar, Log, TEXT("Sonar ping fired: %d rays traced, max range: %.1f km"),
		CurrentRays.Num(), TracingConfig.MaxRangeKilometers);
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
