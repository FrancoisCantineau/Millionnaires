#include "ThrowableProp.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Noise/GameplayNoiseSubsystem.h"
#include "Sound/SoundBase.h"
#include "StealthComponent.h"
#include "StealthTags.h"
#include "Text/GameTextSettings.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "ThrowableProp"

namespace ThrowablePropPrivate
{
	/** A bounce slower than this is not heard (cm/s lost in the hit). */
	constexpr float QuietHit = 90.f;
	constexpr float FullHit = 600.f;
	/** It rattles, then nobody listens any more. */
	constexpr int32 MaxImpacts = 3;
	constexpr double MinSecondsBetweenImpacts = 0.15;
}

FText FThrowableKind::GetName() const
{
	return DisplayName.IsEmpty() ? GameText::Get(TEXT("Stealth.Throwable"), LOCTEXT("Throwable", "can")) : DisplayName;
}

AThrowableProp::AThrowableProp()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	// Lying around: the player's trace finds it, nobody trips over it.
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionObjectType(ECC_PhysicsBody);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Mesh->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Can(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Can.Succeeded())
	{
		Mesh->SetStaticMesh(Can.Object);
	}
}

void AThrowableProp::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyKind();
}

void AThrowableProp::BeginPlay()
{
	Super::BeginPlay();
	Mesh->OnComponentHit.AddUniqueDynamic(this, &AThrowableProp::HandleHit);
}

void AThrowableProp::SetKind(const FThrowableKind& NewKind)
{
	Kind = NewKind;
	ApplyKind();
}

void AThrowableProp::ApplyKind()
{
	if (UStaticMesh* Chosen = Kind.Mesh.LoadSynchronous())
	{
		Mesh->SetStaticMesh(Chosen);
	}
	Mesh->SetWorldScale3D(Kind.Scale);
}

AThrowableProp* AThrowableProp::SpawnThrown(UWorld& World, const FThrowableKind& InKind, const FTransform& Transform, const FVector& Velocity, APawn* Thrower)
{
	UClass* Class = InKind.Class.LoadSynchronous();
	if (!Class)
	{
		Class = StaticClass();
	}
	AThrowableProp* Prop = World.SpawnActorDeferred<AThrowableProp>(Class, Transform, nullptr, Thrower, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Prop)
	{
		return nullptr;
	}
	Prop->Kind = InKind;
	Prop->FinishSpawning(Transform);
	Prop->Fly(Velocity);
	return Prop;
}

void AThrowableProp::Fly(const FVector& Velocity)
{
	Impacts = 0;
	Mesh->SetNotifyRigidBodyCollision(true);
	Mesh->SetUseCCD(true);
	Mesh->SetSimulatePhysics(true);
	Mesh->SetPhysicsLinearVelocity(Velocity);
	Mesh->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 500.f);
}

void AThrowableProp::HandleHit(UPrimitiveComponent*, AActor*, UPrimitiveComponent*, FVector NormalImpulse, const FHitResult& Hit)
{
	const UWorld* World = GetWorld();
	if (!World || bBroken || Impacts >= ThrowablePropPrivate::MaxImpacts || !Mesh->IsSimulatingPhysics()
		|| World->GetTimeSeconds() - LastImpactTime < ThrowablePropPrivate::MinSecondsBetweenImpacts)
	{
		return;
	}
	const float SpeedLost = static_cast<float>(NormalImpulse.Size()) / FMath::Max(0.01f, Mesh->GetMass());
	if (Impacts > 0 && SpeedLost < ThrowablePropPrivate::QuietHit)
	{
		return;
	}
	LastImpactTime = World->GetTimeSeconds();

	// The first one always counts, even caught by something soft.
	const float Strength = Impacts == 0 ? 1.f : FMath::Clamp(SpeedLost / ThrowablePropPrivate::FullHit, 0.2f, 0.7f);
	++Impacts;
	const float Loudness = Kind.Loudness * Strength;
	const FVector Where = GetActorLocation();
	// Its own noise, not the thrower's: whoever listens looks here.
	UGameplayNoiseSubsystem::Report(this, Where, Loudness, this, 0.f, TEXT("Thrown"));
	if (USoundBase* Sound = Kind.ImpactSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Where, Strength);
	}
	else if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEventWithDetails(StealthTags::Event_Impact, this, FGameplayTagContainer(), Loudness, Kind.bBreaks ? FName(TEXT("Glass")) : FName(TEXT("Metal")), GetInstigator());
	}

	if (Kind.bBreaks)
	{
		bBroken = true;
		Mesh->SetVisibility(false);
		SetActorEnableCollision(false);
		SetLifeSpan(0.2f); // not from inside its own physics callback
	}
}

void AThrowableProp::Interact_Implementation(AActor* Interactor)
{
	UStealthComponent* Stealth = UStealthComponent::Find(Interactor);
	if (!Stealth || bBroken)
	{
		return;
	}
	FThrowableKind Taken = Kind;
	Taken.Class = GetClass();
	if (Stealth->Carry(Taken))
	{
		Destroy();
	}
}

FText AThrowableProp::GetInteractionDisplayName_Implementation() const
{
	if (bBroken)
	{
		return FText::GetEmpty();
	}
	return FText::Format(GameText::Get(TEXT("Stealth.PickUp"), LOCTEXT("PickUp", "Take: {0}")), Kind.GetName());
}

#undef LOCTEXT_NAMESPACE
