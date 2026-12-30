#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/InputReceiverInterface.h"
#include "WeaponTriggerComponent.generated.h"

class AWeaponBase;
class UWeaponStatusWidget;
class UWeaponsManagerComponent;
struct FEventContext;

/**
 * The player's hands on the weapons of the Weapons Manager next to it: forwarded inputs (IInputReceiverInterface)
 * become attack, reload / clear a jam, next weapon, holster, drop. It also tells in one short line what the
 * player must know (jammed, empty, broken, what was picked up); there is no permanent HUD: reloading a full
 * magazine checks the weapon and shows its rounds and wear.
 * Input tags: Action.Weapon.*. The attack needs Started and Completed.
 */
UCLASS(ClassGroup = (Weapons), meta = (BlueprintSpawnableComponent, DisplayName = "Weapon Trigger"))
class WEAPONSYSTEM_API UWeaponTriggerComponent : public UActorComponent, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	UWeaponTriggerComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons|Input")
	FGameplayTag AttackInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons|Input")
	FGameplayTag ReloadInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons|Input")
	FGameplayTag NextInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons|Input")
	FGameplayTag HolsterInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons|Input")
	FGameplayTag DropInputTag;

	/** The line shown to the player. None = the built-in one; bShowStatus off = nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons|Status")
	TSubclassOf<UWeaponStatusWidget> StatusWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons|Status")
	bool bShowStatus = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons|Status", meta = (ClampMin = "0.5"))
	float StatusSeconds = 2.5f;

	/** Attack, reload, next, holster, drop: false while the weapon is not in the player's hands (a context, a screen). */
	UPROPERTY(BlueprintReadWrite, Category = "Weapons|Input")
	bool bCanUseWeapons = true;

	/** Actor tags of the owner that mean its hands are busy: no weapon input while it has one of them. The default
	 *  is the tag of a player driving a machine (RemoteOperation, Tags While Operating). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons|Input")
	TArray<FName> BusyOwnerTags = { TEXT("Remote.Operating") };

	/** Shows "Revolver, worn: 2 rounds in it, 5 on you". */
	UFUNCTION(BlueprintCallable, Category = "Weapons|Status")
	void CheckWeapon();

	/** World time of the last look at the weapon (CheckWeapon), for a HUD that shows it instead of the line. */
	UFUNCTION(BlueprintPure, Category = "Weapons|Status")
	double GetLastCheckTime() const { return LastCheckTime; }

	UFUNCTION(BlueprintPure, Category = "Weapons|Status")
	static FText DescribeWeapon(const AWeaponBase* Weapon);

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UWeaponsManagerComponent* GetManager() const;
	bool AreHandsBusy() const;
	void Reload();
	void ShowStatus(const FText& Text);
	void HideStatus();
	void HandleWeaponEvent(const FEventContext& Context);

	UPROPERTY(Transient)
	TObjectPtr<UWeaponStatusWidget> StatusWidget = nullptr;

	FInputPressFilter AttackPress;
	FInputPressFilter ReloadPress;
	FInputPressFilter NextPress;
	FInputPressFilter HolsterPress;
	FInputPressFilter DropPress;
	/** The weapon whose trigger this component holds. */
	TWeakObjectPtr<AWeaponBase> Triggered;
	TMap<FGameplayTag, FDelegateHandle> EventHandles;
	FTimerHandle StatusTimer;
	double LastCheckTime = 0.0;
};
