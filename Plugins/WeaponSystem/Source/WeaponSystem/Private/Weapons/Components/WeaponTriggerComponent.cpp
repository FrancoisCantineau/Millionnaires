#include "Weapons/Components/WeaponTriggerComponent.h"

#include "Event/GameplayEventBus.h"
#include "Text/GameTextSettings.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"
#include "Weapons/Widget/WeaponStatusWidget.h"
#include "WeaponSystemTags.h"

#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "WeaponTrigger"

UWeaponTriggerComponent::UWeaponTriggerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	AttackInputTag = WeaponSystemTags::Action_Weapon_Attack;
	ReloadInputTag = WeaponSystemTags::Action_Weapon_Reload;
	NextInputTag = WeaponSystemTags::Action_Weapon_Next;
	HolsterInputTag = WeaponSystemTags::Action_Weapon_Holster;
	DropInputTag = WeaponSystemTags::Action_Weapon_Drop;
}

void UWeaponTriggerComponent::BeginPlay()
{
	Super::BeginPlay();
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus)
	{
		return;
	}
	TWeakObjectPtr<UWeaponTriggerComponent> WeakThis(this);
	const FGameplayTag Events[] = {
		WeaponSystemTags::Event_Weapon_Jammed, WeaponSystemTags::Event_Weapon_Broken, WeaponSystemTags::Event_Weapon_Worn,
		WeaponSystemTags::Event_Weapon_Empty, WeaponSystemTags::Event_Weapon_Taken };
	for (const FGameplayTag& EventTag : Events)
	{
		EventHandles.Add(EventTag, Bus->SubscribeNative(EventTag, this, [WeakThis](const FEventContext& Context)
		{
			if (UWeaponTriggerComponent* Self = WeakThis.Get())
			{
				Self->HandleWeaponEvent(Context);
			}
		}));
	}
}

void UWeaponTriggerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AWeaponBase* Weapon = Triggered.Get())
	{
		Weapon->StopEverything();
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : EventHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	EventHandles.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StatusTimer);
	}
	if (StatusWidget)
	{
		StatusWidget->RemoveFromParent();
		StatusWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

UWeaponsManagerComponent* UWeaponTriggerComponent::GetManager() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
}

bool UWeaponTriggerComponent::AreHandsBusy() const
{
	const AActor* Owner = GetOwner();
	return Owner && BusyOwnerTags.ContainsByPredicate([Owner](const FName& Tag) { return Owner->ActorHasTag(Tag); });
}

void UWeaponTriggerComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	UWeaponsManagerComponent* Manager = GetManager();
	if (!Manager || !Tag.IsValid())
	{
		return;
	}
	const bool bReleased = TriggerEvent == ETriggerEvent::Completed || TriggerEvent == ETriggerEvent::Canceled;
	if (Tag == AttackInputTag && bReleased)
	{
		// Released even when weapons are blocked meanwhile, and on the weapon that was triggered.
		if (AWeaponBase* Weapon = Triggered.Get())
		{
			if (Weapon == Manager->GetEquippedWeapon())
			{
				Weapon->StopTrigger();
			}
			Triggered.Reset();
		}
		return;
	}
	if (!bCanUseWeapons || AreHandsBusy())
	{
		return;
	}
	if (Tag == AttackInputTag)
	{
		if (AttackPress.IsNewPress(TriggerEvent))
		{
			if (AWeaponBase* Weapon = Manager->GetEquippedWeapon())
			{
				Triggered = Weapon;
				Weapon->StartTrigger();
			}
		}
	}
	else if (Tag == ReloadInputTag)
	{
		if (ReloadPress.IsNewPress(TriggerEvent))
		{
			Reload();
		}
	}
	else if (Tag == NextInputTag)
	{
		if (NextPress.IsNewPress(TriggerEvent))
		{
			AWeaponBase* Before = Manager->GetEquippedWeapon();
			Manager->CycleWeapon(1);
			if (Manager->GetEquippedWeapon() != Before)
			{
				CheckWeapon();
			}
		}
	}
	else if (Tag == HolsterInputTag)
	{
		if (HolsterPress.IsNewPress(TriggerEvent))
		{
			Manager->ToggleHolster();
		}
	}
	else if (Tag == DropInputTag)
	{
		if (DropPress.IsNewPress(TriggerEvent))
		{
			Manager->DropWeapon();
		}
	}
}

void UWeaponTriggerComponent::Reload()
{
	UWeaponsManagerComponent* Manager = GetManager();
	AWeaponBase* Weapon = Manager ? Manager->GetEquippedWeapon() : nullptr;
	if (!Weapon)
	{
		return;
	}
	const UWeaponDurabilityComponent* Durability = Weapon->GetDurability();
	UWeaponResourceComponentBase* Resource = Weapon->GetResourceComponent();
	const bool bUseful = (Durability && Durability->IsJammed()) || (Resource && Resource->CanReload());
	if (bUseful)
	{
		Weapon->RequestReload();
	}
	else if (!Resource || !Resource->IsReloading())
	{
		CheckWeapon(); // nothing to load: look at it
	}
}

FText UWeaponTriggerComponent::DescribeWeapon(const AWeaponBase* Weapon)
{
	if (!Weapon)
	{
		return FText::GetEmpty();
	}
	FText Text = Weapon->GetDisplayName();
	if (const UWeaponDurabilityComponent* Durability = Weapon->GetDurability())
	{
		Text = FText::Format(GameText::Get(TEXT("Weapon.Status.Condition"), LOCTEXT("Condition", "{0}, {1}")), Text,
			UWeaponDurabilityComponent::GetConditionText(Durability->GetCondition()));
	}
	if (const UAmmoWeaponComponent* Ammo = Cast<UAmmoWeaponComponent>(Weapon->GetResourceComponent()))
	{
		const int32 Spare = Ammo->GetReserveAmmo();
		Text = Spare < 0
			? FText::Format(GameText::Get(TEXT("Weapon.Status.Rounds"), LOCTEXT("Rounds", "{0}: {1} loaded")), Text, FText::AsNumber(Ammo->CurrentMagazine))
			: FText::Format(GameText::Get(TEXT("Weapon.Status.RoundsSpare"), LOCTEXT("RoundsSpare", "{0}: {1} loaded, {2} spare")), Text,
				FText::AsNumber(Ammo->CurrentMagazine), FText::AsNumber(Spare));
	}
	return Text;
}

void UWeaponTriggerComponent::CheckWeapon()
{
	const UWeaponsManagerComponent* Manager = GetManager();
	if (const AWeaponBase* Weapon = Manager ? Manager->GetEquippedWeapon() : nullptr)
	{
		LastCheckTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		ShowStatus(DescribeWeapon(Weapon));
	}
}

void UWeaponTriggerComponent::HandleWeaponEvent(const FEventContext& Context)
{
	if (Context.Instigator.Get() != GetOwner())
	{
		return;
	}
	const AWeaponBase* Weapon = Cast<AWeaponBase>(Context.Sender.Get());
	if (!Weapon)
	{
		return;
	}
	if (Context.EventTag == WeaponSystemTags::Event_Weapon_Jammed)
	{
		ShowStatus(GameText::Get(TEXT("Weapon.Status.Jammed"), LOCTEXT("Jammed", "Jammed! Reload to clear it")));
	}
	else if (Context.EventTag == WeaponSystemTags::Event_Weapon_Empty)
	{
		ShowStatus(Context.Magnitude == 0.f
			? GameText::Get(TEXT("Weapon.Status.NoAmmo"), LOCTEXT("NoAmmo", "No rounds left"))
			: GameText::Get(TEXT("Weapon.Status.Empty"), LOCTEXT("Empty", "Empty: reload")));
	}
	else if (Context.EventTag == WeaponSystemTags::Event_Weapon_Broken)
	{
		ShowStatus(FText::Format(GameText::Get(TEXT("Weapon.Status.Broken"), LOCTEXT("Broken", "{0} just broke")), Weapon->GetDisplayName()));
	}
	else
	{
		ShowStatus(DescribeWeapon(Weapon)); // taken, or visibly worse
	}
}

void UWeaponTriggerComponent::ShowStatus(const FText& Text)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	UWorld* World = GetWorld();
	if (!bShowStatus || !World || !Player || !Player->IsLocalController() || Text.IsEmpty())
	{
		return;
	}
	if (!StatusWidget)
	{
		UClass* WidgetClass = StatusWidgetClass ? StatusWidgetClass.Get() : UWeaponStatusWidget::StaticClass();
		StatusWidget = CreateWidget<UWeaponStatusWidget>(Player, WidgetClass);
		if (!StatusWidget)
		{
			return;
		}
		StatusWidget->AddToViewport(5);
	}
	StatusWidget->ShowStatus(Text);
	World->GetTimerManager().SetTimer(StatusTimer, this, &UWeaponTriggerComponent::HideStatus, StatusSeconds, false);
}

void UWeaponTriggerComponent::HideStatus()
{
	if (StatusWidget)
	{
		StatusWidget->HideStatus();
	}
}

#undef LOCTEXT_NAMESPACE
