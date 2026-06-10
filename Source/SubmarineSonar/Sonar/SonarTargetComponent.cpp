#include "Sonar/SonarTargetComponent.h"
#include "SubmarineSonar.h"
#include "GameFramework/Actor.h"

int32 USonarTargetComponent::NextTargetID = 1;

USonarTargetComponent::USonarTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	TargetSignature.TargetType = ESonarTargetType::Submarine;
	TargetSignature.TargetStrengthDB = 15.0f;
	TargetSignature.LengthMeters = 110.0f;
	TargetSignature.WidthMeters = 10.0f;
	TargetSignature.HeightMeters = 12.0f;
	TargetSignature.bIsAnimate = true;
	TargetSignature.bIsSilentRunning = false;
	TargetSignature.DisplayColor = FLinearColor(1.0f, 0.8f, 0.2f);

	VelocitySmoothingTime = 0.5f;
	CurrentVelocity = FVector::ZeroVector;
	PreviousPosition = FVector::ZeroVector;
	CurrentSpeedKnots = 0.0f;
}

void USonarTargetComponent::BeginPlay()
{
	Super::BeginPlay();

	TargetID = NextTargetID++;
	PreviousPosition = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	VelocityHistory.Reserve(10);
}

void USonarTargetComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!GetOwner())
	{
		return;
	}

	const FVector CurrentPosition = GetOwner()->GetActorLocation();

	if (DeltaTime > KINDA_SMALL_NUMBER)
	{
		const FVector RawVelocity = (CurrentPosition - PreviousPosition) / DeltaTime;
		VelocityHistory.Add(RawVelocity);

		const int32 MaxHistory = FMath::Max(1, FMath::CeilToInt(VelocitySmoothingTime / FMath::Max(DeltaTime, 0.001f)));
		while (VelocityHistory.Num() > MaxHistory)
		{
			VelocityHistory.RemoveAt(0);
		}

		FVector SmoothedVelocity = FVector::ZeroVector;
		for (const FVector& V : VelocityHistory)
		{
			SmoothedVelocity += V;
		}
		if (VelocityHistory.Num() > 0)
		{
			SmoothedVelocity /= VelocityHistory.Num();
		}

		CurrentVelocity = SmoothedVelocity;
		CurrentSpeedKnots = CurrentVelocity.Size() * 1.943844f;
	}

	PreviousPosition = CurrentPosition;
}

FVector USonarTargetComponent::GetRelativeVelocity(const FVector& ObserverLocation,
	const FVector& ObserverVelocity) const
{
	return CurrentVelocity - ObserverVelocity;
}

float USonarTargetComponent::GetRadialSpeed(const FVector& FromLocation) const
{
	if (!GetOwner())
	{
		return 0.0f;
	}

	const FVector TargetLocation = GetOwner()->GetActorLocation();
	FVector ToTarget = TargetLocation - FromLocation;

	if (ToTarget.IsNearlyZero())
	{
		return 0.0f;
	}

	ToTarget.Normalize();
	return FVector::DotProduct(CurrentVelocity, ToTarget);
}

float USonarTargetComponent::GetTargetStrengthAtAspect(const FVector& IncidentDirection) const
{
	if (!GetOwner() || TargetSignature.bIsSilentRunning)
	{
		return -50.0f;
	}

	const FVector Forward = GetOwner()->GetActorForwardVector();
	const FVector IncidentNorm = -IncidentDirection.GetSafeNormal();

	const float DotProduct = FVector::DotProduct(Forward, IncidentNorm);
	const float AspectAngle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(DotProduct, -1.0f, 1.0f)));

	const float BowAspect = 10.0f;
	const float BeamAspect = 25.0f;
	const float SternAspect = 15.0f;

	float AspectFactor;
	if (AspectAngle < 30.0f)
	{
		AspectFactor = FMath::Lerp(BeamAspect, BowAspect, (30.0f - AspectAngle) / 30.0f);
	}
	else if (AspectAngle > 150.0f)
	{
		AspectFactor = FMath::Lerp(BeamAspect, SternAspect, (AspectAngle - 150.0f) / 30.0f);
	}
	else
	{
		AspectFactor = BeamAspect;
	}

	return FMath::Clamp(TargetSignature.TargetStrengthDB + (AspectFactor - 15.0f), -40.0f, 40.0f);
}

float USonarTargetComponent::GetCollisionRadius() const
{
	return FMath::Max3(TargetSignature.LengthMeters, TargetSignature.WidthMeters, TargetSignature.HeightMeters) * 0.6f;
}

FBoxSphereBounds USonarTargetComponent::GetWorldBounds() const
{
	if (!GetOwner())
	{
		return FBoxSphereBounds();
	}

	const FVector Origin = GetOwner()->GetActorLocation();
	const FVector Extent(TargetSignature.LengthMeters * 0.5f,
		TargetSignature.WidthMeters * 0.5f,
		TargetSignature.HeightMeters * 0.5f);

	const FBox Box(Origin - Extent, Origin + Extent);
	return FBoxSphereBounds(Box);
}

bool USonarTargetComponent::GetRayIntersection(const FVector& RayOrigin,
	const FVector& RayDirection, float RayMaxRange,
	float& OutHitDistance, FVector& OutHitPoint, FVector& OutHitNormal) const
{
	if (!GetOwner() || RayDirection.IsNearlyZero())
	{
		return false;
	}

	const FVector TargetLoc = GetOwner()->GetActorLocation();
	const FVector ToTarget = TargetLoc - RayOrigin;
	const float DistanceAlongRay = FVector::DotProduct(ToTarget, RayDirection);

	if (DistanceAlongRay < 0.0f || DistanceAlongRay > RayMaxRange)
	{
		return false;
	}

	const FVector ClosestPointOnRay = RayOrigin + RayDirection * DistanceAlongRay;
	const float PerpDistance = FVector::Dist(ClosestPointOnRay, TargetLoc);
	const float Radius = GetCollisionRadius();

	if (PerpDistance > Radius)
	{
		return false;
	}

	const float ChordHalfLength = FMath::Sqrt(FMath::Max(0.0f, Radius * Radius - PerpDistance * PerpDistance));
	OutHitDistance = DistanceAlongRay - ChordHalfLength;

	if (OutHitDistance < 0.0f)
	{
		return false;
	}

	OutHitPoint = RayOrigin + RayDirection * OutHitDistance;
	OutHitNormal = (OutHitPoint - TargetLoc).GetSafeNormal();

	return true;
}
