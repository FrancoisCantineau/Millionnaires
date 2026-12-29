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
	Growth->OnStateRestoredNative.AddUObject(this, &AGrowthBreach::HandleStateRestored);
	HandleStateRestored();
}

void AGrowthBreach::HandleStateRestored()
{
	const UOrganicGrowthSubsystem* GrowthSubsystem = UOrganicGrowthSubsystem::Get(this);
	const bool bRecordedOpen = GrowthSubsystem && GrowthSubsystem->IsBreachOpened(GetBreachId());
	if (bOpen && !bRecordedOpen)
	{
		bOpen = false;
		ShowPanel();
		BP_OnBreachClosed();
	}
	// Open in the save, or the area got there while this level was not loaded.
	if (bRecordedOpen || Growth->GetGrowth01() >= 1.f - KINDA_SMALL_NUMBER)
	{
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
			HiddenPanels.Add(Primitive, Primitive->GetCollisionEnabled());
			Primitive->SetHiddenInGame(true);
			Primitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

void AGrowthBreach::ShowPanel()
{
	for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, TEnumAsByte<ECollisionEnabled::Type>>& Pair : HiddenPanels)
	{
		if (UPrimitiveComponent* Primitive = Pair.Key.Get())
		{
			Primitive->SetHiddenInGame(false);
			Primitive->SetCollisionEnabled(Pair.Value.GetValue());
		}
	}
	HiddenPanels.Reset();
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
		if (!GrowthSubsystem->MarkBreachOpened(GetBreachId()))
		{
			BP_OnBreachOpened(true); // already open in the save: nothing new to tell the ship
			return;
		}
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
