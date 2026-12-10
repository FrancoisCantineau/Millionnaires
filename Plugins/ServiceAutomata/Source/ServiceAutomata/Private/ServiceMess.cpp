#include "ServiceMess.h"

#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "ServiceAutomatonComponent.h"
#include "ServiceSaveSubsystem.h"
#include "ServiceSubsystem.h"
#include "ServiceTags.h"
#include "Event/GameplayEventBus.h"

void UServiceMessComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this))
	{
		Save->OnRestored.AddDynamic(this, &UServiceMessComponent::HandleSaveRestored);
	}
	HandleSaveRestored();
	if (UServiceSubsystem* Service = UServiceSubsystem::Get(this))
	{
		Service->RegisterMess(this);
	}
}

void UServiceMessComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this))
	{
		Save->OnRestored.RemoveDynamic(this, &UServiceMessComponent::HandleSaveRestored);
	}
	if (UServiceSubsystem* Service = UServiceSubsystem::Get(this))
	{
		Service->UnregisterMess(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UServiceMessComponent::HandleSaveRestored()
{
	const UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this);
	bDirty = !(bSaved && Save && Save->IsMessCleaned(GetPersistentId()));
	ApplyVisibility();
}

FName UServiceMessComponent::GetPersistentId() const
{
	if (!PersistentId.IsNone())
	{
		return PersistentId;
	}
	const AActor* Owner = GetOwner();
	return Owner ? FName(*UWorld::RemovePIEPrefix(Owner->GetPathName())) : NAME_None;
}

void UServiceMessComponent::ApplyVisibility()
{
	if (AActor* Owner = GetOwner())
	{
		Owner->SetActorHiddenInGame(!bDirty);
		Owner->SetActorEnableCollision(bDirty);
	}
}

void UServiceMessComponent::Clean(AActor* Cleaner)
{
	if (!bDirty)
	{
		return;
	}
	bDirty = false;
	ClaimedBy.Reset();
	if (bSaved)
	{
		if (UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this))
		{
			Save->SetMessCleaned(GetPersistentId(), true);
		}
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEvent(ServiceTags::Event_Service_MessCleaned, GetOwner(), Cleaner);
	}
	OnMessChanged.Broadcast(false, Cleaner);

	AActor* Owner = GetOwner();
	if (bDestroyWhenCleaned && Owner)
	{
		Owner->Destroy();
		return;
	}
	ApplyVisibility();
}

void UServiceMessComponent::MarkDirty()
{
	if (bDirty)
	{
		return;
	}
	bDirty = true;
	if (bSaved)
	{
		if (UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this))
		{
			Save->SetMessCleaned(GetPersistentId(), false);
		}
	}
	ApplyVisibility();
	OnMessChanged.Broadcast(true, nullptr);
}

bool UServiceMessComponent::Claim(const UServiceAutomatonComponent* Automaton)
{
	if (!bDirty || IsClaimedByOther(Automaton))
	{
		return false;
	}
	ClaimedBy = Automaton;
	return true;
}

void UServiceMessComponent::Release(const UServiceAutomatonComponent* Automaton)
{
	if (ClaimedBy.Get() == Automaton)
	{
		ClaimedBy.Reset();
	}
}

bool UServiceMessComponent::IsClaimedByOther(const UServiceAutomatonComponent* Automaton) const
{
	const UServiceAutomatonComponent* Holder = ClaimedBy.Get();
	return Holder != nullptr && Holder != Automaton;
}

AServiceMess::AServiceMess()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Decal = CreateDefaultSubobject<UDecalComponent>(TEXT("Decal"));
	Decal->SetupAttachment(Root);
	Decal->DecalSize = FVector(8.f, 60.f, 60.f);
	Decal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f)); // projects down onto the floor

	Mess = CreateDefaultSubobject<UServiceMessComponent>(TEXT("Mess"));
}
