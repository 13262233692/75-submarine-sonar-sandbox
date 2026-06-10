#include "Submarine/SubmarinePawn.h"
#include "SubmarineSonar.h"
#include "Sonar/SonarArrayComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "Ocean/OceanManager.h"

ASubmarinePawn::ASubmarinePawn()
{
	PrimaryActorTick.bCanEverTick = true;

	HullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HullMesh"));
	RootComponent = HullMesh;
	HullMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	BowSonarArray = CreateDefaultSubobject<USonarArrayComponent>(TEXT("BowSonarArray"));
	BowSonarArray->ArrayOffset = FVector(5.0f, 0.0f, 0.0f);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 50.0f;
	SpringArm->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

	MaxOperatingDepth = 600.0f;
	MaxSpeedKnots = 35.0f;
	DepthRateMetersPerSecond = 3.0f;
	TurnRateDegPerSecond = 5.0f;
	CurrentDepth = 100.0f;
	DesiredDepth = 100.0f;
	CurrentSpeedKnots = 5.0f;
	DesiredSpeedKnots = 5.0f;
	CurrentHeadingDeg = 0.0f;
	DesiredHeadingDeg = 0.0f;

	bUseControllerRotationYaw = false;
}

void ASubmarinePawn::BeginPlay()
{
	Super::BeginPlay();

	UOceanManager* OceanMgr = UOceanManager::Get(this);
	if (OceanMgr && OceanMgr->GetSoundSpeedProfile())
	{
		BowSonarArray->InitializeSonar(OceanMgr->GetSoundSpeedProfile());
	}

	const FVector CurrentLocation = GetActorLocation();
	SetActorLocation(FVector(CurrentLocation.X, CurrentLocation.Y, -CurrentDepth));
}

void ASubmarinePawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float DepthError = DesiredDepth - CurrentDepth;
	if (FMath::Abs(DepthError) > 0.01f)
	{
		const float MaxDepthChange = DepthRateMetersPerSecond * DeltaSeconds;
		const float DepthChange = FMath::Clamp(DepthError, -MaxDepthChange, MaxDepthChange);
		CurrentDepth = FMath::Clamp(CurrentDepth + DepthChange, 0.0f, MaxOperatingDepth);
	}

	const float HeadingError = DesiredHeadingDeg - CurrentHeadingDeg;
	if (FMath::Abs(HeadingError) > 0.01f)
	{
		const float MaxHeadingChange = TurnRateDegPerSecond * DeltaSeconds;
		const float HeadingChange = FMath::Clamp(HeadingError, -MaxHeadingChange, MaxHeadingChange);
		CurrentHeadingDeg = FRotator::ClampAxis(CurrentHeadingDeg + HeadingChange);
	}

	const float SpeedError = DesiredSpeedKnots - CurrentSpeedKnots;
	if (FMath::Abs(SpeedError) > 0.01f)
	{
		const float MaxSpeedChange = 2.0f * DeltaSeconds;
		const float SpeedChange = FMath::Clamp(SpeedError, -MaxSpeedChange, MaxSpeedChange);
		CurrentSpeedKnots = FMath::Clamp(CurrentSpeedKnots + SpeedChange, 0.0f, MaxSpeedKnots);
	}

	const float MoveSpeedMPS = KnotsToMetersPerSecond(CurrentSpeedKnots);
	const FVector ForwardDir = FRotator(0.0f, CurrentHeadingDeg, 0.0f).RotateVector(FVector::ForwardVector);
	const FVector NewLocation = GetActorLocation() + ForwardDir * MoveSpeedMPS * DeltaSeconds;
	SetActorLocation(FVector(NewLocation.X, NewLocation.Y, -CurrentDepth));
	SetActorRotation(FRotator(0.0f, CurrentHeadingDeg, 0.0f));
}

void ASubmarinePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ASubmarinePawn::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("TurnRight"), this, &ASubmarinePawn::TurnRight);
	PlayerInputComponent->BindAxis(TEXT("Dive"), this, &ASubmarinePawn::Dive);
	PlayerInputComponent->BindAxis(TEXT("AdjustSpeed"), this, &ASubmarinePawn::AdjustSpeed);
	PlayerInputComponent->BindAction(TEXT("FireSonar"), IE_Pressed, this, &ASubmarinePawn::FireSonarPing);
}

void ASubmarinePawn::MoveForward(float Value)
{
	DesiredSpeedKnots = FMath::Clamp(Value * MaxSpeedKnots, 0.0f, MaxSpeedKnots);
}

void ASubmarinePawn::TurnRight(float Value)
{
	DesiredHeadingDeg = FRotator::ClampAxis(DesiredHeadingDeg + Value * TurnRateDegPerSecond * GetWorld()->GetDeltaSeconds());
}

void ASubmarinePawn::Dive(float Value)
{
	DesiredDepth = FMath::Clamp(DesiredDepth + Value * DepthRateMetersPerSecond * GetWorld()->GetDeltaSeconds(),
		0.0f, MaxOperatingDepth);
}

void ASubmarinePawn::AdjustSpeed(float Value)
{
	DesiredSpeedKnots = FMath::Clamp(DesiredSpeedKnots + Value * 5.0f * GetWorld()->GetDeltaSeconds(),
		0.0f, MaxSpeedKnots);
}

void ASubmarinePawn::SetCurrentDepth(float NewDepth)
{
	CurrentDepth = FMath::Clamp(NewDepth, 0.0f, MaxOperatingDepth);
	DesiredDepth = CurrentDepth;
}

void ASubmarinePawn::SetSpeed(float NewSpeedKnots)
{
	CurrentSpeedKnots = FMath::Clamp(NewSpeedKnots, 0.0f, MaxSpeedKnots);
	DesiredSpeedKnots = CurrentSpeedKnots;
}

void ASubmarinePawn::FireSonarPing()
{
	if (BowSonarArray)
	{
		BowSonarArray->FirePing();
	}
}

float ASubmarinePawn::KnotsToMetersPerSecond(float Knots)
{
	return Knots * 0.514444f;
}
