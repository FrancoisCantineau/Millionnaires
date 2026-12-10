#include "DeckMapPassagesBridge.h"

#include "DeckMapSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"
#include "PassageBase.h"
#include "PassageSubsystem.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DeckMapPassagesBridge)

bool UDeckMapPassagesBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDeckMapPassagesBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GI = InWorld.GetGameInstance();
	if (UPassageSubsystem* Passages = GI ? GI->GetSubsystem<UPassageSubsystem>() : nullptr)
	{
		Passages->OnPassageChanged.AddDynamic(this, &UDeckMapPassagesBridge::HandlePassageChanged);
		Passages->OnPassagesListChanged.AddDynamic(this, &UDeckMapPassagesBridge::RefreshAll);
		BoundPassages = Passages;
	}
	RefreshAll();
}

void UDeckMapPassagesBridge::Deinitialize()
{
	if (UPassageSubsystem* Passages = BoundPassages.Get())
	{
		Passages->OnPassageChanged.RemoveDynamic(this, &UDeckMapPassagesBridge::HandlePassageChanged);
		Passages->OnPassagesListChanged.RemoveDynamic(this, &UDeckMapPassagesBridge::RefreshAll);
	}
	BoundPassages.Reset();
	Super::Deinitialize();
}

void UDeckMapPassagesBridge::HandlePassageChanged(APassageBase* Passage)
{
	// The game instance subsystem also reports passages of other worlds (editor preview...).
	if (Passage && Passage->GetWorld() == GetWorld())
	{
		Apply(Passage);
	}
}

void UDeckMapPassagesBridge::RefreshAll()
{
	if (UPassageSubsystem* Passages = BoundPassages.Get())
	{
		for (const APassageBase* Passage : Passages->GetPassages())
		{
			if (Passage->GetWorld() == GetWorld())
			{
				Apply(Passage);
			}
		}
	}
}

void UDeckMapPassagesBridge::Apply(const APassageBase* Passage)
{
	UDeckMapSubsystem* Maps = GetWorld() ? GetWorld()->GetSubsystem<UDeckMapSubsystem>() : nullptr;
	if (!Maps || !Passage || Passage->PassageId.IsNone())
	{
		return;
	}
	const FName LinkId = Passage->PassageId;
	switch (Passage->GetPassageKind())
	{
	case EPassageKind::Hatch:
	case EPassageKind::Chute:
		if (Maps->IsLinkOpen(LinkId) != Passage->IsPassable())
		{
			Maps->SetLinkOpen(LinkId, Passage->IsPassable());
		}
		break;
	default:
		if (Maps->IsLinkBlocked(LinkId) == Passage->IsPassable())
		{
			Maps->SetLinkBlocked(LinkId, !Passage->IsPassable());
		}
		break;
	}
}
