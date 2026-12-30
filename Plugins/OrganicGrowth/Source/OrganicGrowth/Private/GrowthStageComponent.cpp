#include "GrowthStageComponent.h"

#include "OrganicGrowthModule.h"
#include "OrganicGrowthSettings.h"
#include "OrganicGrowthSubsystem.h"
#include "OrganicGrowthTags.h"

#include "Event/GameplayEventBus.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace GrowthStageComponentPrivate
{
	/** Cleared for good (hearts, growth that must not come back): far beyond any game. */
	static constexpr float NeverRegrowHours = 1.0e6f;
}

UGrowthStageComponent::UGrowthStageComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	DamageMultipliers.Add(OrganicGrowthTags::Growth_Damage_Cut.GetTag(), 1.f);
	DamageMultipliers.Add(OrganicGrowthTags::Growth_Damage_Burn.GetTag(), 2.5f);
	DamageMultipliers.Add(OrganicGrowthTags::Growth_Damage_Blunt.GetTag(), 0.4f);
	DamageMultipliers.Add(OrganicGrowthTags::Growth_Damage_Pierce.GetTag(), 0.15f);
}

FGameplayTag UGrowthStageComponent::GetArea() const
{
	if (AreaTag.IsValid())
	{
		return AreaTag;
	}
	if (!CachedArea.IsValid())
	{
		if (const AActor* Owner = GetOwner())
		{
			for (const FName& Tag : Owner->Tags)
			{
				if (Tag.ToString().StartsWith(TEXT("Zone.")))
				{
					CachedArea = FGameplayTag::RequestGameplayTag(Tag, false);
					if (CachedArea.IsValid())
					{
						break;
					}
				}
			}
		}
	}
	return CachedArea;
}

FName UGrowthStageComponent::GetGrowthId() const
{
	if (!GrowthId.IsNone())
	{
		return GrowthId;
	}
	const AActor* Owner = GetOwner();
	return Owner ? FName(*Owner->GetPathName()) : NAME_None;
}

void UGrowthStageComponent::BeginPlay()
{
	Super::BeginPlay();
	CollectGrowthPrimitives();

	if (UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(this))
	{
		Growth->OnGrowthChanged.AddDynamic(this, &UGrowthStageComponent::HandleGrowthChanged);
		Growth->OnStepped.AddDynamic(this, &UGrowthStageComponent::HandleGrowthStepped);
		Growth->OnGrowthRestored.AddDynamic(this, &UGrowthStageComponent::HandleGrowthRestored);
	}
	ReadRecordedState();
}

void UGrowthStageComponent::ReadRecordedState()
{
	const UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(this);
	double SecondsLeft = 0.0;
	bCleared = bDamageable && Growth && Growth->IsCleared(GetGrowthId(), SecondsLeft);
	bWasFull = false;
	Health = MaxHealth;
	Refresh(true);
}

void UGrowthStageComponent::HandleGrowthRestored()
{
	ReadRecordedState();
	OnStateRestoredNative.Broadcast();
}

void UGrowthStageComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(this))
	{
		Growth->OnGrowthChanged.RemoveDynamic(this, &UGrowthStageComponent::HandleGrowthChanged);
		Growth->OnStepped.RemoveDynamic(this, &UGrowthStageComponent::HandleGrowthStepped);
		Growth->OnGrowthRestored.RemoveDynamic(this, &UGrowthStageComponent::HandleGrowthRestored);
	}
	Super::EndPlay(EndPlayReason);
}

void UGrowthStageComponent::CollectGrowthPrimitives()
{
	Tracked.Reset();
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	TArray<UPrimitiveComponent*> Primitives;
	Owner->GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (!Primitive || !Primitive->ComponentHasTag(GrowthComponentTag))
		{
			continue;
		}
		FTrackedPrimitive& Entry = Tracked.AddDefaulted_GetRef();
		Entry.Primitive = Primitive;
		Entry.PlacedScale = Primitive->GetRelativeScale3D();
		Entry.PlacedCollision = Primitive->GetCollisionEnabled();
		Entry.bPlacedHidden = !Primitive->IsVisible(); // in a game world: also true when hidden in game
		if (!MaterialParameter.IsNone())
		{
			for (int32 Index = 0; Index < Primitive->GetNumMaterials(); ++Index)
			{
				if (UMaterialInstanceDynamic* Material = Primitive->CreateAndSetMaterialInstanceDynamic(Index))
				{
					Entry.Materials.Add(Material);
				}
			}
		}
	}
	if (Tracked.Num() == 0)
	{
		UE_LOG(LogOrganicGrowth, Verbose, TEXT("%s: no primitive tagged %s, only events will show the growth."),
			*GetNameSafe(Owner), *GrowthComponentTag.ToString());
	}
}

float UGrowthStageComponent::ComputeTargetGrowth() const
{
	const UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(this);
	if (!Growth)
	{
		return 0.f;
	}
	const float Level = Growth->GetLevel(GetArea());
	if (Level <= 0.f)
	{
		return 0.f;
	}
	const float Appear = UOrganicGrowthSubsystem::GetStageThreshold(AppearStage);
	const float Full = UOrganicGrowthSubsystem::GetStageThreshold(FullStage);
	float Value = 0.f;
	if (Full <= Appear)
	{
		Value = Level >= Appear ? 1.f : 0.f;
	}
	else
	{
		Value = FMath::Clamp((Level - Appear) / (Full - Appear), 0.f, 1.f);
	}
	return FMath::Max(Value, MinGrowth);
}

void UGrowthStageComponent::HandleGrowthChanged()
{
	Refresh(false);
}

void UGrowthStageComponent::HandleGrowthStepped(float GameHours)
{
	if (bCleared && bCanRegrow)
	{
		Refresh(false);
	}
}

void UGrowthStageComponent::Refresh(bool bSnap)
{
	TargetGrowth = ComputeTargetGrowth();

	if (bCleared)
	{
		// Comes back once its time is over, if the area still has enough growth for it.
		UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(this);
		double SecondsLeft = 0.0;
		const bool bStillAway = Growth && Growth->IsCleared(GetGrowthId(), SecondsLeft) && SecondsLeft > 0.0;
		if (!bCanRegrow || bStillAway || TargetGrowth <= 0.f)
		{
			ApplyVisuals(0.f);
			SetComponentTickEnabled(false);
			return;
		}
		bCleared = false;
		Health = MaxHealth;
		DisplayedGrowth = 0.f;
		bWasFull = false;
		if (Growth)
		{
			Growth->ForgetCleared(GetGrowthId());
		}
		PublishObjectEvent(OrganicGrowthTags::Event_Growth_Regrown, FGameplayTag(), nullptr);
		OnRegrown.Broadcast();
		bSnap = false;
	}

	if (bSnap || GrowSeconds <= 0.f)
	{
		DisplayedGrowth = TargetGrowth;
		ApplyVisuals(DisplayedGrowth);
		SetComponentTickEnabled(bCollisionWaiting);
		OnGrowthAmountChanged.Broadcast(DisplayedGrowth);
		const bool bFull = DisplayedGrowth >= 1.f - KINDA_SMALL_NUMBER;
		if (bFull && !bWasFull)
		{
			OnFullyGrown.Broadcast(DisplayedGrowth);
		}
		bWasFull = bFull;
		return;
	}
	SetComponentTickEnabled(bCollisionWaiting || !FMath::IsNearlyEqual(DisplayedGrowth, TargetGrowth));
}

void UGrowthStageComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bCleared)
	{
		SetComponentTickEnabled(false);
		return;
	}
	if (bCollisionWaiting && FMath::IsNearlyEqual(DisplayedGrowth, TargetGrowth))
	{
		// Fully in place, only waiting for someone to step out of it.
		ApplyVisuals(DisplayedGrowth);
		SetComponentTickEnabled(bCollisionWaiting);
		return;
	}
	// Growth01 units per real second: the whole way from seedling to full takes GrowSeconds.
	const float Speed = GrowSeconds > 0.f ? 1.f / GrowSeconds : 1000.f;
	DisplayedGrowth = FMath::FInterpConstantTo(DisplayedGrowth, TargetGrowth, DeltaTime, Speed);
	ApplyVisuals(DisplayedGrowth);
	OnGrowthAmountChanged.Broadcast(DisplayedGrowth);

	const bool bFull = DisplayedGrowth >= 1.f - KINDA_SMALL_NUMBER;
	if (bFull && !bWasFull)
	{
		OnFullyGrown.Broadcast(DisplayedGrowth);
	}
	bWasFull = bFull;

	if (FMath::IsNearlyEqual(DisplayedGrowth, TargetGrowth))
	{
		DisplayedGrowth = TargetGrowth;
		SetComponentTickEnabled(bCollisionWaiting);
	}
}

bool UGrowthStageComponent::IsPawnInside(const UPrimitiveComponent& Primitive) const
{
	const UWorld* World = GetWorld();
	if (!World || Primitive.GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block)
	{
		return false;
	}
	const FBoxSphereBounds& Box = Primitive.Bounds;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GrowthPawnInside), false, GetOwner());
	return World->OverlapAnyTestByObjectType(Box.Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(Box.BoxExtent), Params);
}

void UGrowthStageComponent::ApplyVisuals(float Growth01)
{
	const bool bVisible = !bCleared && Growth01 > 0.001f;
	const bool bCollides = bVisible && Growth01 >= CollisionFrom;
	const float ScaleFactor = bScaleGrowth ? FMath::Lerp(SeedlingScale, 1.f, Growth01) : 1.f;

	bCollisionWaiting = false;
	for (FTrackedPrimitive& Entry : Tracked)
	{
		UPrimitiveComponent* Primitive = Entry.Primitive.Get();
		if (!Primitive)
		{
			continue;
		}
		Primitive->SetHiddenInGame(Entry.bPlacedHidden || !bVisible);
		if (bScaleGrowth && !Entry.bPlacedHidden)
		{
			Primitive->SetRelativeScale3D(Entry.PlacedScale * ScaleFactor);
		}
		if (bCollides && Primitive->GetCollisionEnabled() == ECollisionEnabled::NoCollision
			&& Entry.PlacedCollision != ECollisionEnabled::NoCollision && IsPawnInside(*Primitive))
		{
			// Never close on somebody (they would be stuck in it): it hardens once they step out.
			bCollisionWaiting = true;
		}
		else
		{
			Primitive->SetCollisionEnabled(bCollides ? Entry.PlacedCollision.GetValue() : ECollisionEnabled::NoCollision);
		}
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& Material : Entry.Materials)
		{
			if (UMaterialInstanceDynamic* Dynamic = Material.Get())
			{
				Dynamic->SetScalarParameterValue(MaterialParameter, Growth01);
			}
		}
	}
}

float UGrowthStageComponent::ApplyGrowthDamage(float Damage, FGameplayTag Kind, AActor* DamageInstigator)
{
	if (!bDamageable || bCleared || DisplayedGrowth <= 0.f || Damage <= 0.f)
	{
		return 0.f;
	}
	const float* Multiplier = DamageMultipliers.Find(Kind);
	const float Taken = Damage * (Multiplier ? FMath::Max(0.f, *Multiplier) : 1.f);
	if (Taken <= 0.f)
	{
		return 0.f;
	}
	Health -= Taken;
	OnDamaged.Broadcast(Taken, Kind, DamageInstigator);
	if (Health <= 0.f)
	{
		Clear(Kind, DamageInstigator);
	}
	return Taken;
}

void UGrowthStageComponent::SetClearedSilently()
{
	bCleared = true;
	Health = 0.f;
	DisplayedGrowth = 0.f;
	bWasFull = false;
	ApplyVisuals(0.f);
	SetComponentTickEnabled(false);
}

void UGrowthStageComponent::Clear(FGameplayTag Kind, AActor* ClearInstigator)
{
	if (bCleared)
	{
		return;
	}
	bCleared = true;
	Health = 0.f;
	DisplayedGrowth = 0.f;
	bWasFull = false;
	ApplyVisuals(0.f);
	SetComponentTickEnabled(false);

	const UOrganicGrowthSettings* Settings = UOrganicGrowthSettings::Get();
	const bool bBurnt = Kind.MatchesTag(OrganicGrowthTags::Growth_Damage_Burn);
	if (UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(this))
	{
		const float RegrowHours = !bCanRegrow ? GrowthStageComponentPrivate::NeverRegrowHours
			: (bBurnt ? Settings->BurnRegrowHours : Settings->CutRegrowHours);
		Growth->NotifyCleared(GetGrowthId(), RegrowHours);
		if (bBurnt && Settings->BurnClearLevelDrop > 0.f && GetArea().IsValid())
		{
			// Fire takes a little of the area with it. No pause in the growth for so little.
			Growth->Scorch(GetArea(), Settings->BurnClearLevelDrop, 0.f, ClearInstigator);
		}
	}
	PublishObjectEvent(OrganicGrowthTags::Event_Growth_Cleared, Kind, ClearInstigator);
	OnCleared.Broadcast(Kind, ClearInstigator);
}

void UGrowthStageComponent::PublishObjectEvent(const FGameplayTag& EventTag, const FGameplayTag& Kind, AActor* EventInstigator) const
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	AActor* Owner = GetOwner();
	if (!Bus || !Owner)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, Owner, EventInstigator);
	Context.Name = GetGrowthId();
	if (GetArea().IsValid())
	{
		Context.AdditionalTags.AddTag(GetArea());
	}
	if (Kind.IsValid())
	{
		Context.AdditionalTags.AddTag(Kind);
	}
	Bus->Broadcast(EventTag, Context);
}
