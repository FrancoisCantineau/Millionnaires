#include "Characters/Player/MillionnairePlayerBase.h"

#include "ActionComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ContextComponent.h"
#include "Data/ContextStructData.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "System/Tags/MillionnaireGameplayTags_Actions.h"

AMillionnairePlayerBase::AMillionnairePlayerBase()
{
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));
	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 96.0f);

	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;

	// Crouch (hold): lets the player duck under pipes and hide behind low cover.
	// Crawling through ducts is a traversal actor (TraversalSystem), not this.
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(55.0f);
}

void AMillionnairePlayerBase::BeginPlay()
{
	Super::BeginPlay();

	if (ContextComponent)
	{
		FActiveContext DefaultContext;
		DefaultContext.Definition = DefaultContextData;
		DefaultContext.InputReceiver = this;
		ContextComponent->AddContext(DefaultContext);
	}
}

void AMillionnairePlayerBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Input is bound by AMillionnairesPlayerController and routed here by the context router.
}

void AMillionnairePlayerBase::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (Tag == TAG_Action_Jump)
	{
		if (TriggerEvent == ETriggerEvent::Completed || TriggerEvent == ETriggerEvent::Canceled)
		{
			DoJumpEnd();
		}
		else
		{
			DoJumpStart();
		}
	}
	else if (Tag == TAG_Action_Move)
	{
		const FVector2D MoveVector = Value.Get<FVector2D>();
		DoMove(MoveVector.X, MoveVector.Y);
	}
	else if (Tag == TAG_Action_Crouch)
	{
		// Hold to crouch. The Crouch input must send Started and Completed (see the input data asset).
		if (TriggerEvent == ETriggerEvent::Started || TriggerEvent == ETriggerEvent::Triggered)
		{
			Crouch();
		}
		else if (TriggerEvent == ETriggerEvent::Completed || TriggerEvent == ETriggerEvent::Canceled)
		{
			UnCrouch();
		}
	}

	// Features (interaction, flashlight, traversal...) react to their own tags. Move is forwarded
	// too: traversal uses it while climbing a ladder.
	ForwardInputToComponents(Tag, Value, TriggerEvent);
}

void AMillionnairePlayerBase::ForwardInputToComponents(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	TInlineComponentArray<UActorComponent*> Components(this);
	for (UActorComponent* Component : Components)
	{
		if (Component && Component->Implements<UInputReceiverInterface>())
		{
			IInputReceiverInterface::Execute_HandleInput(Component, Tag, Value, TriggerEvent);
		}
	}
}

void AMillionnairePlayerBase::DoMove(float Right, float Forward)
{
	AddMovementInput(GetActorRightVector(), Right);
	AddMovementInput(GetActorForwardVector(), Forward);
}

void AMillionnairePlayerBase::DoAim(float Yaw, float Pitch)
{
	AddControllerYawInput(Yaw);
	AddControllerPitchInput(Pitch);
}

void AMillionnairePlayerBase::DoJumpStart()
{
	if (!ActionComponent || ActionComponent->CanPerform(TAG_Action_Jump))
	{
		Jump();
	}
}

void AMillionnairePlayerBase::DoJumpEnd()
{
	StopJumping();
}
