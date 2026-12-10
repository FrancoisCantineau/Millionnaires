// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Weapons/Components/Resources/WeaponResourceComponentBase.h"
#include "AmmoWidgetBase.generated.h"

/** Base HUD widget of the equipped weapon's ammo or heat. */
UCLASS()
class WEAPONSYSTEM_API UAmmoWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public :

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void UpdateResources(int m_CurrentAmmos, int m_RemainingAmmos);
	
	UFUNCTION(BlueprintCallable)
	void BindResources(UWeaponResourceComponentBase* ResourceComp);
};
