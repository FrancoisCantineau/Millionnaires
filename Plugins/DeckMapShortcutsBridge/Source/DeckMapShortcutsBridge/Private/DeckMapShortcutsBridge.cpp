#include "DeckMapShortcutsBridge.h"

#include "DeckMapSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Modules/ModuleManager.h"
#include "ShortcutComponent.h"
#include "ShortcutNetworkDefinition.h"
#include "ShortcutSubsystem.h"
#include "Text/GameTextSettings.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DeckMapShortcutsBridge)

#define LOCTEXT_NAMESPACE "DeckMapShortcutsBridge"

namespace DeckMapShortcutsPrivate
{
	static const FName SourceName(TEXT("Shortcuts"));
}

bool UDeckMapShortcutsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDeckMapShortcutsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(&InWorld))
	{
		Shortcuts->OnShortcutsChanged.AddDynamic(this, &UDeckMapShortcutsBridge::Refresh);
		BoundShortcuts = Shortcuts;
	}
	Refresh();
}

void UDeckMapShortcutsBridge::Deinitialize()
{
	if (UShortcutSubsystem* Shortcuts = BoundShortcuts.Get())
	{
		Shortcuts->OnShortcutsChanged.RemoveDynamic(this, &UDeckMapShortcutsBridge::Refresh);
	}
	BoundShortcuts.Reset();
	Super::Deinitialize();
}

void UDeckMapShortcutsBridge::Refresh()
{
	UDeckMapSubsystem* Maps = GetWorld() ? GetWorld()->GetSubsystem<UDeckMapSubsystem>() : nullptr;
	const UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	const UShortcutNetworkDefinition* Network = Shortcuts ? Shortcuts->GetNetwork() : nullptr;
	if (!Maps || !Network)
	{
		return;
	}

	TArray<FDeckMapMarker> Markers;
	for (const FShortcutDef& Def : Network->Shortcuts)
	{
		const EShortcutState State = Shortcuts->GetShortcutState(Def.Tag);
		const bool bOpened = Shortcuts->IsShortcutUnlocked(Def.Tag);
		for (const FName& Link : Def.MapLinks)
		{
			Maps->SetLinkOpen(Link, bOpened);
			Maps->SetLinkBlocked(Link, State != EShortcutState::Open);
			Maps->SetLinkBothWays(Link, bOpened && !Def.bOneWay);
		}
		if (State != EShortcutState::Spotted && State != EShortcutState::Blocked)
		{
			continue;
		}

		FDeckMapMarker& Marker = Markers.AddDefaulted_GetRef();
		Marker.Id = Def.Tag.GetTagName();
		Marker.Kind = TEXT("Shortcut");
		Marker.Label = Shortcuts->GetShortcutName(Def.Tag);
		Marker.Detail = State == EShortcutState::Spotted ? Def.Hint : GameText::Get(TEXT("DeckMapShortcuts.Blocked"), LOCTEXT("Blocked", "Something is in the way"));
		Marker.Glyph = TEXT("x");
		Marker.Color = FLinearColor(0.95f, 0.62f, 0.25f);
		Marker.Anchor.Zone = Def.FromZone;
		for (const UShortcutComponent* Placed : Shortcuts->GetPlacedShortcuts())
		{
			if (Placed->ShortcutTag == Def.Tag && Placed->GetWorld() == GetWorld() && Placed->GetOwner())
			{
				Marker.Anchor.Zone = FGameplayTag(); // the zone would win over the place
				Marker.Anchor.bUseWorldLocation = true;
				Marker.Anchor.WorldLocation = Placed->GetOwner()->GetActorLocation();
				break;
			}
		}
	}
	Maps->SetMarkers(DeckMapShortcutsPrivate::SourceName, Markers);
}

#undef LOCTEXT_NAMESPACE
