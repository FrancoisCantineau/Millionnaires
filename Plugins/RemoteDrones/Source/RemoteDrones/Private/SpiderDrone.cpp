#include "SpiderDrone.h"

#include "RemoteAbilities.h"
#include "RemoteOperableComponent.h"
#include "SpiderLegsComponent.h"
#include "SurfaceCrawlerMovementComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Noise/GameplayNoiseSubsystem.h"
#include "UObject/ConstructorHelpers.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "RemoteDrones"

namespace RemoteDronesSetup
{
	static void MakeLamp(USpotLightComponent* Light, float Intensity, float OuterCone, float Radius)
	{
		Light->SetMobility(EComponentMobility::Movable);
		Light->Intensity = Intensity;
		Light->IntensityUnits = ELightUnits::Candelas;
		Light->InnerConeAngle = OuterCone * 0.55f;
		Light->OuterConeAngle = OuterCone;
		Light->AttenuationRadius = Radius;
		Light->SetVisibility(false); // switched by the Lamp ability
		Light->ComponentTags.Add(TEXT("RemoteLamp"));
		Light->SetCastShadows(true);
	}
}

// ---------------------------------------------------------------------------------------------
// Spider drone
// ---------------------------------------------------------------------------------------------

ASpiderDrone::ASpiderDrone()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(12.0f);
	Collision->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	Collision->SetCanEverAffectNavigation(false);
	SetRootComponent(Collision);

	// Flat, 20 x 15 cm body.
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(Collision);
	BodyMesh->SetRelativeScale3D(FVector(0.2f, 0.15f, 0.08f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(SphereMesh.Object);
	}

	Legs = CreateDefaultSubobject<USpiderLegsComponent>(TEXT("Legs"));
	Legs->SetupAttachment(Collision);

	FeedCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FeedCamera"));
	FeedCamera->SetupAttachment(Collision);
	FeedCamera->SetRelativeLocation(FVector(10.0f, 0.0f, 5.0f));
	FeedCamera->FieldOfView = 100.0f;
	FeedCamera->ComponentTags.Add(TEXT("RemoteFeed"));
	FeedCamera->bAutoActivate = false; // only the feed capture uses it, never a player view

	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(FeedCamera);
	RemoteDronesSetup::MakeLamp(Lamp, 400.0f, 32.0f, 1400.0f);

	Movement = CreateDefaultSubobject<USurfaceCrawlerMovementComponent>(TEXT("Movement"));
	Movement->SetUpdatedComponent(Collision);
	Movement->bCanClimb = true;
	Movement->MaxSpeed = 200.0f;

	Operable = CreateDefaultSubobject<URemoteOperableComponent>(TEXT("Operable"));
	Operable->DisplayName = GameText::Get(TEXT("RemoteDrones.Spider"), LOCTEXT("SpiderDrone.Name", "Spider drone"));
	Operable->BatterySeconds = 300.0f;
	Operable->RadioRange = 3500.0f;
	Operable->MaxIntegrity = 30.0f;
	Operable->SteerRate = 120.0f;
	Operable->Abilities.Add(CreateDefaultSubobject<URemoteAbility_Use>(TEXT("AbilityUse")));
	Operable->Abilities.Add(CreateDefaultSubobject<URemoteAbility_Grab>(TEXT("AbilityGrab")));
	Operable->Abilities.Add(CreateDefaultSubobject<URemoteAbility_Lamp>(TEXT("AbilityLamp")));
	Operable->Abilities.Add(CreateDefaultSubobject<URemoteAbility_Scan>(TEXT("AbilityScan")));
	Operable->Abilities.Add(CreateDefaultSubobject<URemoteAbility_Lure>(TEXT("AbilityLure")));
	Operable->Abilities.Add(CreateDefaultSubobject<URemoteAbility_Hop>(TEXT("AbilityHop")));
}

void ASpiderDrone::BeginPlay()
{
	Super::BeginPlay();
	if (Legs)
	{
		Legs->OnFootDown.AddDynamic(this, &ASpiderDrone::HandleFootDown);
	}
}

UPawnMovementComponent* ASpiderDrone::GetMovementComponent() const
{
	return Movement;
}

bool ASpiderDrone::RemoteMove_Implementation(FVector2D Input, bool bSteer, float DeltaTime)
{
	if (!Movement)
	{
		return false;
	}
	if (bSteer)
	{
		// Watched for real: left/right turns the drone, forward/back drives it.
		Movement->TurnHeading(Input.X * (Operable ? Operable->SteerRate : 120.0f) * DeltaTime);
		AddMovementInput(Movement->GetHeading(), Input.Y);
	}
	else
	{
		AddMovementInput(Movement->GetHeading() * Input.Y + Movement->GetHeadingRight() * Input.X, 1.0f);
	}
	return true;
}

bool ASpiderDrone::RemoteLook_Implementation(FVector2D DegreesInput)
{
	if (!Movement || !FeedCamera)
	{
		return false;
	}
	Movement->TurnHeading(DegreesInput.X);
	CameraPitch = FMath::Clamp(CameraPitch + DegreesInput.Y, CameraPitchRange.X, CameraPitchRange.Y);
	FeedCamera->SetRelativeRotation(FRotator(CameraPitch, 0.0f, 0.0f));
	return true;
}

void ASpiderDrone::RemoteJump_Implementation()
{
	if (Movement)
	{
		Movement->Hop();
	}
}

void ASpiderDrone::RemotePowerChanged_Implementation(bool bPowered, bool bDestroyed)
{
	if (Legs)
	{
		Legs->SetLegsFrozen(!bPowered && (bDestroyed || (Operable && Operable->GetBattery() <= 0.0f)));
	}
	// No power, no grip: a dead drone falls off the wall or the ceiling.
	if (!bPowered && Movement && (bDestroyed || (Operable && Operable->GetBattery() <= 0.0f)))
	{
		Movement->Hop(0.0f, 0.0f);
	}
}

void ASpiderDrone::HandleFootDown(FVector FootLocation)
{
	const UWorld* World = GetWorld();
	if (!World || !Movement || Movement->Velocity.SizeSquared() < 25.0f)
	{
		return;
	}
	// Several feet touch down together: one tick sound for them.
	if (World->GetTimeSeconds() - LastStepSound < 0.08)
	{
		return;
	}
	LastStepSound = World->GetTimeSeconds();
	if (FootstepSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FootstepSound, FootLocation, 0.4f);
	}
	if (StepNoiseLoudness > 0.0f)
	{
		UGameplayNoiseSubsystem::Report(this, FootLocation, StepNoiseLoudness, this, StepNoiseRange, TEXT("DroneStep"));
	}
}

// ---------------------------------------------------------------------------------------------
// Cart
// ---------------------------------------------------------------------------------------------

ARemoteCart::ARemoteCart()
{
	PrimaryActorTick.bCanEverTick = true;
	// Nobody is put back here by a save: it will be elsewhere (see UPersistentActorComponent::MovingFloorTag).
	Tags.Add(TEXT("MovingFloor"));
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(16.0f);
	Collision->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	Collision->SetCanEverAffectNavigation(false);
	SetRootComponent(Collision);

	// 50 x 32 x 16 cm body.
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(Collision);
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
	BodyMesh->SetRelativeScale3D(FVector(0.5f, 0.32f, 0.16f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CubeMesh.Object);
	}

	const FVector WheelSpots[] = { FVector(17.0f, -18.0f, -9.0f), FVector(17.0f, 18.0f, -9.0f), FVector(-17.0f, -18.0f, -9.0f), FVector(-17.0f, 18.0f, -9.0f) };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), Index));
		Wheel->SetupAttachment(Collision);
		Wheel->SetRelativeLocation(WheelSpots[Index]);
		Wheel->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f)); // cylinder axis along Y
		Wheel->SetRelativeScale3D(FVector(0.14f, 0.14f, 0.05f));
		Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (CylinderMesh.Succeeded())
		{
			Wheel->SetStaticMesh(CylinderMesh.Object);
		}
		Wheels.Add(Wheel);
	}

	FeedCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FeedCamera"));
	FeedCamera->SetupAttachment(Collision);
	FeedCamera->SetRelativeLocation(FVector(24.0f, 0.0f, 10.0f));
	FeedCamera->FieldOfView = 95.0f;
	FeedCamera->ComponentTags.Add(TEXT("RemoteFeed"));
	FeedCamera->bAutoActivate = false;

	Headlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Headlight"));
	Headlight->SetupAttachment(Collision);
	Headlight->SetRelativeLocation(FVector(26.0f, 0.0f, 6.0f));
	RemoteDronesSetup::MakeLamp(Headlight, 600.0f, 38.0f, 1800.0f);

	Movement = CreateDefaultSubobject<USurfaceCrawlerMovementComponent>(TEXT("Movement"));
	Movement->SetUpdatedComponent(Collision);
	Movement->bCanClimb = false;
	Movement->MaxSpeed = 420.0f;
	Movement->Acceleration = 900.0f;
	Movement->BrakingDeceleration = 1200.0f;

	Operable = CreateDefaultSubobject<URemoteOperableComponent>(TEXT("Operable"));
	Operable->DisplayName = GameText::Get(TEXT("RemoteDrones.Cart"), LOCTEXT("Cart.Name", "Remote cart"));
	Operable->bHasCamera = false;
	Operable->bSteerInDirectView = true;
	Operable->BatterySeconds = 480.0f;
	Operable->RadioRange = 2500.0f;
	Operable->MaxIntegrity = 60.0f;
	Operable->SteerRate = 100.0f;
	Operable->Abilities.Add(CreateDefaultSubobject<URemoteAbility_Lamp>(TEXT("AbilityHeadlight")));
	URemoteAbility_Lure* Horn = CreateDefaultSubobject<URemoteAbility_Lure>(TEXT("AbilityHorn"));
	Horn->DisplayName = GameText::Get(TEXT("RemoteDrones.Horn"), LOCTEXT("Cart.Horn", "Horn"));
	Horn->Loudness = 1.5f;
	Operable->Abilities.Add(Horn);
}

UPawnMovementComponent* ARemoteCart::GetMovementComponent() const
{
	return Movement;
}

bool ARemoteCart::RemoteMove_Implementation(FVector2D Input, bool bSteer, float DeltaTime)
{
	if (!Movement)
	{
		return false;
	}
	// A cart always steers; reversing turns the other way, like a car.
	const float Direction = Input.Y < -0.1f ? -1.0f : 1.0f;
	Movement->TurnHeading(Input.X * Direction * (Operable ? Operable->SteerRate : 100.0f) * DeltaTime);
	AddMovementInput(Movement->GetHeading(), Input.Y);
	return true;
}

bool ARemoteCart::RemoteLook_Implementation(FVector2D DegreesInput)
{
	if (!Movement)
	{
		return false;
	}
	Movement->TurnHeading(DegreesInput.X);
	return true;
}

void ARemoteCart::RemoteJump_Implementation()
{
}

void ARemoteCart::RemotePowerChanged_Implementation(bool bPowered, bool bDestroyed)
{
}

void ARemoteCart::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Movement || WheelRadius <= 0.0f)
	{
		return;
	}
	const float Speed = FVector::DotProduct(Movement->Velocity, Movement->GetHeading());
	WheelAngle = FMath::Fmod(WheelAngle + FMath::RadiansToDegrees(Speed * DeltaSeconds / WheelRadius), 360.0f);
	for (UStaticMeshComponent* Wheel : Wheels)
	{
		if (Wheel)
		{
			Wheel->SetRelativeRotation(FRotator(-WheelAngle, 0.0f, 90.0f));
		}
	}
}

#undef LOCTEXT_NAMESPACE
