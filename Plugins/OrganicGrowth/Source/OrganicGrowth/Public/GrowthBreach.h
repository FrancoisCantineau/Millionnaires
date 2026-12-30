#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "GrowthBreach.generated.h"

class UPrimitiveComponent;
class UStaticMeshComponent;
class UGrowthStageComponent;

/**
 * A weak panel (a duct grille, a thin wall, a floor plate) that the growth slowly eats through:
 * once its area reaches the Growth component's FullStage, the panel gives way for good and a
 * new path opens (a shortcut the player did not have). Saved.
 *
 * Event.Growth.BreachOpened carries LinkTags: bridges open the passages or shortcuts that share them.
 * The panel (Panel, component tag "GrowthPanel") disappears; the growth around the hole (GrowthRim,
 * tag "Growth") stays and can still be burnt, which does not close the hole.
 */
UCLASS(Blueprintable)
class ORGANICGROWTH_API AGrowthBreach : public AActor
{
	GENERATED_BODY()

public:
	AGrowthBreach();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<USceneComponent> Root;

	/** The panel that gives way. Every component tagged "GrowthPanel" goes with it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<UStaticMeshComponent> Panel;

	/** The growth that eats the panel (veins around it, then the rim of the hole). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<UStaticMeshComponent> GrowthRim;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<UGrowthStageComponent> Growth;

	/** Passages or shortcuts that open with it (link tags, shortcut tags). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	FGameplayTagContainer LinkTags;

	/** Saved id. Empty = the actor's path in its level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	FName BreachId;

	UFUNCTION(BlueprintPure, Category = "Growth")
	FName GetBreachId() const;

	UFUNCTION(BlueprintPure, Category = "Growth")
	bool IsOpen() const { return bOpen; }

	/** Opens it now (script, debug). */
	UFUNCTION(BlueprintCallable, Category = "Growth")
	void OpenBreach();

	/** The panel just gave way (or was already gone in the save). Play the tearing in Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Growth", meta = (DisplayName = "On Breach Opened"))
	void BP_OnBreachOpened(bool bFromSave);

	/** It was open and a loaded save has it closed: undo what On Breach Opened did. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Growth", meta = (DisplayName = "On Breach Closed"))
	void BP_OnBreachClosed();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleFullyGrown(float Growth01);

	/** A save was loaded without leaving the level. */
	void HandleStateRestored();

	void HidePanel();
	void ShowPanel();

	bool bOpen = false;

	/** What Hide Panel hid, with its collision before. */
	TMap<TWeakObjectPtr<UPrimitiveComponent>, TEnumAsByte<ECollisionEnabled::Type>> HiddenPanels;
};
