#include "Niagara/NiagaraSonarVisualizer.h"
#include "SubmarineSonar.h"
#include "Niagara/NiagaraDataInterfaceSonarRays.h"
#include "Sonar/SonarArrayComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ANiagaraSonarVisualizer::ANiagaraSonarVisualizer()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	RayParticles = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RayParticles"));
	RayParticles->SetupAttachment(SceneRoot);
	RayParticles->bAutoActivate = true;

	EnvelopeMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("EnvelopeMesh"));
	EnvelopeMesh->SetupAttachment(SceneRoot);

	ParticleSizeMultiplier = 1.0f;
	bShowRayParticles = true;
	bShowEnvelopeMesh = true;
	MeshOpacity = 0.4f;
	MeshSubdivisionLevel = 2;
}

void ANiagaraSonarVisualizer::BeginPlay()
{
	Super::BeginPlay();

	if (RayParticles && RayParticleSystem)
	{
		RayParticles->SetAsset(RayParticleSystem);
		RayParticles->Activate(true);
	}

	RayDataInterface = NewObject<UNiagaraDataInterfaceSonarRays>(this);
	UpdateNiagaraParameters();
}

void ANiagaraSonarVisualizer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (RayDataInterface)
	{
		RayDataInterface->UpdateRayDataFromSource();
	}
}

void ANiagaraSonarVisualizer::BindToSonarArray(USonarArrayComponent* InSonarArray)
{
	if (BoundSonarArray)
	{
		BoundSonarArray->OnSonarDataUpdated.RemoveDynamic(this, &ANiagaraSonarVisualizer::HandleSonarDataUpdated);
	}

	BoundSonarArray = InSonarArray;

	if (BoundSonarArray)
	{
		BoundSonarArray->OnSonarDataUpdated.AddDynamic(this, &ANiagaraSonarVisualizer::HandleSonarDataUpdated);

		if (RayDataInterface)
		{
			RayDataInterface->SonarArraySource = BoundSonarArray;
		}
	}
}

void ANiagaraSonarVisualizer::HandleSonarDataUpdated(const TArray<FAcousticRay>& Rays)
{
	UpdateVisualization(Rays);
}

void ANiagaraSonarVisualizer::UpdateVisualization(const TArray<FAcousticRay>& Rays)
{
	CurrentRays = Rays;

	if (RayDataInterface)
	{
		RayDataInterface->SetRayData(Rays);
	}

	if (bShowEnvelopeMesh)
	{
		RebuildEnvelopeMesh();
	}

	if (RayParticles)
	{
		RayParticles->SetVisibility(bShowRayParticles);
		if (bShowRayParticles)
		{
			RayParticles->Reinitialize();
		}
	}
}

void ANiagaraSonarVisualizer::RebuildEnvelopeMesh()
{
	if (!EnvelopeMesh || !RayDataInterface)
	{
		return;
	}

	TArray<FVector> Vertices;
	TArray<int32> Indices;
	TArray<FLinearColor> Colors;

	RayDataInterface->GetEnvelopeTriangles(Vertices, Indices, Colors);

	if (Vertices.Num() == 0 || Indices.Num() == 0)
	{
		EnvelopeMesh->ClearAllMeshSections();
		return;
	}

	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FProcMeshTangent> Tangents;

	Normals.Init(FVector(0, 0, 1), Vertices.Num());
	UVs.Init(FVector2D(0, 0), Vertices.Num());
	Tangents.Init(FProcMeshTangent(1, 0, 0), Vertices.Num());

	EnvelopeMesh->ClearAllMeshSections();
	EnvelopeMesh->CreateMeshSection_LinearColor(0, Vertices, Indices, Normals, UVs, Colors, Tangents, false);

	if (EnvelopeMaterial)
	{
		UMaterialInstanceDynamic* DynMat = UMaterialInstanceDynamic::Create(EnvelopeMaterial, this);
		DynMat->SetScalarParameterValue(TEXT("Opacity"), MeshOpacity);
		EnvelopeMesh->SetMaterial(0, DynMat);
	}

	EnvelopeMesh->SetVisibility(bShowEnvelopeMesh);
}

void ANiagaraSonarVisualizer::UpdateNiagaraParameters()
{
	if (!RayParticles)
	{
		return;
	}

	RayParticles->SetFloatParameter(TEXT("ParticleSize"), ParticleSizeMultiplier);
}
