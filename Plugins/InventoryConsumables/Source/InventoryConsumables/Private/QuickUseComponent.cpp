#include "QuickUseComponent.h"

#include "ConsumableItemLibrary.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/ActionGateInterface.h"
#include "Kismet/GameplayStatics.h"
#include "NativeGameplayTags.h"
#include "TimerManager.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Action_Use_Health, "Action.Use.Health");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Action_Use_Food, "Action.Use.Food");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Action_Use_Battery, "Action.Use.Battery");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Consumable_Used, "Event.Consumable.Used");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Consumable_Refused, "Event.Consumable.Refused");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_QuickUse_Health, "Consumable.Health");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_QuickUse_Food, "Consumable.Food");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_QuickUse_Battery, "Consumable.Battery");

UQuickUseComponent::UQuickUseComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FGameplayTag UQuickUseComponent::GetEffectOf(const FGameplayTag& Action)
{
	if (Action == TAG_Action_Use_Health)
	{
		return TAG_QuickUse_Health;
	}
	if (Action == TAG_Action_Use_Food)
	{
		return TAG_QuickUse_Food;
	}
	if (Action == TAG_Action_Use_Battery)
	{
		return TAG_QuickUse_Battery;
	}
	return FGameplayTag();
}

void UQuickUseComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	const FGameplayTag Effect = GetEffectOf(Tag);
	if (!Effect.IsValid() || !Presses.FindOrAdd(Tag).IsNewPress(TriggerEvent) || !IActionGateInterface::CanActorPerform(GetOwner(), Tag))
	{
		return;
	}
	const EConsumableResult Result = UConsumableItemLibrary::UseFirstItemWithEffectTag(GetOwner(), Effect);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		const bool bUsed = Result == EConsumableResult::Success;
		const FName Why = bUsed ? FName() : FName(Result == EConsumableResult::Failed_InvalidItem ? TEXT("NoItem") : TEXT("NotNeeded"));
		Bus->PublishEventWithDetails(bUsed ? TAG_Event_Consumable_Used : TAG_Event_Consumable_Refused, GetOwner(), FGameplayTagContainer(Effect), 0.f, Why, GetOwner());
	}
}

bool UQuickUseSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UQuickUseSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// On a timer: the player may change bodies.
	InWorld.GetTimerManager().SetTimer(EnsureTimer, FTimerDelegate::CreateUObject(this, &UQuickUseSubsystem::EnsurePlayerComponent), 0.5f, true, 0.1f);
}

void UQuickUseSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EnsureTimer);
	}
	Super::Deinitialize();
}

void UQuickUseSubsystem::EnsurePlayerComponent()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player || Player->FindComponentByClass<UQuickUseComponent>())
	{
		return;
	}
	UQuickUseComponent* Added = NewObject<UQuickUseComponent>(Player, TEXT("QuickUse"));
	Player->AddInstanceComponent(Added);
	Added->RegisterComponent();
}
