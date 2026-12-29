#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShortcutActor.generated.h"

class UShortcutComponent;
class UShortcutHandleComponent;
class USoundBase;

/**
 * Base of the ready-made shortcuts: the shortcut, the handle the player aims at, and a movement from shut
 * (0) to open (1) that plays when it opens and is skipped when it was already open.
 */
UCLASS(Abstract, Blueprintable)
class SHIPSHORTCUTS_API AShortcutActor : public AActor
{
	GENERATED_BODY()

public:
	AShortcutActor();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UShortcutComponent> Shortcut;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shortcut")
	TObjectPtr<UShortcutHandleComponent> Handle;

	/** Time to go from shut to open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening", meta = (ClampMin = "0.05", Units = "s"))
	float OpenSeconds = 1.5f;

	/** When it starts to open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	TObjectPtr<USoundBase> OpenSound;

	/** When it is fully open (a ladder hitting the floor). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening")
	TObjectPtr<USoundBase> EndSound;

	/** How loud the end of the movement is for the AI (0 = silent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening", meta = (ClampMin = "0.0"))
	float EndNoiseLoudness = 0.6f;

	/** How far it is heard, at most (0 = no limit but the ears of the listener). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut|Opening", meta = (ClampMin = "0.0", Units = "cm"))
	float EndNoiseRange = 0.f;

	/** 0 = shut, 1 = open. */
	UFUNCTION(BlueprintPure, Category = "Shortcut")
	float GetOpenAlpha() const { return OpenAlpha; }

protected:
	virtual void BeginPlay() override;

	/** Puts the parts where they belong. Called with the raw alpha: each actor has its own way to move. */
	virtual void ApplyOpenAlpha(float Alpha) {}

	/** Blueprint extras (lights, dust). bFromSave = it was already open. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shortcut", meta = (DisplayName = "On Opened"))
	void BP_OnOpened(bool bFromSave);

	UFUNCTION()
	virtual void HandleOpened(bool bFromSave);

	UFUNCTION()
	virtual void HandleClosed();

private:
	void SetOpenAlpha(float Alpha);

	float OpenAlpha = 0.f;
};
