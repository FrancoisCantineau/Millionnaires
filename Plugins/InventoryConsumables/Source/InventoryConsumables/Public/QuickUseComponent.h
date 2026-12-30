#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/InputReceiverInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "QuickUseComponent.generated.h"

/**
 * One key to heal, to eat, to change the battery: uses the first item of the inventories whose effects carry the tag.
 * Listens to Action.Use.Health, Action.Use.Food and Action.Use.Battery. Added to the player by UQuickUseSubsystem.
 * On the bus, with the tag asked for: Event.Consumable.Used, or Event.Consumable.Refused with NoItem or NotNeeded as Name.
 */
UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class INVENTORYCONSUMABLES_API UQuickUseComponent : public UActorComponent, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	UQuickUseComponent();

	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	/** The effect an action asks for. Invalid if the action is not one of ours. */
	static FGameplayTag GetEffectOf(const FGameplayTag& Action);

private:
	TMap<FGameplayTag, FInputPressFilter> Presses;
};

/** Gives the player a Quick Use component. */
UCLASS()
class INVENTORYCONSUMABLES_API UQuickUseSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void EnsurePlayerComponent();

	FTimerHandle EnsureTimer;
};
