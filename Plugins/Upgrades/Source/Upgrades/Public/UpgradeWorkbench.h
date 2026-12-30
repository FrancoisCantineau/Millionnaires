#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "UpgradeWorkbench.generated.h"

class UInventoryComponent;
class UStaticMeshComponent;
class UUpgradeWorkbenchWidget;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWorkbenchUsed, AActor*, User);

/**
 * A workbench: use it to open the upgrade screen (upgrades, crafting, salvage). Its Storage is the
 * workshop's shelf: materials left there count for prices, and crafted items that do not fit in the
 * user's bag wait there. Place it in the control room (or anywhere: several benches with different
 * StationTags give a weapons bench, an electronics bench...).
 */
UCLASS(Blueprintable)
class UPGRADES_API AUpgradeWorkbench : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AUpgradeWorkbench();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workbench")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** The workshop's shelf. Saved with the actor if it has a Persistent Actor component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workbench")
	TObjectPtr<UInventoryComponent> Storage;

	/** What this station is. Upgrades and recipes with RequiredStations need them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workbench")
	FGameplayTagContainer StationTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workbench")
	FText StationName;

	/** Screen to open. Empty = Project Settings > Upgrades > Default Workbench Widget, else the plain built-in one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workbench")
	TSubclassOf<UUpgradeWorkbenchWidget> WidgetClass;

	/** Learn the plans the user carries when the bench is opened. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workbench")
	bool bLearnCarriedSchematics = true;

	/** Bus events that close the screen when the user is their Sender or Instigator: they went down, they blacked out, the epilogue begins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workbench")
	TArray<FName> CloseOnEvents = { TEXT("Event.Crew.MemberDown"), TEXT("Event.Player.KnockedOut"), TEXT("Event.Ending.Begins") };

	/** Opens the screen for User (a pawn controlled by a local player). */
	UFUNCTION(BlueprintCallable, Category = "Workbench")
	void Open(AActor* User);

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	void Close();

	UFUNCTION(BlueprintPure, Category = "Workbench")
	bool IsInUse() const { return CurrentUser.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Workbench")
	AActor* GetCurrentUser() const { return CurrentUser.Get(); }

	UPROPERTY(BlueprintAssignable, Category = "Workbench")
	FOnWorkbenchUsed OnOpened;

	UPROPERTY(BlueprintAssignable, Category = "Workbench")
	FOnWorkbenchUsed OnClosed;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ListenToCloseEvents(bool bListen);
	APlayerController* FindController(AActor* User) const;
	TSubclassOf<UUpgradeWorkbenchWidget> ResolveWidgetClass() const;

	UPROPERTY(Transient)
	TObjectPtr<UUpgradeWorkbenchWidget> OpenWidget;

	TWeakObjectPtr<AActor> CurrentUser;

	TArray<TPair<FGameplayTag, FDelegateHandle>> CloseHandles;
};
