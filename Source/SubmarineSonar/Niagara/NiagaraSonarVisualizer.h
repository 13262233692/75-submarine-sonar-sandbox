#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Sonar/SonarRayTracing.h"
#include "NiagaraSonarVisualizer.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class UProceduralMeshComponent;
class USonarArrayComponent;
class UNiagaraDataInterfaceSonarRays;

UCLASS()
class SUBMARINESONAR_API ANiagaraSonarVisualizer : public AActor
{
	GENERATED_BODY()

public:
	ANiagaraSonarVisualizer();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Sonar|Visualization")
	void BindToSonarArray(USonarArrayComponent* InSonarArray);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Visualization")
	void UpdateVisualization(const TArray<FAcousticRay>& Rays);

	UFUNCTION(BlueprintCallable, Category = "Sonar|Visualization")
	void RebuildEnvelopeMesh();

	UFUNCTION(BlueprintCallable, Category = "Sonar|Visualization")
	void SetMeshOpacity(float Opacity) { MeshOpacity = FMath::Clamp(Opacity, 0.0f, 1.0f); }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Visualization")
	void ToggleRayParticles(bool bShow) { bShowRayParticles = bShow; }

	UFUNCTION(BlueprintCallable, Category = "Sonar|Visualization")
	void ToggleEnvelopeMesh(bool bShow) { bShowEnvelopeMesh = bShow; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Visualization")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Visualization")
	TObjectPtr<UNiagaraComponent> RayParticles = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sonar|Visualization")
	TObjectPtr<UProceduralMeshComponent> EnvelopeMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Visualization")
	TObjectPtr<UNiagaraSystem> RayParticleSystem = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Visualization")
	TObjectPtr<UMaterialInterface> EnvelopeMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Visualization")
	float ParticleSizeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Visualization")
	bool bShowRayParticles = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Visualization")
	bool bShowEnvelopeMesh = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Visualization")
	float MeshOpacity = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sonar|Visualization")
	int32 MeshSubdivisionLevel = 2;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleSonarDataUpdated(const TArray<FAcousticRay>& Rays);

	void UpdateNiagaraParameters();

	UPROPERTY()
	TObjectPtr<USonarArrayComponent> BoundSonarArray = nullptr;

	UPROPERTY()
	TObjectPtr<UNiagaraDataInterfaceSonarRays> RayDataInterface = nullptr;

	UPROPERTY()
	TArray<FAcousticRay> CurrentRays;
};
