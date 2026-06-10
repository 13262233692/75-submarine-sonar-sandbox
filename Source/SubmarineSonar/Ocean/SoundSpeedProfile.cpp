#include "Ocean/SoundSpeedProfile.h"
#include "SubmarineSonar.h"

USoundSpeedProfile::USoundSpeedProfile()
{
	InitializeDefaultLayers();
}

void USoundSpeedProfile::InitializeWithPreset(int32 PresetIndex)
{
	OceanLayers.Empty();

	switch (PresetIndex)
	{
	case 0:
	{
		FOceanLayerParams SurfaceLayer;
		SurfaceLayer.LayerStartDepth = 0.0f;
		SurfaceLayer.LayerEndDepth = 50.0f;
		SurfaceLayer.TemperatureCelsius = 25.0f;
		SurfaceLayer.SalinityPSU = 35.0f;
		SurfaceLayer.TemperatureGradient = -0.05f;
		SurfaceLayer.SalinityGradient = 0.005f;
		OceanLayers.Add(SurfaceLayer);

		FOceanLayerParams Thermocline;
		Thermocline.LayerStartDepth = 50.0f;
		Thermocline.LayerEndDepth = 1000.0f;
		Thermocline.TemperatureCelsius = 22.5f;
		Thermocline.SalinityPSU = 35.25f;
		Thermocline.TemperatureGradient = -0.018f;
		Thermocline.SalinityGradient = 0.0005f;
		OceanLayers.Add(Thermocline);

		FOceanLayerParams DeepLayer;
		DeepLayer.LayerStartDepth = 1000.0f;
		DeepLayer.LayerEndDepth = 5000.0f;
		DeepLayer.TemperatureCelsius = 4.5f;
		DeepLayer.SalinityPSU = 34.7f;
		DeepLayer.TemperatureGradient = 0.0002f;
		DeepLayer.SalinityGradient = 0.00005f;
		OceanLayers.Add(DeepLayer);
		break;
	}
	case 1:
	{
		FOceanLayerParams ArcticSurface;
		ArcticSurface.LayerStartDepth = 0.0f;
		ArcticSurface.LayerEndDepth = 100.0f;
		ArcticSurface.TemperatureCelsius = -1.5f;
		ArcticSurface.SalinityPSU = 32.0f;
		ArcticSurface.TemperatureGradient = 0.01f;
		ArcticSurface.SalinityGradient = 0.03f;
		OceanLayers.Add(ArcticSurface);

		FOceanLayerParams ArcticHalocline;
		ArcticHalocline.LayerStartDepth = 100.0f;
		ArcticHalocline.LayerEndDepth = 800.0f;
		ArcticHalocline.TemperatureCelsius = -0.5f;
		ArcticHalocline.SalinityPSU = 34.7f;
		ArcticHalocline.TemperatureGradient = 0.001f;
		ArcticHalocline.SalinityGradient = 0.0004f;
		OceanLayers.Add(ArcticHalocline);

		FOceanLayerParams ArcticDeep;
		ArcticDeep.LayerStartDepth = 800.0f;
		ArcticDeep.LayerEndDepth = 5000.0f;
		ArcticDeep.TemperatureCelsius = 0.2f;
		ArcticDeep.SalinityPSU = 34.95f;
		ArcticDeep.TemperatureGradient = 0.00008f;
		ArcticDeep.SalinityGradient = 0.00002f;
		OceanLayers.Add(ArcticDeep);
		break;
	}
	default:
		InitializeDefaultLayers();
		break;
	}

	bProfileDirty = true;
}

void USoundSpeedProfile::SetOceanLayers(const TArray<FOceanLayerParams>& InLayers)
{
	OceanLayers = InLayers;
	bProfileDirty = true;
}

float USoundSpeedProfile::MackenzieSoundSpeed(float Temperature, float Salinity, float Depth) const
{
	const float T = Temperature;
	const float S = Salinity;
	const float D = Depth / 1000.0f;

	const float C = 1448.96f
		+ 4.591f * T
		- 5.304e-2f * T * T
		+ 2.374e-4f * T * T * T
		+ 1.340f * (S - 35.0f)
		+ 1.630e-2f * D
		+ 1.675e-7f * D * D
		- 1.025e-2f * T * (S - 35.0f)
		- 7.139e-13f * T * D * D * D;

	return C;
}

float USoundSpeedProfile::LinearInterpolateInLayer(float Depth, const FOceanLayerParams& Layer, float StartTemp, float StartSal) const
{
	const float DepthInLayer = Depth - Layer.LayerStartDepth;
	const float LayerThickness = Layer.LayerEndDepth - Layer.LayerStartDepth;
	const float NormalizedDepth = LayerThickness > 0.0f ? DepthInLayer / LayerThickness : 0.0f;

	const float Temp = StartTemp + Layer.TemperatureGradient * DepthInLayer;
	const float Sal = StartSal + Layer.SalinityGradient * DepthInLayer;

	return MackenzieSoundSpeed(Temp + GlobalTemperatureOffset, Sal + GlobalSalinityOffset, Depth);
}

float USoundSpeedProfile::GetSoundSpeedAtDepth(float DepthMeters) const
{
	if (OceanLayers.Num() == 0)
	{
		return MackenzieSoundSpeed(15.0f + GlobalTemperatureOffset, 35.0f + GlobalSalinityOffset, DepthMeters);
	}

	DepthMeters = FMath::Clamp(DepthMeters, 0.0f, MaxOceanDepth);

	float CumulativeTemp = 0.0f;
	float CumulativeSal = 0.0f;

	for (int32 i = 0; i < OceanLayers.Num(); i++)
	{
		const FOceanLayerParams& Layer = OceanLayers[i];

		if (i == 0)
		{
			CumulativeTemp = Layer.TemperatureCelsius;
			CumulativeSal = Layer.SalinityPSU;
		}
		else
		{
			const FOceanLayerParams& PrevLayer = OceanLayers[i - 1];
			const float PrevThickness = PrevLayer.LayerEndDepth - PrevLayer.LayerStartDepth;
			CumulativeTemp = PrevLayer.TemperatureCelsius + PrevLayer.TemperatureGradient * PrevThickness;
			CumulativeSal = PrevLayer.SalinityPSU + PrevLayer.SalinityGradient * PrevThickness;
		}

		if (DepthMeters >= Layer.LayerStartDepth && DepthMeters <= Layer.LayerEndDepth)
		{
			return LinearInterpolateInLayer(DepthMeters, Layer, CumulativeTemp, CumulativeSal);
		}
	}

	const FOceanLayerParams& LastLayer = OceanLayers.Last();
	const float LastThickness = LastLayer.LayerEndDepth - LastLayer.LayerStartDepth;
	const float FinalTemp = LastLayer.TemperatureCelsius + LastLayer.TemperatureGradient * LastThickness;
	const float FinalSal = LastLayer.SalinityPSU + LastLayer.SalinityGradient * LastThickness;
	return MackenzieSoundSpeed(FinalTemp + GlobalTemperatureOffset, FinalSal + GlobalSalinityOffset, DepthMeters);
}

float USoundSpeedProfile::GetSoundSpeedGradientAtDepth(float DepthMeters) const
{
	const float Delta = 0.5f;
	const float C1 = GetSoundSpeedAtDepth(DepthMeters - Delta);
	const float C2 = GetSoundSpeedAtDepth(DepthMeters + Delta);
	return (C2 - C1) / (2.0f * Delta);
}

FSSPSamplePoint USoundSpeedProfile::GetFullSampleAtDepth(float DepthMeters) const
{
	FSSPSamplePoint Sample;
	Sample.Depth = DepthMeters;
	Sample.SoundSpeed = GetSoundSpeedAtDepth(DepthMeters);
	Sample.SoundSpeedGradient = GetSoundSpeedGradientAtDepth(DepthMeters);

	DepthMeters = FMath::Clamp(DepthMeters, 0.0f, MaxOceanDepth);

	float CumulativeTemp = 15.0f;
	float CumulativeSal = 35.0f;

	for (int32 i = 0; i < OceanLayers.Num(); i++)
	{
		const FOceanLayerParams& Layer = OceanLayers[i];

		if (i == 0)
		{
			CumulativeTemp = Layer.TemperatureCelsius;
			CumulativeSal = Layer.SalinityPSU;
		}
		else
		{
			const FOceanLayerParams& PrevLayer = OceanLayers[i - 1];
			const float PrevThickness = PrevLayer.LayerEndDepth - PrevLayer.LayerStartDepth;
			CumulativeTemp = PrevLayer.TemperatureCelsius + PrevLayer.TemperatureGradient * PrevThickness;
			CumulativeSal = PrevLayer.SalinityPSU + PrevLayer.SalinityGradient * PrevThickness;
		}

		if (DepthMeters >= Layer.LayerStartDepth && DepthMeters <= Layer.LayerEndDepth)
		{
			const float DepthInLayer = DepthMeters - Layer.LayerStartDepth;
			Sample.Temperature = CumulativeTemp + Layer.TemperatureGradient * DepthInLayer + GlobalTemperatureOffset;
			Sample.Salinity = CumulativeSal + Layer.SalinityGradient * DepthInLayer + GlobalSalinityOffset;
			return Sample;
		}
	}

	const FOceanLayerParams& LastLayer = OceanLayers.Last();
	const float LastThickness = LastLayer.LayerEndDepth - LastLayer.LayerStartDepth;
	Sample.Temperature = LastLayer.TemperatureCelsius + LastLayer.TemperatureGradient * LastThickness + GlobalTemperatureOffset;
	Sample.Salinity = LastLayer.SalinityPSU + LastLayer.SalinityGradient * LastThickness + GlobalSalinityOffset;
	return Sample;
}

void USoundSpeedProfile::RebuildCachedProfile() const
{
	CachedProfile.Empty();

	const int32 NumSamples = FMath::CeilToInt(MaxOceanDepth / SAMPLE_RESOLUTION) + 1;
	CachedProfile.Reserve(NumSamples);

	float MinSpeed = FLT_MAX;
	float MinSpeedDepth = 1000.0f;

	for (float Depth = 0.0f; Depth <= MaxOceanDepth; Depth += SAMPLE_RESOLUTION)
	{
		FSSPSamplePoint Sample = GetFullSampleAtDepth(Depth);
		CachedProfile.Add(Sample);

		if (Sample.SoundSpeed < MinSpeed)
		{
			MinSpeed = Sample.SoundSpeed;
			MinSpeedDepth = Depth;
		}
	}

	CachedSOFARAxisDepth = MinSpeedDepth;
	CachedSOFARSpeed = MinSpeed;
	bProfileDirty = false;
}

float USoundSpeedProfile::GetSOFARAxisDepth() const
{
	if (bProfileDirty)
	{
		RebuildCachedProfile();
	}
	return CachedSOFARAxisDepth;
}

float USoundSpeedProfile::GetSoundSpeedAtSOFARAxis() const
{
	if (bProfileDirty)
	{
		RebuildCachedProfile();
	}
	return CachedSOFARSpeed;
}

TArray<FSSPSamplePoint> USoundSpeedProfile::GenerateProfileSamples(float MinDepth, float MaxDepth, float StepMeters) const
{
	TArray<FSSPSamplePoint> Samples;

	if (StepMeters <= 0.0f)
	{
		return Samples;
	}

	MinDepth = FMath::Max(0.0f, MinDepth);
	MaxDepth = FMath::Min(MaxOceanDepth, MaxDepth);

	const int32 NumSamples = FMath::CeilToInt((MaxDepth - MinDepth) / StepMeters) + 1;
	Samples.Reserve(NumSamples);

	for (float Depth = MinDepth; Depth <= MaxDepth; Depth += StepMeters)
	{
		Samples.Add(GetFullSampleAtDepth(Depth));
	}

	return Samples;
}

void USoundSpeedProfile::InitializeDefaultLayers()
{
	InitializeWithPreset(0);
}
