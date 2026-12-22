#include "GrowthBreach.h"

#include "GrowthStageComponent.h"
#include "OrganicGrowthModule.h"
#include "OrganicGrowthSubsystem.h"
#include "OrganicGrowthTags.h"

#include "Event/GameplayEventBus.h"

#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"

namespace GrowthBreachPrivate
{
	static const FName PanelTag(TEXT("GrowthPanel"));
}

AGrowthBreach::AGrowthBreach()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
	Panel->SetupAttachment(Root);
	Panel->ComponentTags.Add(GrowthBreachPrivate::PanelTag);
	Panel->SetCollisionProfileName(TEXT("BlockAll"));

	GrowthRim = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrowthRim"));
	GrowthRim->SetupAttachment(Root);
	GrowthRim->ComponentTags.Add(TEXT("Growth"));
	// Shots and flames touch the rim, bodies go through it: the way through must stay open.
	GrowthRim->SetCollisionProfileName(TEXT("BlockAll"));
	GrowthRim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GrowthRim->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GrowthRim->SetCanEverAffectNavigation(false);
	GrowthRim->SetGenerateOverlapEvents(true);

	Growth = CreateDefaultSubobject<UGrowthStageComponent>(TEXT("Growth"));
	Growth->AppearStage = EGrowthStage::Creeping;
	Growth->FullStage = EGrowthStage::Overgrown;
	Growth->CollisionFrom = 0.f;
	// The rim can be burnt for the show (and to stop the area), the hole stays.
	Growth->bDamageable = true;
}

FName AGrowthBreach::GetBreachId() const
{
	return BreachId.IsNone() ? FName(*GetPathName()) : BreachId;
}

void AGrowthBreach::BeginPlay()
{
	Super::BeginPlay();
	// Bound after the component's first read: the checks below handle the state at load.
	Growth->OnFullyGrown.AddDynamic(this, &AGrowthBreach::HandleFullyGrown);

	const UOrganicGrowthSubsystem* GrowthSubsystem = UOrganicGrowthSubsystem::Get(this);
	if (GrowthSubsystem && GrowthSubsystem->IsBreachOpened(GetBreachId()))
	{
		bOpen = true;
		HidePanel();
		BP_OnBreachOpened(true);
	}
	else if (Growth->GetGrowth01() >= 1.f - KINDA_SMALL_NUMBER)
	{
		// The area got there while this level was not loaded.
		OpenBreach();
	}
}

void AGrowthBreach::HandleFullyGrown(float Growth01)
{
	OpenBreach();
}

void AGrowthBreach::HidePanel()
{
	TArray<UPrimitiveComponent*> Primitives;
	GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive && Primitive->ComponentHasTag(GrowthBreachPrivate::PanelTag))
		{
			Primitive->SetHiddenInGame(true);
			Primitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

void AGrowthBreach::OpenBreach()
{
	if (bOpen)
	{
		return;
	}
	bOpen = true;
	HidePanel();

	if (UOrganicGrowthSubsystem* GrowthSubsystem = UOrganicGrowthSubsystem::Get(this))
	{
		GrowthSubsystem->MarkBreachOpened(GetBreachId());
	}
	UE_LOG(LogOrganicGrowth, Log, TEXT("Breach %s opened."), *GetBreachId().ToString());

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		FEventContext Context = FEventContext::Make(OrganicGrowthTags::Event_Growth_BreachOpened, this);
		Context.Name = GetBreachId();
		Context.AdditionalTags.AppendTags(LinkTags);
		if (Growth->GetArea().IsValid())
		{
			Context.AdditionalTags.AddTag(Growth->GetArea());
		}
		Bus->Broadcast(OrganicGrowthTags::Event_Growth_BreachOpened, Context);
	}
	BP_OnBreachOpened(false);
}
