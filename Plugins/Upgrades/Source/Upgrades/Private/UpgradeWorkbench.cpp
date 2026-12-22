#include "UpgradeWorkbench.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "Text/GameTextSettings.h"
#include "UpgradeSettings.h"
#include "UpgradeSubsystem.h"
#include "UpgradeTags.h"
#include "UpgradeWorkbenchWidget.h"
#include "UpgradesLog.h"
#include "Engine/GameViewportClient.h"

#define LOCTEXT_NAMESPACE "UpgradeWorkbench"

AUpgradeWorkbench::AUpgradeWorkbench()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	// The interaction trace (visibility) must hit it.
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	Storage = CreateDefaultSubobject<UInventoryComponent>(TEXT("Storage"));

	StationTags.AddTag(UpgradeTags::Upgrade_Station_Workbench);
}

void AUpgradeWorkbench::Interact_Implementation(AActor* Interactor)
{
	if (IsInUse() && CurrentUser.Get() != Interactor)
	{
		return;
	}
	Open(Interactor);
}

FText AUpgradeWorkbench::GetInteractionDisplayName_Implementation() const
{
	const FText Name = StationName.IsEmpty()
		? GameText::Get(TEXT("Upgrades.Workbench.DefaultName"), LOCTEXT("DefaultName", "workbench"))
		: StationName;
	return FText::Format(GameText::Get(TEXT("Upgrades.Workbench.Prompt"), LOCTEXT("Prompt", "Use the {0}")), Name);
}

APlayerController* AUpgradeWorkbench::FindController(AActor* User) const
{
	if (APlayerController* AsController = Cast<APlayerController>(User))
	{
		return AsController;
	}
	const APawn* Pawn = Cast<APawn>(User);
	APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	return (Controller && Controller->IsLocalController()) ? Controller : nullptr;
}

TSubclassOf<UUpgradeWorkbenchWidget> AUpgradeWorkbench::ResolveWidgetClass() const
{
	if (WidgetClass)
	{
		return WidgetClass;
	}
	if (UClass* FromSettings = GetDefault<UUpgradeSettings>()->DefaultWorkbenchWidget.LoadSynchronous())
	{
		return FromSettings;
	}
	return UUpgradeWorkbenchWidget::StaticClass();
}

void AUpgradeWorkbench::Open(AActor* User)
{
	if (!User || OpenWidget)
	{
		return;
	}
	CurrentUser = User;

	UUpgradeSubsystem* Upgrades = UUpgradeSubsystem::Get(this);
	if (Upgrades && bLearnCarriedSchematics)
	{
		Upgrades->LearnSchematicsCarriedBy(User);
	}

	if (APlayerController* Controller = FindController(User))
	{
		OpenWidget = CreateWidget<UUpgradeWorkbenchWidget>(Controller, ResolveWidgetClass());
		if (OpenWidget)
		{
			OpenWidget->Setup(this, User);
			OpenWidget->SetIsFocusable(true);
			OpenWidget->AddToViewport(50);

			FInputModeUIOnly InputMode;
			InputMode.SetWidgetToFocus(OpenWidget->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			Controller->SetInputMode(InputMode);
			Controller->SetShowMouseCursor(true);
		}
	}
	else
	{
		UE_LOG(LogUpgrades, Verbose, TEXT("%s opened by %s without a local player: no screen."), *GetName(), *User->GetName());
	}

	OnOpened.Broadcast(User);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEvent(UpgradeTags::Event_Upgrade_WorkbenchOpened, this, User);
	}
}

void AUpgradeWorkbench::Close()
{
	AActor* User = CurrentUser.Get();
	if (OpenWidget)
	{
		APlayerController* Controller = OpenWidget->GetOwningPlayer();
		OpenWidget->RemoveFromParent();
		OpenWidget = nullptr;
		if (Controller)
		{
			Controller->SetInputMode(FInputModeGameOnly());
			Controller->SetShowMouseCursor(false);
		}
	}
	CurrentUser.Reset();
	if (User)
	{
		OnClosed.Broadcast(User);
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
		{
			Bus->PublishEvent(UpgradeTags::Event_Upgrade_WorkbenchClosed, this, User);
		}
	}
}

void AUpgradeWorkbench::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsInUse())
	{
		Close();
	}
	Super::EndPlay(EndPlayReason);
}

#undef LOCTEXT_NAMESPACE
