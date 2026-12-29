// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponResourceComponentBase.generated.h"

class AWeaponBase;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAmmoChanged, int, CurrentResourceAmount, int, MaxResourceAmount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponReloadEvent);

/** Base of what a weapon consumes to fire (ammo, heat): can it fire, consume, reload, and the text shown on the HUD. */
UCLASS(Abstract, Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class WEAPONSYSTEM_API UWeaponResourceComponentBase : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UWeaponResourceComponentBase();

	UFUNCTION(BlueprintCallable, Category = "Ammo")
	virtual void SetCurrentAmmo(int CurrentAmmo);

	UFUNCTION(BlueprintCallable, Category = "Ammo")
	virtual int GetCurrentAmmo() const;
	
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	virtual bool CanConsume() const;
    
	// Consume ammo/durability/etc
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	virtual bool Consume();
    
	// Reload/cooldown/repair
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	virtual void Reload();
	
	UFUNCTION(BlueprintCallable, BlueprintPure)
	virtual float GetResourcePercent() const PURE_VIRTUAL(UWeaponResourceComponent::GetResourcePercent, return 1.f;);

	// Are we reloading
	UFUNCTION(BlueprintPure, Category = "Ammo")
	virtual bool IsReloading() const { return false; }
    
	/** True when an attack may cut the current reload short (shells loaded one by one). */
	virtual bool CanInterruptReload() const { return false; }

	// Can we reload
	UFUNCTION(BlueprintPure, Category = "Ammo")
	virtual bool CanReload();
    
	UFUNCTION(BlueprintPure, Category = "Ammo")
	virtual FString GetAmmoDisplayText() const { return TEXT("∞"); }
	
	void ChangesApplied(int Current, int Max);

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY()
	AWeaponBase* OwnerWeapon;

	UPROPERTY()
	class UAmmoWidgetBase* LinkedWidget;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintAssignable)
	FOnAmmoChanged OnResourceChanged;

	/** A timed reload / cool-down started: play the animation and sound. */
	UPROPERTY(BlueprintAssignable, Category = "Ammo")
	FOnWeaponReloadEvent OnReloadStarted;

	UPROPERTY(BlueprintAssignable, Category = "Ammo")
	FOnWeaponReloadEvent OnReloadFinished;

	/** A reload in progress was stopped (weapon put away...): nothing was reloaded. */
	UPROPERTY(BlueprintAssignable, Category = "Ammo")
	FOnWeaponReloadEvent OnReloadCancelled;

	/** Stops a reload in progress. Does nothing by default. */
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	virtual void CancelReload() {}
		
};
