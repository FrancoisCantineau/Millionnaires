// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Characters/BaseCharacter.h"
#include "Character/CharacterInterface.h"
#include "MillionnairesCharacter.generated.h"

class UCharacterStateComponent;
class UContextTransitionComponent;
class UContextCameraComponent;
class UContextDataAsset;
class UActionComponent;
class UContextComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UCharacterDefinition;

/**
 * First-person playable character: a BaseCharacter (GAS, definition, death) with
 * first-person arms and camera, the context framework components and state tags.
 */
UCLASS(Abstract)
class MILLIONNAIRES_API AMillionnairesCharacter : public ABaseCharacter, public ICharacterInterface
{
	GENERATED_BODY()

public:
	AMillionnairesCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Returns the first person mesh */
	FORCEINLINE USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component */
	FORCEINLINE UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	/** Takes the meshes and anim classes of Definition (body and first person arms). Used when the
	 *  player takes control of a crew member. Stats and abilities are not changed. */
	UFUNCTION(BlueprintCallable, Category = "Character|Definition")
	void ApplyCharacterDefinition(UCharacterDefinition* Definition);

	//~ ICharacterInterface (state tags)
	virtual void AddStateTag_Implementation(FGameplayTag StateTag);
	virtual void RemoveStateTag_Implementation(FGameplayTag StateTag);
	virtual bool HasStateTag_Implementation(FGameplayTag StateTag);

	//* Context framework */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Context")
	TObjectPtr<UContextComponent> ContextComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Context")
	TObjectPtr<UContextTransitionComponent> ContextTransitionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Context")
	TObjectPtr<UActionComponent> ActionComponent;

	UPROPERTY(VisibleAnywhere, Category = "Context")
	TObjectPtr<UContextCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Context")
	TObjectPtr<UCharacterStateComponent> CharacterStateComponent;

protected:
	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<UContextDataAsset> TestContext;

	/** Pawn mesh: first person view (arms; seen only by self). Created by child classes. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> FirstPersonMesh;

	/** First person camera. Created by child classes. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FirstPersonCameraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	FGameplayTagContainer StateTags;
};
