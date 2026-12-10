// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Data/ContextStructData.h"
#include "ContextComponent.generated.h"


struct FActiveContext;
class AController;
class APawn;
class UContextDataAsset;
class UEnhancedInputLocalPlayerSubsystem;

UENUM(BlueprintType)
enum class EContextState : uint8
{
	None,
	Transitioning,
	Active,
	Exiting,
	StartExit,
};


struct CONTEXTFRAMEWORK_API FContextTagChange
{
	FGameplayTag Tag;
	bool bAdded;
};



DECLARE_MULTICAST_DELEGATE_OneParam(FOnContextAdded, const FActiveContext&);

DECLARE_MULTICAST_DELEGATE_OneParam(FOnContextRemoved,const FActiveContext&);

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnContextStateChanged, const FActiveContext&, EContextState);

DECLARE_MULTICAST_DELEGATE_OneParam(FOnContextTagChanged, const FContextTagChange&);

// Blueprint versions of the events above (broadcast at the same time as the native ones).
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnContextAddedBP, const FActiveContext&, Context);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnContextRemovedBP, const FActiveContext&, Context);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnContextStateChangedBP, const FActiveContext&, Context, EContextState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnContextTagChangedBP, FGameplayTag, Tag, bool, bAdded);



/** The character's context stack (walk, ladder, crawl, vehicle...): pushes and pops contexts and broadcasts the active one. */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class CONTEXTFRAMEWORK_API UContextComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UContextComponent();

	UFUNCTION(BlueprintCallable)
	FContextHandle AddContext(FActiveContext ContextData);

	UFUNCTION(BlueprintCallable)
	bool RemoveContext(FContextHandle ContextHandle);

	UFUNCTION(BlueprintPure)
	bool HasContext(UContextDataAsset* ContextData) const;
	
	const FActiveContext* GetTopContext() const;
	
	UFUNCTION(BlueprintCallable)
	FActiveContext GetTopContextBP() const;

	void SetContextState(EContextState ContextState);

	UFUNCTION(BlueprintPure)
	EContextState GetContextState() const { return CurrentState; }
	

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	TArray<FActiveContext> ActiveContexts;

	/** Adds the context's input mapping to the local player (if the owner is controlled by one). */
	void ApplyContextToInput(const FActiveContext& Context);

	/** Input subsystem of the local player controlling the owner, or null. */
	UEnhancedInputLocalPlayerSubsystem* GetInputSubsystem(const AController* Controller) const;
	AController* GetOwnerController() const;

	/** Contexts are often added before the pawn is possessed (BeginPlay): their input mappings
	 *  are moved to the new controller here. */
	UFUNCTION()
	void HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	EContextState CurrentState = EContextState::Active;

public:

	FOnContextAdded OnContextAdded;
	FOnContextRemoved OnContextRemoved;
	FOnContextStateChanged OnContextStateChanged;
	FOnContextTagChanged OnContextTagChanged;

	UPROPERTY(BlueprintAssignable, Category = "Context")
	FOnContextAddedBP OnContextAddedBP;

	UPROPERTY(BlueprintAssignable, Category = "Context")
	FOnContextRemovedBP OnContextRemovedBP;

	UPROPERTY(BlueprintAssignable, Category = "Context")
	FOnContextStateChangedBP OnContextStateChangedBP;

	UPROPERTY(BlueprintAssignable, Category = "Context")
	FOnContextTagChangedBP OnContextTagChangedBP;

		
};
