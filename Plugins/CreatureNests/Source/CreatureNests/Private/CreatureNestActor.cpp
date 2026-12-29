#include "CreatureNestActor.h"

#include "CreatureNestDamageType.h"
#include "CreatureNestSite.h"
#include "CreatureNestSubsystem.h"
#include "CreatureNestsLog.h"
#include "CreatureNestsSettings.h"
#include "CreatureNestsTags.h"

#include "Beat/GameplayBeatSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ACreatureNestActor::ACreatureNestActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(SceneRoot);
	// Blocks shots and traces. Object type WorldStatic (profile BlockAll): weapon traces of
	// WeaponSystem query Pawn and WorldStatic objects only.
	Body->SetCollisionProfileName(TEXT("BlockAll"));
	Body->SetGenerateOverlapEvents(true); // melee hit boxes find it by overlap
	Body->SetCanEverAffectNavigation(false);
}

void ACreatureNestActor::BeginPlay()
{
	Super::BeginPlay();
	if (UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(this))
	{
		Nests->RegisterNestActor(this);
	}
	const float Interval = GetDefault<UCreatureNestsSettings>()->ActorThinkInterval;
	// Spread the thinking of many nests over the interval.
	GetWorldTimerManager().SetTimer(ThinkTimer, FTimerDelegate::CreateUObject(this, &ACreatureNestActor::Think), Interval, true, FMath::FRandRange(0.f, Interval));
}

void ACreatureNestActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	if (UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(this))
	{
		Nests->UnregisterNestActor(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ACreatureNestActor::InitNest(ACreatureNestSite* InSite, const FCreatureNestState& Nest)
{
	Site = InSite;
	NestId = Nest.Id;
	Definition = Nest.Definition;
	bKnown = Nest.bKnown;
	if (Definition && !Definition->Mesh.IsNull() && Body)
	{
		if (UStaticMesh* Mesh = Definition->Mesh.LoadSynchronous())
		{
			Body->SetStaticMesh(Mesh);
		}
	}
	// A nest found mature lets its first creature out soon, not at once.
	const UWorld* World = GetWorld();
	const double Time = World ? World->GetTimeSeconds() : 0.0;
	NextSpawnTime = Time + (Definition ? Definition->SpawnIntervalSeconds * 0.5f : 30.f);
	NextDefenderTime = Time;
	CurrentScale = -1.f;
	ApplyState(Nest);
}

float ACreatureNestActor::TargetScale() const
{
	return Definition ? FMath::Lerp(Definition->ScaleSeed, Definition->ScaleMature, FMath::Clamp(Growth, 0.f, 1.f)) : 1.f;
}

void ACreatureNestActor::ApplyState(const FCreatureNestState& Nest)
{
	if (bDying || Nest.Id != NestId)
	{
		return;
	}
	const bool bChanged = Nest.Stage != Stage || !FMath::IsNearlyEqual(Nest.Health01, Health01, 0.005f)
		|| FMath::Abs(Nest.Growth - Growth) > 0.01f || CurrentScale < 0.f;
	const bool bNewlyKnown = Nest.bKnown && !bKnown;
	Stage = Nest.Stage;
	Growth = Nest.Growth;
	Health01 = Nest.Health01;
	bKnown = Nest.bKnown;

	if (CurrentScale < 0.f)
	{
		CurrentScale = TargetScale();
		Body->SetRelativeScale3D(FVector(CurrentScale));
	}
	else if (!FMath::IsNearlyEqual(CurrentScale, TargetScale(), 0.001f))
	{
		SetActorTickEnabled(true); // blend in Tick
	}
	if (bChanged)
	{
		OnNestUpdated(Stage, Growth, Health01);
	}
	if (bNewlyKnown)
	{
		OnNestDiscovered();
	}
}

void ACreatureNestActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Target = TargetScale();
	const float Speed = ScaleBlendSeconds > 0.f ? FMath::Max(FMath::Abs(Target - CurrentScale), 0.05f) / ScaleBlendSeconds : 1000.f;
	CurrentScale = FMath::FInterpConstantTo(CurrentScale, Target, DeltaSeconds, Speed);
	Body->SetRelativeScale3D(FVector(CurrentScale));
	if (FMath::IsNearlyEqual(CurrentScale, Target, 0.001f))
	{
		SetActorTickEnabled(false);
	}
}

void ACreatureNestActor::ApplyNestDamage(float Amount, FGameplayTag DamageKind, AActor* DamageInstigator)
{
	if (bDying || Amount <= 0.f)
	{
		return;
	}
	if (UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(this))
	{
		Nests->DamageNest(NestId, Amount, DamageKind, DamageInstigator, GetActorLocation());
	}
}

float ACreatureNestActor::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Taken = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (bDying || DamageAmount <= 0.f)
	{
		return Taken;
	}
	FGameplayTag Kind = DamageEvent.IsOfType(FRadialDamageEvent::ClassID) ? CreatureNestsTags::Damage_Explosion : CreatureNestsTags::Damage_Impact;
	if (const UCreatureNestDamageType* NestType = Cast<UCreatureNestDamageType>(DamageEvent.DamageTypeClass ? DamageEvent.DamageTypeClass->GetDefaultObject() : nullptr))
	{
		if (NestType->NestDamageKind.IsValid())
		{
			Kind = NestType->NestDamageKind;
		}
	}
	AActor* Source = EventInstigator && EventInstigator->GetPawn() ? static_cast<AActor*>(EventInstigator->GetPawn()) : DamageCauser;
	ApplyNestDamage(DamageAmount, Kind, Source);
	return DamageAmount;
}

void ACreatureNestActor::NotifyHurt(const FCreatureNestHit& Hit)
{
	if (bDying)
	{
		return;
	}
	OnNestHurt(Hit.Damage, Hit.DamageKind, Hit.Location);

	// Defenders: the nest answers being hurt.
	if (!Hit.bKilled && Definition && Definition->DefendersWhenHurt > 0 && Stage >= Definition->SpawnFromStage)
	{
		const UWorld* World = GetWorld();
		const double Time = World ? World->GetTimeSeconds() : 0.0;
		if (Time >= NextDefenderTime)
		{
			NextDefenderTime = Time + Definition->DefenderCooldownSeconds;
			for (int32 Index = 0; Index < Definition->DefendersWhenHurt; ++Index)
			{
				if (!SpawnCreature(true))
				{
					break;
				}
			}
		}
	}
}

void ACreatureNestActor::NotifyKilled(FGameplayTag DamageKind)
{
	if (bDying)
	{
		return;
	}
	bDying = true;
	Health01 = 0.f;
	Stage = ECreatureNestStage::Destroyed;
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	SetActorEnableCollision(false);
	if (bHideBodyOnDeath && Body)
	{
		Body->SetHiddenInGame(true);
	}
	if (Definition && !Definition->RemainsClass.IsNull())
	{
		if (UClass* RemainsClass = Definition->RemainsClass.LoadSynchronous())
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			GetWorld()->SpawnActor<AActor>(RemainsClass, GetActorTransform(), Params);
		}
	}
	OnNestDestroyed(DamageKind);
	SetLifeSpan(FMath::Max(DeathLingerSeconds, 0.01f));
}

int32 ACreatureNestActor::GetAliveCreatureCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<APawn>& Creature : Creatures)
	{
		Count += Creature.IsValid() ? 1 : 0;
	}
	return Count;
}

FVector ACreatureNestActor::GetSensePoint() const
{
	return GetActorLocation() + FVector(0.f, 0.f, 30.f);
}

bool ACreatureNestActor::IsPlayerLooking(const FVector& Point, float MaxDistance, bool bNeedSight) const
{
	const APlayerController* Player = UGameplayStatics::GetPlayerController(this, 0);
	const APlayerCameraManager* Camera = Player ? Player->PlayerCameraManager.Get() : nullptr;
	if (!Camera)
	{
		return false;
	}
	const FVector Eye = Camera->GetCameraLocation();
	const FVector ToPoint = Point - Eye;
	const float Distance = ToPoint.Size();
	if (MaxDistance > 0.f && Distance > MaxDistance)
	{
		return false;
	}
	// Inside a generous view cone (the screen plus a margin).
	const float HalfAngle = FMath::DegreesToRadians(FMath::Min(Camera->GetFOVAngle() * 0.5f + 10.f, 89.f));
	if (Distance > 1.f && FVector::DotProduct(ToPoint / Distance, Camera->GetCameraRotation().Vector()) < FMath::Cos(HalfAngle))
	{
		return false;
	}
	if (!bNeedSight)
	{
		return true;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NestSight), false, this);
	Params.AddIgnoredActor(Player->GetPawn());
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Point, ECC_Visibility, Params);
}

void ACreatureNestActor::Think()
{
	if (bDying || !Definition)
	{
		return;
	}
	Creatures.RemoveAll([](const TWeakObjectPtr<APawn>& Creature) { return !Creature.IsValid(); });

	// Discovery: the player sees it.
	if (!bKnown && Definition->DiscoverDistance > 0.f && IsPlayerLooking(GetSensePoint(), Definition->DiscoverDistance, true))
	{
		if (UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(this))
		{
			Nests->MarkNestKnown(NestId); // comes back through ApplyState -> OnNestDiscovered
		}
	}

	// Creatures, out of sight of the player, while the player is around.
	if (Definition->SpawnClass.IsNull() || Stage < Definition->SpawnFromStage || GetAliveCreatureCount() >= Definition->MaxAlive)
	{
		return;
	}
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time < NextSpawnTime)
	{
		return;
	}
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector SpawnPoint = Site.IsValid() ? Site->GetCreatureSpawnLocation() : GetActorLocation();
	if (!Player || FVector::Dist(Player->GetActorLocation(), SpawnPoint) > Definition->SpawnPlayerDistance)
	{
		return;
	}
	if (IsPlayerLooking(SpawnPoint, 0.f, true))
	{
		NextSpawnTime = Time + 2.0; // try again when the player looks away
		return;
	}
	const float Wait = UGameplayBeatSubsystem::GetWait(this, TEXT("Spawn"), GetFName());
	if (Wait > 0.f)
	{
		NextSpawnTime = Time + Wait;
		return;
	}
	if (SpawnCreature(false))
	{
		UGameplayBeatSubsystem::Report(this, TEXT("Spawn"), GetFName());
		NextSpawnTime = Time + Definition->SpawnIntervalSeconds;
	}
}

APawn* ACreatureNestActor::ReleaseCreature()
{
	return SpawnCreature(false);
}

APawn* ACreatureNestActor::SpawnCreature(bool bAsDefender)
{
	UWorld* World = GetWorld();
	if (bDying || !World || !Definition || Definition->SpawnClass.IsNull() || GetAliveCreatureCount() >= Definition->MaxAlive)
	{
		return nullptr;
	}
	UClass* PawnClass = Definition->SpawnClass.LoadSynchronous();
	if (!PawnClass)
	{
		return nullptr;
	}
	const FVector Location = Site.IsValid() ? Site->GetCreatureSpawnLocation() : GetActorLocation() + FVector(0.f, 0.f, 100.f);
	FRotator Rotation = GetActorRotation();
	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Rotation = (Player->GetActorLocation() - Location).GetSafeNormal2D().Rotation();
	}
	const FTransform SpawnTransform(Rotation, Location);
	APawn* Creature = World->SpawnActorDeferred<APawn>(PawnClass, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Creature)
	{
		return nullptr;
	}
	UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(this);
	if (Nests)
	{
		Nests->BroadcastSpawning(this, Creature); // bridges set its territory before it starts
	}
	UGameplayStatics::FinishSpawningActor(Creature, SpawnTransform);
	if (!Creature->GetController())
	{
		Creature->SpawnDefaultController();
	}
	Creatures.Add(Creature);
	UE_LOG(LogCreatureNests, Verbose, TEXT("%s released %s%s."), *GetName(), *Creature->GetName(), bAsDefender ? TEXT(" (defender)") : TEXT(""));
	OnCreatureReleased(Creature, bAsDefender);
	if (Nests)
	{
		Nests->NotifyCreatureSpawned(this, Creature);
	}
	return Creature;
}
