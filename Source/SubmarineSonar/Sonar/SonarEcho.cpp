#include "Sonar/SonarEcho.h"
#include "SubmarineSonar.h"
#include "Sonar/SonarTargetComponent.h"

FString FSonarEcho::ToString() const
{
	return FString::Printf(
		TEXT("Echo #%d: Target %d, Range %.1fm, Doppler %+.1fHz (%.1f knots), TS %.1fdB, SNR %.1fdB"),
		EchoID, TargetID, RoundTripRangeMeters * 0.5f, DopplerShiftHz, RadialSpeedKnots,
		TargetStrengthDB, SNRDB);
}

FString FSonarEcho::GetDopplerDescription() const
{
	if (bIsStationary)
	{
		return TEXT("Stationary");
	}
	if (bIsClosing)
	{
		return FString::Printf(TEXT("Closing at %.1f knots"), FMath::Abs(RadialSpeedKnots));
	}
	if (bIsOpening)
	{
		return FString::Printf(TEXT("Opening at %.1f knots"), FMath::Abs(RadialSpeedKnots));
	}
	return TEXT("Unknown motion");
}

USonarEchoProcessor::USonarEchoProcessor()
{
	SourceFrequencyHz = 1500.0f;
	MinDopplerThresholdHz = 0.5f;
	SpeedOfSound = 1500.0f;
	MinDetectableSNRDB = 6.0f;
}

float USonarEchoProcessor::ThorpAbsorption(float FrequencykHz, float RangeKm, float WaterTempC)
{
	const float F2 = FrequencykHz * FrequencykHz;

	const float AlphaLow = 0.11f * F2 / (1.0f + F2)
		+ 44.0f * F2 / (4100.0f + F2)
		+ 2.75e-4f * F2
		+ 0.003f;

	const float TempFactor = 1.0f + 0.01f * (WaterTempC - 4.0f);

	return AlphaLow * TempFactor * RangeKm;
}

float USonarEchoProcessor::ComputeReturnLoss(float OneWayRange, float TargetStrength,
	float FrequencyHz, float WaterTempC)
{
	const float RangeKm = OneWayRange / 1000.0f;
	const float FrequencykHz = FrequencyHz / 1000.0f;

	const float SpreadingLoss = 2.0f * 20.0f * FMath::LogX(10.0f, OneWayRange);
	const float AbsorptionLoss = 2.0f * ThorpAbsorption(FrequencykHz, RangeKm, WaterTempC);
	const float TS = TargetStrength;

	const float TotalLoss = SpreadingLoss + AbsorptionLoss - TS;

	return TotalLoss;
}

float USonarEchoProcessor::ComputeDopplerShift(float SourceFrequency, float RadialSpeed, float SoundSpeed)
{
	if (FMath::IsNearlyZero(SoundSpeed))
	{
		return 0.0f;
	}

	const float Numerator = SoundSpeed + RadialSpeed;
	const float Denominator = SoundSpeed - RadialSpeed;

	if (FMath::IsNearlyZero(Denominator))
	{
		return 0.0f;
	}

	const double Ratio = static_cast<double>(Numerator) / static_cast<double>(Denominator);
	const double ReceivedFreq = static_cast<double>(SourceFrequency) * Ratio;
	const double Shift = ReceivedFreq - static_cast<double>(SourceFrequency);

	return static_cast<float>(Shift);
}

FLinearColor USonarEchoProcessor::GetDopplerColor(float DopplerShift, float MaxShift)
{
	const float AbsShift = FMath::Abs(DopplerShift);
	const float Normalized = FMath::Clamp(AbsShift / FMath::Max(MaxShift, 0.01f), 0.0f, 1.0f);
	const float Intensity = FMath::Sqrt(Normalized);

	if (DopplerShift > 0.5f)
	{
		return FLinearColor(1.0f, 0.2f + 0.8f * Intensity, 0.2f, 1.0f);
	}
	else if (DopplerShift < -0.5f)
	{
		return FLinearColor(0.2f + 0.8f * Intensity, 0.5f, 1.0f, 1.0f);
	}
	else
	{
		return FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
	}
}

FSonarEcho USonarEchoProcessor::ProcessEcho(const FVector& SourceLocation,
	const FVector& SourceVelocity, const FVector& HitLocation, const FVector& HitNormal,
	const FAcousticRay& Ray, USonarTargetComponent* Target, float AmbientNoiseDB)
{
	FSonarEcho Echo;

	Echo.SourceRayID = Ray.RayID;
	Echo.HitLocation = HitLocation;
	Echo.TransmitFrequencyHz = SourceFrequencyHz;

	const FVector ToHit = HitLocation - SourceLocation;
	Echo.OneWayRangeMeters = ToHit.Size();
	Echo.RoundTripRangeMeters = Echo.OneWayRangeMeters * 2.0f;

	Echo.RoundTripTimeSeconds = Echo.RoundTripRangeMeters / SpeedOfSound;

	if (ToHit.Size() > KINDA_SMALL_NUMBER)
	{
		const FVector DirNorm = ToHit.GetSafeNormal();
		Echo.BearingDeg = FMath::RadiansToDegrees(FMath::Atan2(DirNorm.Y, DirNorm.X));
		Echo.ElevationDeg = FMath::RadiansToDegrees(FMath::Asin(DirNorm.Z));
	}

	if (Target)
	{
		Echo.TargetID = Target->GetTargetID();
		Echo.TargetType = Target->GetTargetSignature().TargetType;
		Echo.TargetVelocity = Target->GetTargetVelocity();

		const FVector ToTargetNorm = ToHit.GetSafeNormal();
		const float TargetRadialSpeed = FVector::DotProduct(Echo.TargetVelocity, ToTargetNorm);
		const float SourceRadialSpeed = FVector::DotProduct(SourceVelocity, ToTargetNorm);
		Echo.RadialSpeedMPS = TargetRadialSpeed - SourceRadialSpeed;
		Echo.RadialSpeedKnots = Echo.RadialSpeedMPS * 1.943844f;

		Echo.DopplerShiftHz = ComputeDopplerShift(SourceFrequencyHz, Echo.RadialSpeedMPS, SpeedOfSound);
		Echo.ReceivedFrequencyHz = SourceFrequencyHz + Echo.DopplerShiftHz;

		const FVector IncidentDir = -Ray.PathPoints.Last().Position - HitLocation;
		Echo.TargetStrengthDB = Target->GetTargetStrengthAtAspect(IncidentDir);

		if (Target->GetTargetSignature().bIsSilentRunning)
		{
			Echo.TargetStrengthDB -= 10.0f;
		}
	}

	Echo.ReturnLossDB = ComputeReturnLoss(Echo.OneWayRangeMeters, Echo.TargetStrengthDB,
		SourceFrequencyHz, 10.0f);

	const float SourceLevelDB = 220.0f;
	const float ReceivedLevelDB = SourceLevelDB - Echo.ReturnLossDB;
	Echo.SNRDB = ReceivedLevelDB - AmbientNoiseDB;

	Echo.SignalAmplitude = FMath::Pow(10.0f, -Echo.ReturnLossDB * 0.05f);

	Echo.DopplerColor = GetDopplerColor(Echo.DopplerShiftHz, 50.0f);

	Echo.bIsClosing = Echo.DopplerShiftHz > MinDopplerThresholdHz;
	Echo.bIsOpening = Echo.DopplerShiftHz < -MinDopplerThresholdHz;
	Echo.bIsStationary = !Echo.bIsClosing && !Echo.bIsOpening;

	Echo.TimeSinceDetected = 0.0f;

	switch (Echo.TargetType)
	{
	case ESonarTargetType::Submarine:
		Echo.Classification = EEchoClassification::Hostile;
		break;
	case ESonarTargetType::SurfaceShip:
		Echo.Classification = EEchoClassification::Neutral;
		break;
	case ESonarTargetType::Torpedo:
		Echo.Classification = EEchoClassification::Hostile;
		break;
	case ESonarTargetType::Mine:
		Echo.Classification = EEchoClassification::Hostile;
		break;
	case ESonarTargetType::Decoy:
		Echo.Classification = EEchoClassification::Decoy;
		break;
	case ESonarTargetType::Biologic:
		Echo.Classification = EEchoClassification::Biologic;
		break;
	default:
		Echo.Classification = EEchoClassification::Unknown;
		break;
	}

	return Echo;
}
