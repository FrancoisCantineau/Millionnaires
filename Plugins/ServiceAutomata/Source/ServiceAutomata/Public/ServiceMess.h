#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "ServiceMess.generated.h"

class UDecalComponent;
class UServiceAutomatonComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnServiceMessChanged, bool, bDirty, AActor*, Cleaner);

/**
 * Something a cleaning automaton removes: a stain, broken glass, a blood trail (a decal or a
 * mesh actor with this component). Once cleaned its owner is hidden (or destroyed) and that is
 * saved. Spawn one at runtime (a fight, a creature) and the robots will come for it.
 */
UCLASS(ClassGroup = (Service), Blueprintable, meta = (BlueprintSpawnableComponent))
class SERVICEAUTOMATA_API UServiceMessComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Scrubbing time for a robot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service", meta = (ClampMin = "0.0"))
	float CleanSeconds = 5.f;

	/** Destroy the owner once cleaned (spawned messes), else hide it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	bool bDestroyWhenCleaned = false;

	/** Remembered as cleaned in the save (placed messes). Off for spawned ones. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	bool bSaved = true;

	/** Save id. Empty = path of the owner in its level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	FName PersistentId;

	UFUNCTION(BlueprintPure, Category = "Service")
	bool IsDirty() const { return bDirty; }

	/** Cleans it now (a robot, a script). */
	UFUNCTION(BlueprintCallable, Category = "Service")
	void Clean(AActor* Cleaner);

	/** Dirty again (shows the owner). */
	UFUNCTION(BlueprintCallable, Category = "Service")
	void MarkDirty();

	/** A robot is on its way: others look for another mess. */
	bool Claim(const UServiceAutomatonComponent* Automaton);
	void Release(const UServiceAutomatonComponent* Automaton);
	bool IsClaimedByOther(const UServiceAutomatonComponent* Automaton) const;

	UPROPERTY(BlueprintAssignable, Category = "Service")
	FOnServiceMessChanged OnMessChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool bDirty = true;
	TWeakObjectPtr<const UServiceAutomatonComponent> ClaimedBy;

	FName GetPersistentId() const;
	void ApplyVisibility();

	UFUNCTION()
	void HandleSaveRestored();
};

/** A ready-made mess: a decal (set its material) with a mess component. */
UCLASS(Blueprintable)
class SERVICEAUTOMATA_API AServiceMess : public AActor
{
	GENERATED_BODY()

public:
	AServiceMess();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UDecalComponent> Decal;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UServiceMessComponent> Mess;
};
