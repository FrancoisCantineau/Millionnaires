#include "GrowthHeart.h"

#include "GrowthStageComponent.h"
#include "OrganicGrowthSubsystem.h"
#include "OrganicGrowthTags.h"

#include "Event/GameplayEventBus.h"

#include "Components/StaticMeshComponent.h"

AGrowthHeart::AGrowthHeart()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	HeartMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeartMesh"));
	HeartMesh->SetupAttachment(Root);
	HeartMesh->ComponentTags.Add(TEXT("Growth"));
	// WorldStatic so weapon traces find it, overlap events for melee hit boxes (see AGrowthObstruction).
	HeartMesh->SetCollisionProfileName(TEXT("BlockAll"));
	HeartMesh->SetGenerateOverlapEvents(true);

	Growth = CreateDefaultSubobject<UGrowthStageComponent>(TEXT("Growth"));
	Growth->AppearStage = EGrowthStage::None;
	Growth->FullStage = EGrowthStage::Creeping;
	Growth->MinGrowth = 0.35f;
	Growth->CollisionFrom = 0.f;
	Growth->MaxHealth = 400.f;
	Growth->bCanRegrow = false;
	Growth->DamageMultipliers.Add(OrganicGrowthTags::Growth_Damage_Cut.GetTag(), 0.35f);
	Growth->DamageMultipliers.Add(OrganicGrowthTags::Growth_Damage_Burn.GetTag(), 1.f);
	Growth->DamageMultipliers.Add(OrganicGrowthTags::Growth_Damage_Blunt.GetTag(), 0.15f);
	Growth->DamageMultipliers.Add(OrganicGrowthTags::Growth_Damage_Pierce.GetTag(), 0.1f);
}

FName AGrowthHeart::GetHeartId() const
{
	return HeartId.IsNone() ? GetFName() : HeartId;
}

bool AGrowthHeart::IsAlive() const
{
	const UOrganicGrowthSubsystem* GrowthSubsystem = UOrganicGrowthSubsystem::Get(this);
	return GrowthSubsystem && GrowthSubsystem->IsHeartAlive(GetHeartId());
}

void AGrowthHeart::BeginPlay()
{
	// The heart must exist before its component reads the area (it makes the area grow).
	UOrganicGrowthSubsystem* GrowthSubsystem = UOrganicGrowthSubsystem::Get(this);
	if (GrowthSubsystem)
	{
		GrowthSubsystem->RegisterHeart(GetHeartId(), Growth->GetArea());
	}

	// The heart's death is its own record: its component never regrows and needs no cleared record.
	Growth->GrowthId = FName(*FString::Printf(TEXT("Heart.%s"), *GetHeartId().ToString()));
	Growth->OnCleared.AddDynamic(this, &AGrowthHeart::HandleCleared);
	Growth->OnStateRestoredNative.AddUObject(this, &AGrowthHeart::HandleStateRestored);

	Super::BeginPlay();

	ShowRecordedLife();
}

void AGrowthHeart::HandleStateRestored()
{
	ShowRecordedLife();
}

void AGrowthHeart::ShowRecordedLife()
{
	UOrganicGrowthSubsystem* GrowthSubsystem = UOrganicGrowthSubsystem::Get(this);
	if (!GrowthSubsystem)
	{
		return;
	}
	// Registered again: a save made before this level was visited does not know the heart.
	if (GrowthSubsystem->RegisterHeart(GetHeartId(), Growth->GetArea()))
	{
		if (bShownDead)
		{
			bShownDead = false;
			BP_OnHeartBack();
		}
		return;
	}
	Growth->SetClearedSilently();
	if (!bShownDead)
	{
		bShownDead = true;
		BP_OnHeartDied(true);
	}
}

void AGrowthHeart::HandleCleared(FGameplayTag Kind, AActor* ClearInstigator)
{
	UOrganicGrowthSubsystem* GrowthSubsystem = UOrganicGrowthSubsystem::Get(this);
	if (!GrowthSubsystem || !GrowthSubsystem->DestroyHeart(GetHeartId(), ClearInstigator))
	{
		return; // already dead (restored from a save)
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		FEventContext Context = FEventContext::Make(OrganicGrowthTags::Event_Growth_HeartDestroyed, this, ClearInstigator);
		Context.Name = GetHeartId();
		if (Growth->GetArea().IsValid())
		{
			Context.AdditionalTags.AddTag(Growth->GetArea());
		}
		if (Kind.IsValid())
		{
			Context.AdditionalTags.AddTag(Kind);
		}
		Bus->Broadcast(OrganicGrowthTags::Event_Growth_HeartDestroyed, Context);
	}
	bShownDead = true;
	BP_OnHeartDied(false);
}
