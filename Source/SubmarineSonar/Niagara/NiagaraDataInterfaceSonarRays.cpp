#include "Niagara/NiagaraDataInterfaceSonarRays.h"
#include "SubmarineSonar.h"
#include "Sonar/SonarArrayComponent.h"
#include "NiagaraTypes.h"

#define LOCTEXT_NAMESPACE "NiagaraDataInterfaceSonarRays"

UNiagaraDataInterfaceSonarRays::UNiagaraDataInterfaceSonarRays(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	MaxPointsPerRay = 200;
	IntensityMultiplier = 1.0f;
	MaxVisualizationLossDB = 80.0f;
}

float UNiagaraDataInterfaceSonarRays::ComputeIntensityFromLoss(float TransmissionLoss) const
{
	const float NormalizedLoss = FMath::Clamp(TransmissionLoss / MaxVisualizationLossDB, 0.0f, 1.0f);
	const float Intensity = FMath::Pow(1.0f - NormalizedLoss, 2.0f) * IntensityMultiplier;
	return FMath::Max(0.0f, Intensity);
}

void UNiagaraDataInterfaceSonarRays::UpdateRayDataFromSource()
{
	if (SonarArraySource)
	{
		SetRayData(SonarArraySource->GetCurrentRays());
	}
}

void UNiagaraDataInterfaceSonarRays::SetRayData(const TArray<FAcousticRay>& Rays)
{
	CachedRays = Rays;
	CachedFlattenedData.Empty();

	int32 TotalPoints = 0;
	for (const FAcousticRay& Ray : Rays)
	{
		TotalPoints += FMath::Min(Ray.PathPoints.Num(), MaxPointsPerRay);
	}

	CachedFlattenedData.Reserve(TotalPoints);

	for (int32 RayIdx = 0; RayIdx < Rays.Num(); RayIdx++)
	{
		const FAcousticRay& Ray = Rays[RayIdx];
		const int32 NumPoints = FMath::Min(Ray.PathPoints.Num(), MaxPointsPerRay);

		for (int32 PtIdx = 0; PtIdx < NumPoints; PtIdx++)
		{
			const FRayPoint& Pt = Ray.PathPoints[PtIdx];
			FNiagaraSonarRayData Data;
			Data.Position = Pt.Position;
			Data.TransmissionLoss = Pt.TransmissionLoss;
			Data.TravelTime = Pt.TravelTime;
			Data.Intensity = ComputeIntensityFromLoss(Pt.TransmissionLoss);
			Data.RayIndex = RayIdx;
			Data.PointIndex = static_cast<float>(PtIdx);
			CachedFlattenedData.Add(Data);
		}
	}
}

int32 UNiagaraDataInterfaceSonarRays::GetTotalPointCount() const
{
	return CachedFlattenedData.Num();
}

TArray<FNiagaraSonarRayData> UNiagaraDataInterfaceSonarRays::GetFlattenedRayData() const
{
	return CachedFlattenedData;
}

void UNiagaraDataInterfaceSonarRays::GetEnvelopeTriangles(TArray<FVector>& OutVertices, TArray<int32>& OutIndices,
	TArray<FLinearColor>& OutColors) const
{
	OutVertices.Empty();
	OutIndices.Empty();
	OutColors.Empty();

	if (CachedRays.Num() < 2)
	{
		return;
	}

	int32 MinPoints = INT32_MAX;
	for (const FAcousticRay& Ray : CachedRays)
	{
		MinPoints = FMath::Min(MinPoints, Ray.PathPoints.Num());
		MinPoints = FMath::Min(MinPoints, MaxPointsPerRay);
	}

	if (MinPoints < 2)
	{
		return;
	}

	const int32 NumRays = CachedRays.Num();
	OutVertices.Reserve(NumRays * MinPoints);
	OutColors.Reserve(NumRays * MinPoints);
	OutIndices.Reserve((NumRays - 1) * (MinPoints - 1) * 6);

	for (int32 RayIdx = 0; RayIdx < NumRays; RayIdx++)
	{
		const FAcousticRay& Ray = CachedRays[RayIdx];
		for (int32 PtIdx = 0; PtIdx < MinPoints; PtIdx++)
		{
			const FRayPoint& Pt = Ray.PathPoints[PtIdx];
			OutVertices.Add(Pt.Position);

			const float Intensity = ComputeIntensityFromLoss(Pt.TransmissionLoss);
			const float Hue = FMath::Lerp(240.0f, 0.0f, Intensity);
			OutColors.Add(FLinearColor::MakeFromHSV8(static_cast<uint8>(Hue), 255, static_cast<uint8>(Intensity * 255)));
		}
	}

	for (int32 RayIdx = 0; RayIdx < NumRays - 1; RayIdx++)
	{
		for (int32 PtIdx = 0; PtIdx < MinPoints - 1; PtIdx++)
		{
			const int32 I0 = RayIdx * MinPoints + PtIdx;
			const int32 I1 = I0 + 1;
			const int32 I2 = (RayIdx + 1) * MinPoints + PtIdx;
			const int32 I3 = I2 + 1;

			OutIndices.Add(I0);
			OutIndices.Add(I2);
			OutIndices.Add(I1);

			OutIndices.Add(I1);
			OutIndices.Add(I2);
			OutIndices.Add(I3);
		}
	}
}

bool UNiagaraDataInterfaceSonarRays::Equals(const UNiagaraDataInterface* Other) const
{
	const UNiagaraDataInterfaceSonarRays* OtherTyped = Cast<const UNiagaraDataInterfaceSonarRays>(Other);
	if (!OtherTyped)
	{
		return false;
	}

	return SonarArraySource == OtherTyped->SonarArraySource
		&& MaxPointsPerRay == OtherTyped->MaxPointsPerRay
		&& IntensityMultiplier == OtherTyped->IntensityMultiplier
		&& MaxVisualizationLossDB == OtherTyped->MaxVisualizationLossDB;
}

void UNiagaraDataInterfaceSonarRays::GetFunctions(TArray<FNiagaraFunctionSignature>& OutFunctions)
{
	{
		FNiagaraFunctionSignature Sig;
		Sig.Name = TEXT("GetTotalPointCount");
		Sig.bMemberFunction = true;
		Sig.bRequiresContext = false;
		Sig.Inputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("Dummy")));
		Sig.Outputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("Count")));
		Sig.SetDescription(LOCTEXT("GetTotalPointCount", "Get total number of sonar ray sample points available"));
		OutFunctions.Add(Sig);
	}
	{
		FNiagaraFunctionSignature Sig;
		Sig.Name = TEXT("GetPointPosition");
		Sig.bMemberFunction = true;
		Sig.bRequiresContext = false;
		Sig.Inputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("Index")));
		Sig.Outputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetVec3Def(), TEXT("Position")));
		Sig.SetDescription(LOCTEXT("GetPointPosition", "Get world position of a sonar ray sample point by index"));
		OutFunctions.Add(Sig);
	}
	{
		FNiagaraFunctionSignature Sig;
		Sig.Name = TEXT("GetPointIntensity");
		Sig.bMemberFunction = true;
		Sig.bRequiresContext = false;
		Sig.Inputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("Index")));
		Sig.Outputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), TEXT("Intensity")));
		Sig.SetDescription(LOCTEXT("GetPointIntensity", "Get normalized intensity of a sonar ray sample point"));
		OutFunctions.Add(Sig);
	}
	{
		FNiagaraFunctionSignature Sig;
		Sig.Name = TEXT("GetPointData");
		Sig.bMemberFunction = true;
		Sig.bRequiresContext = false;
		Sig.Inputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("Index")));
		Sig.Outputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetVec3Def(), TEXT("Position")));
		Sig.Outputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), TEXT("Intensity")));
		Sig.Outputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), TEXT("TravelTime")));
		Sig.Outputs.Add(FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("RayIndex")));
		Sig.SetDescription(LOCTEXT("GetPointData", "Get all data for a sonar ray sample point"));
		OutFunctions.Add(Sig);
	}
}

#if WITH_EDITORONLY_DATA

void UNiagaraDataInterfaceSonarRays::GetCommonHLSL(FString& OutHLSL)
{
	OutHLSL += TEXT("// Sonar Rays Data Interface\n");
	OutHLSL += TEXT("struct SonarRayData\n{\n");
	OutHLSL += TEXT("\tfloat3 Position;\n");
	OutHLSL += TEXT("\tfloat Intensity;\n");
	OutHLSL += TEXT("\tfloat TravelTime;\n");
	OutHLSL += TEXT("\tint RayIndex;\n");
	OutHLSL += TEXT("};\n\n");
}

bool UNiagaraDataInterfaceSonarRays::GetFunctionHLSL(const FNiagaraDataInterfaceGPUParamInfo& ParamInfo,
	const FNiagaraDataInterfaceGeneratedFunction& FunctionInfo,
	int32 FunctionInstanceIndex, FString& OutHLSL)
{
	if (FunctionInfo.DefinitionName == TEXT("GetTotalPointCount"))
	{
		OutHLSL += TEXT("int GetTotalPointCount(int Dummy) { return SonarRays_Count; }\n");
		return true;
	}
	if (FunctionInfo.DefinitionName == TEXT("GetPointPosition"))
	{
		OutHLSL += TEXT("float3 GetPointPosition(int Index) { return SonarRays_Positions[clamp(Index, 0, SonarRays_Count-1)]; }\n");
		return true;
	}
	if (FunctionInfo.DefinitionName == TEXT("GetPointIntensity"))
	{
		OutHLSL += TEXT("float GetPointIntensity(int Index) { return SonarRays_Intensities[clamp(Index, 0, SonarRays_Count-1)]; }\n");
		return true;
	}
	if (FunctionInfo.DefinitionName == TEXT("GetPointData"))
	{
		OutHLSL += TEXT("void GetPointData(int Index, out float3 Pos, out float Intensity, out float Time, out int RayIdx)\n");
		OutHLSL += TEXT("{\n");
		OutHLSL += TEXT("\tint ClampedIdx = clamp(Index, 0, SonarRays_Count-1);\n");
		OutHLSL += TEXT("\tPos = SonarRays_Positions[ClampedIdx];\n");
		OutHLSL += TEXT("\tIntensity = SonarRays_Intensities[ClampedIdx];\n");
		OutHLSL += TEXT("\tTime = SonarRays_Times[ClampedIdx];\n");
		OutHLSL += TEXT("\tRayIdx = SonarRays_RayIndices[ClampedIdx];\n");
		OutHLSL += TEXT("}\n");
		return true;
	}
	return false;
}

#endif

#undef LOCTEXT_NAMESPACE
