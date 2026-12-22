#include "Component/TraversalComponent.h"

#include "TraversalActor.h"
#include "ContextComponent.h"
#include "ContextTransitionComponent.h"
#include "Data/ContextStructData.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimInstance.h"
#include "Components/ArrowComponent.h"
#include "NativeGameplayTags.h"
#include "Event/GameplayEventBus.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Action_Move, "Action.Move");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Traversal_Started, "Event.Traversal.Started");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Traversal_Finished, "Event.Traversal.Finished");


// ============================================================
// INIT
// ============================================================

UTraversalComponent::UTraversalComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    MoveInputTag = TAG_Action_Move;
}

void UTraversalComponent::BeginPlay()
{
    Super::BeginPlay();

    OwnerCharacter    = Cast<ACharacter>(GetOwner());
    ContextComponent  = GetOwner()->FindComponentByClass<UContextComponent>();

    if (ContextComponent)
    {
        ContextComponent->OnContextStateChanged.AddUObject(this,&UTraversalComponent::OnContextStateChanged);
        ContextComponent->OnContextRemoved.AddUObject(this, &UTraversalComponent::OnTraversalForcedRemoved);
    }

    if (!MoveInputTag.IsValid())
    {
        MoveInputTag = TAG_Action_Move;
    }
}

// ============================================================
// START
// ============================================================

void UTraversalComponent::StartTraversal(ATraversalActor* Target)
{
    if (!Target || !OwnerCharacter) return;
    if (IsTraversing() || CurrentTarget) return; // already on a ladder / in a duct

    CurrentTarget = Target;
    Exiting = false;

    FTraversalEntryInfo EntryInfo = Target->GetEntryInfo(OwnerCharacter, this);
    EntryPoint = EntryInfo.EntryPoint;

    // Remember what we change so the player can turn normally again after the traversal.
    bSavedUseControllerRotationYaw = OwnerCharacter->bUseControllerRotationYaw;
    bSavedOrientRotationToMovement = OwnerCharacter->GetCharacterMovement()->bOrientRotationToMovement;
    bHasSavedCharacterSettings = true;

    SetMovementEnabled(false);
    OwnerCharacter->bUseControllerRotationYaw = false;
    OwnerCharacter->GetCharacterMovement()->bOrientRotationToMovement = false;
    OwnerCharacter->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    State = ETraversalState::Approaching;

    if (ContextComponent)
    {
        FActiveContext Context;
        Context.Definition      = Target->GetContextData();
        Context.Source          = Target;
        Context.SnapTarget      = EntryInfo.EntryPoint;
        Context.InputReceiver   = this;
        Context.TransitionData.EnterMontage = EntryInfo.EnterTransition;

        CurrentContextHandle = ContextComponent->AddContext(Context);
    }
    OwnerCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Flying);

    ActiveTraversalType = Target->GetTraversalType();
    PublishTraversalEvent(true);
}

void UTraversalComponent::PublishTraversalEvent(bool bStarted) const
{
    UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
    if (!Bus || !OwnerCharacter)
    {
        return;
    }
    const FName TypeName(*StaticEnum<ETraversalType>()->GetNameStringByValue(static_cast<int64>(ActiveTraversalType)));
    Bus->PublishEventWithDetails(bStarted ? FGameplayTag(TAG_Event_Traversal_Started) : FGameplayTag(TAG_Event_Traversal_Finished),
        OwnerCharacter, FGameplayTagContainer(), 0.f, TypeName, OwnerCharacter);
}

// ============================================================
// CALLBACK : ContextTransitionComponent a fini sa transition
// ============================================================

void UTraversalComponent::OnTransitionFinished()
{

    State = ETraversalState::Traversing;
    
    if (OwnerCharacter)
    {
        OwnerCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    }
}

// ============================================================
// EXIT
// ============================================================

void UTraversalComponent::RequestExitTraversal(UAnimMontage* ExitMontage)
{
    if (Exiting || bIsPlayingMontage)
        return;
    
    UContextTransitionComponent* Transition =
    GetOwner()->FindComponentByClass<UContextTransitionComponent>();

    if (!Transition)
        return;


    Exiting = true;

    Transition->RequestContextExit(
        CurrentContextHandle,
        ExitMontage);
}


// ============================================================
// MOVEMENT HELPER
// ============================================================

void UTraversalComponent::SetMovementEnabled(bool bEnabled)
{
    if (!OwnerCharacter) return;

    if (bEnabled)
        OwnerCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    else
        OwnerCharacter->GetCharacterMovement()->DisableMovement();
}

// ============================================================
// INPUT
// ============================================================

void UTraversalComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
    // The pawn forwards ALL its input to its components: only the move input matters here.
    if (!MoveInputTag.IsValid() || Tag != MoveInputTag)
    {
        return;
    }

    if (State == ETraversalState::Traversing)
    {
        FVector2D MoveVector = Value.Get<FVector2D>();
        SetTraversalInput(MoveVector);
    }
   
}

void UTraversalComponent::SetTraversalInput(FVector2D Input)
{
    if (!CurrentTarget) return;

    CurrentTarget->HandleTraversalInput(this, Input);
}

void UTraversalComponent::OnTraversalNotify(ETraversalNotifyType EventType)
{
    if (!CurrentTarget) return;

    CurrentTarget->HandleTraversalNotify(EventType, this);
}

// ============================================================
// TRACE
// ============================================================

bool UTraversalComponent::TraceInDirectionForObstacle(const FVector& Direction, float Distance)
{
    if (!OwnerCharacter) return false;

    FVector Start = OwnerCharacter->GetCapsuleComponent()->GetComponentLocation();
    FVector End   = Start + Direction.GetSafeNormal() * Distance;

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(GetOwner());

    bool bHit = GetWorld()->LineTraceSingleByChannel(
        Hit, Start, End,
        ECC_Visibility,
        Params
    );

    if (bDrawDebug)
    {
        DrawDebugLine(
            GetWorld(), Start, End,
            bHit ? FColor::Red : FColor::Green,
            false, 1.f, 0, 1.f
        );
    }

    return bHit;
}

bool UTraversalComponent::TraceFromPoint(FVector StartPoint, FVector EndPoint)
{
    FHitResult Hit;

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(GetOwner());

    bool bHit = GetWorld()->LineTraceSingleByChannel(
        Hit,
        StartPoint,
        EndPoint,
        ECC_Visibility,
        Params
    );

    if (bDrawDebug)
    {
        DrawDebugLine(GetWorld(),StartPoint,EndPoint,bHit ? FColor::Red : FColor::Green,false,2.f,0,2.f);

        if (bHit)
        {
            DrawDebugSphere(GetWorld(),Hit.ImpactPoint,8.f,8,FColor::Red,false,2.f);
        }
    }

    return bHit;
}

void UTraversalComponent::UpdateExitPoint(const FVector& Direction,float Offset)
{
    if (!CurrentTarget || !OwnerCharacter)
        return;

    UArrowComponent* ExitPoint = CurrentTarget->GetExitPoint();
    if (!ExitPoint)
        return;

    FVector BaseLocation =
        OwnerCharacter->GetCapsuleComponent()->GetComponentLocation();

    ExitPoint->SetWorldLocation(
        BaseLocation +
        Direction.GetSafeNormal() * Offset
    );
}



// ============================================================
// MONTAGE
// ============================================================

void UTraversalComponent::RequestMontage(
    float Input,
    bool bExiting,
    bool bEnter,
    bool bEntry,
    bool bExit)
{
    if (!CurrentTarget || bIsPlayingMontage || Exiting) return;

    UAnimMontage* Montage = CurrentTarget->GetMontageForContext(
        Input, CurrentHand,
        bExiting, bEnter, bEntry, bExit
    );

    if (!Montage) return;

    PlayMontage(Montage);
}

void UTraversalComponent::PlayMontage(UAnimMontage* Montage)
{
    if (!OwnerCharacter || !Montage) return;

    UAnimInstance* Anim = OwnerCharacter->GetMesh()->GetAnimInstance();
    if (!Anim) return;

    bIsPlayingMontage = true;
    Anim->Montage_Play(Montage);

    FOnMontageEnded EndDelegate;
    EndDelegate.BindUObject(this, &UTraversalComponent::OnMontageCompleted);
    Anim->Montage_SetEndDelegate(EndDelegate, Montage);
}

void UTraversalComponent::OnMontageCompleted(UAnimMontage*, bool bInterrupted)
{
    bIsPlayingMontage = false;
}

void UTraversalComponent::OnContextStateChanged(const FActiveContext& Context, EContextState ContextState)
{
    if (Context.Handle != CurrentContextHandle)
        return;

    switch (ContextState)
    {
    case EContextState::Active:
        OnTransitionFinished();
        break;

    case EContextState::Exiting:
        State = ETraversalState::None;
        break;

    case EContextState::StartExit:
        State = ETraversalState::None;
        break;
    }
}

void UTraversalComponent::OnTraversalForcedRemoved(const FActiveContext& Context)
{
    if (Context.Handle == CurrentContextHandle)
    {
        CurrentContextHandle = FContextHandle();
        CurrentTarget = nullptr;
        EntryPoint = nullptr;
        Exiting = false;
        bIsPlayingMontage = false;
        // The context can be removed without an exit montage (no StartExit state): reset here too,
        // otherwise IsTraversing() stays true forever.
        State = ETraversalState::None;

        RestoreCharacterAfterTraversal();
    }
}

void UTraversalComponent::RestoreCharacterAfterTraversal()
{
    if (!OwnerCharacter)
    {
        return;
    }

    OwnerCharacter->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

    if (bHasSavedCharacterSettings)
    {
        // Without this the body no longer follows the mouse after a ladder, and since the player
        // moves along its actor forward vector, walking directions stay stuck on the ladder's.
        OwnerCharacter->bUseControllerRotationYaw = bSavedUseControllerRotationYaw;
        OwnerCharacter->GetCharacterMovement()->bOrientRotationToMovement = bSavedOrientRotationToMovement;
        bHasSavedCharacterSettings = false;

        // Once per traversal: the saved settings mark one that really started.
        PublishTraversalEvent(false);
        ActiveTraversalType = ETraversalType::None;
    }

    // ContextTransitionComponent also does this on context removal; harmless to repeat, and needed
    // if that component is missing.
    if (OwnerCharacter->GetCharacterMovement()->MovementMode != MOVE_Walking)
    {
        OwnerCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    }
}

