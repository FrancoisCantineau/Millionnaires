#include "StealthComponent.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/LightComponent.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HidingSpotComponent.h"
#include "Interfaces/ForwardedInputFilter.h"
#include "LightSenseLibrary.h"
#include "Noise/GameplayNoiseSubsystem.h"
#include "StealthSettings.h"
#include "StealthTags.h"

namespace StealthComponentPrivate
{
	constexpr float LightCheckSeconds = 0.2f;
	/** The press that got in must not get out at once. */
	constexpr double MinHiddenSeconds = 0.4;
	/** Moved this far from the spot by something else: it is no longer hidden there. */
	constexpr float MovedAwayDistance = 60.f;
	constexpr float FadeSeconds = 0.35f;

	bool MatchesAny(const FGameplayTag& Tag, const TArray<FName>& Names)
	{
		for (const FName Name : Names)
		{
			const FGameplayTag Parent = FGameplayTag::RequestGameplayTag(Name, /*ErrorIfNotFound*/ false);
			if (Parent.IsValid() && Tag.MatchesTag(Parent))
			{
				return true;
			}
		}
		return false;
	}
}

const FName UStealthComponent::DefaultName(TEXT("Stealth"));

UStealthComponent::UStealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

UStealthComponent* UStealthComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UStealthComponent>() : nullptr;
}

void UStealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndHiding(/*bPutBack*/ false);
	Super::EndPlay(EndPlayReason);
}

ACharacter* UStealthComponent::GetCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}

APlayerController* UStealthComponent::GetPlayerController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
}

double UStealthComponent::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

void UStealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* Character = GetCharacter();
	if (!Character)
	{
		return;
	}
	if (!GetPlayerController())
	{
		// Nobody in this body any more: it must not stay stuck in a locker.
		ReleaseBreath();
		EndHiding(/*bPutBack*/ true);
		return;
	}
	if (Spot)
	{
		const bool bMovedAway = FVector::Dist(Character->GetActorLocation(), HiddenLocation) > StealthComponentPrivate::MovedAwayDistance;
		if (bMovedAway)
		{
			EndHiding(/*bPutBack*/ false); // an elevator, a respawn, a script
		}
		else if (Character->GetCharacterMovement()->MovementMode != MOVE_None)
		{
			EndHiding(/*bPutBack*/ true); // gravity just went, and it floats
		}
	}
	UpdateExposure();
	UpdateBreath(DeltaTime);
}

// ---- State ---------------------------------------------------------------------------------------

bool UStealthComponent::IsCrouchedOrLower() const
{
	const ACharacter* Character = GetCharacter();
	return Character && Character->IsCrouched();
}

bool UStealthComponent::IsConcealed() const
{
	return Spot && (Spot->bHidesLight || !bCarriesLight);
}

void UStealthComponent::UpdateExposure()
{
	const UStealthSettings* Settings = UStealthSettings::Get();
	AActor* Owner = GetOwner();
	const double Time = Now();
	if (Time >= NextLightCheck)
	{
		NextLightCheck = Time + StealthComponentPrivate::LightCheckSeconds;
		LightOnMe = ULightSenseLibrary::GetActorIlluminance(Owner, Owner);
		bCarriesLight = false;
		TInlineComponentArray<ULightComponent*> Lights(Owner);
		for (const ULightComponent* Light : Lights)
		{
			if (Light && Light->IsVisible() && Light->bAffectsWorld && Light->Intensity > 0.f)
			{
				bCarriesLight = true;
				break;
			}
		}
	}

	if (IsConcealed())
	{
		Exposure = 0.f;
		return;
	}
	// Square root: the eye tells dim from dark better than bright from very bright.
	const float Lit = FMath::Sqrt(FMath::Clamp((LightOnMe - Settings->DarkLux) / FMath::Max(0.01f, Settings->LitLux - Settings->DarkLux), 0.f, 1.f));
	const float Speed = static_cast<float>(Owner->GetVelocity().Size2D());
	const float Moving = Settings->MovingExposure * FMath::Clamp(Speed / FMath::Max(1.f, Settings->RunSpeed), 0.f, 1.f);
	const float Body = (Lit + Moving) * (IsCrouchedOrLower() ? Settings->CrouchScale : 1.f);
	const float Lamp = bCarriesLight ? Settings->LampExposure * GetGlow() : 0.f;
	Exposure = FMath::Clamp(FMath::Max(Body, Lamp), 0.f, 1.f);
}

void UStealthComponent::NoteNoise(const FGameplayNoise& Noise)
{
	if (Noise.Loudness >= GetNoise01())
	{
		LastNoiseLoudness = FMath::Min(1.f, Noise.Loudness);
		LastNoiseTime = Now();
	}
}

float UStealthComponent::GetNoise01() const
{
	const float Fade = FMath::Max(0.1f, UStealthSettings::Get()->NoiseFadeSeconds);
	return FMath::Max(0.f, LastNoiseLoudness - static_cast<float>(Now() - LastNoiseTime) / Fade);
}

float UStealthComponent::GetSecondsSinceNoise() const
{
	return static_cast<float>(Now() - LastNoiseTime);
}

float UStealthComponent::GetGlow() const
{
	float Glow = 1.f;
	for (const TPair<FName, float>& Entry : Glows)
	{
		Glow = FMath::Min(Glow, Entry.Value);
	}
	return Glow;
}

void UStealthComponent::SetGlow(FName Source, float Glow)
{
	if (Glow >= 1.f)
	{
		Glows.Remove(Source);
	}
	else
	{
		Glows.Add(Source, FMath::Max(0.f, Glow));
	}
}

// ---- Breath --------------------------------------------------------------------------------------

bool UStealthComponent::HoldBreath()
{
	if (bHoldingBreath)
	{
		return true;
	}
	if (Breath < 0.15f || !(IsHidden() || IsCrouchedOrLower()))
	{
		return false; // nothing left to hold, or nobody to hide from standing there
	}
	bHoldingBreath = true;
	Publish(StealthTags::Event_BreathHeld);
	return true;
}

void UStealthComponent::ReleaseBreath()
{
	if (!bHoldingBreath)
	{
		return;
	}
	bHoldingBreath = false;
	// The later, the harder it comes out.
	NextBreathTime = Now() + (Breath < 0.35f ? 0.1 : 0.8);
}

void UStealthComponent::UpdateBreath(float DeltaTime)
{
	const UStealthSettings* Settings = UStealthSettings::Get();
	const float Speed = static_cast<float>(GetOwner()->GetVelocity().Size2D());
	const bool bRunning = Speed >= Settings->RunSpeed;
	Exertion = FMath::Clamp(Exertion + (bRunning ? 1.f : -1.f) * DeltaTime / FMath::Max(1.f, Settings->ExertionSeconds), 0.f, 1.f);

	if (bHoldingBreath)
	{
		if (!IsHidden() && !IsCrouchedOrLower())
		{
			ReleaseBreath();
			ForwardedInput::NotifyHoldEnded(GetOwner(), StealthTags::Action_Breath);
			return;
		}
		Breath -= DeltaTime / FMath::Max(1.f, Settings->BreathSeconds) * (1.f + Exertion);
		if (Breath <= 0.f)
		{
			Breath = 0.f;
			bHoldingBreath = false;
			NextBreathTime = Now() + Settings->BreathInterval;
			MakeNoise(Settings->GaspLoudness, TEXT("Gasp"));
			Publish(StealthTags::Event_Gasp, Settings->GaspLoudness);
			ForwardedInput::NotifyHoldEnded(GetOwner(), StealthTags::Action_Breath);
		}
		return;
	}
	Breath = FMath::Min(1.f, Breath + DeltaTime / FMath::Max(1.f, Settings->BreathRecoverSeconds));

	// Out in the open nobody hears it over the steps. In a locker it is all there is to hear.
	const double Time = Now();
	if (IsHidden() && Time >= NextBreathTime)
	{
		// Short of air, it breathes fast and loud.
		const float Need = FMath::Max(Exertion, 1.f - Breath);
		const float Loudness = FMath::Lerp(Settings->BreathLoudness, Settings->PantingLoudness, Need);
		NextBreathTime = Time + Settings->BreathInterval * FMath::Lerp(1.f, 0.5f, Need);
		MakeNoise(Loudness, TEXT("Breath"));
		Publish(StealthTags::Event_Breath, Loudness);
	}
}

void UStealthComponent::MakeNoise(float Loudness, FName Tag) const
{
	if (AActor* Owner = GetOwner())
	{
		UGameplayNoiseSubsystem::Report(this, Owner->GetActorLocation(), Loudness, Owner, 0.f, Tag);
	}
}

void UStealthComponent::Publish(const FGameplayTag& Tag, float Magnitude, FName Name, AActor* Instigator) const
{
	AActor* Owner = GetOwner();
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEventWithDetails(Tag, Owner, FGameplayTagContainer(), Magnitude, Name, Instigator ? Instigator : Owner);
	}
}

// ---- Hiding --------------------------------------------------------------------------------------

bool UStealthComponent::Hide(UHidingSpotComponent* NewSpot)
{
	ACharacter* Character = GetCharacter();
	APlayerController* PC = GetPlayerController();
	if (Spot || !NewSpot || !Character || !PC || !NewSpot->IsFree() || !Character->GetCharacterMovement()->IsMovingOnGround())
	{
		return false;
	}

	ReturnLocation = Character->GetActorLocation();
	const FTransform View = NewSpot->GetViewTransform();
	const FRotator ViewRotation = View.Rotator();
	const bool bGently = Character->IsCrouched();

	Spot = NewSpot;
	HiddenSince = Now();
	NextBreathTime = HiddenSince + 0.5;
	Spot->SetOccupant(Character);

	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->GetCharacterMovement()->DisableMovement();
	Character->GetCapsuleComponent()->IgnoreActorWhenMoving(Spot->GetOwner(), true);

	// The eyes go where the spot says; the body follows, wherever that puts it.
	Character->SetActorRotation(FRotator(0.f, ViewRotation.Yaw, 0.f), ETeleportType::TeleportPhysics);
	PC->SetControlRotation(ViewRotation);
	const UCameraComponent* Camera = Character->FindComponentByClass<UCameraComponent>();
	const FVector Eyes = Camera ? Camera->GetComponentLocation() - Character->GetActorLocation() : FVector(0.f, 0.f, Character->BaseEyeHeight);
	Character->SetActorLocation(View.GetLocation() - Eyes, false, nullptr, ETeleportType::TeleportPhysics);
	HiddenLocation = Character->GetActorLocation();
	LimitView(*Spot);

	MakeNoise(Spot->Loudness * (bGently ? Spot->GentleScale : 1.f), TEXT("Hide"));
	Publish(StealthTags::Event_Hid, 0.f, Spot->GetOwner() ? Spot->GetOwner()->GetFName() : NAME_None);
	Spot->NotifyUsed(/*bEntered*/ true);
	return true;
}

void UStealthComponent::Leave()
{
	const ACharacter* Character = GetCharacter();
	if (!Spot || !Character)
	{
		return;
	}
	MakeNoise(Spot->Loudness * (Character->IsCrouched() ? Spot->GentleScale : 1.f), TEXT("Hide"));
	EndHiding(/*bPutBack*/ true);
}

void UStealthComponent::PullOut(AActor* Finder)
{
	if (!Spot)
	{
		return;
	}
	bHoldingBreath = false;
	EndHiding(/*bPutBack*/ true);
	Publish(StealthTags::Event_Found, 0.f, NAME_None, Finder);
}

void UStealthComponent::EndHiding(bool bPutBack)
{
	UHidingSpotComponent* Left = Spot;
	if (!Left)
	{
		return;
	}
	Spot = nullptr;
	FreeView();
	Left->SetOccupant(nullptr);

	ACharacter* Character = GetCharacter();
	if (Character)
	{
		if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			Capsule->IgnoreActorWhenMoving(Left->GetOwner(), false);
		}
		if (bPutBack)
		{
			// Something may stand where it came from: then the engine finds room next to it, or it goes there anyway.
			const FRotator Facing(0.f, Character->GetActorRotation().Yaw, 0.f);
			if (!Character->TeleportTo(ReturnLocation, Facing))
			{
				Character->SetActorLocation(ReturnLocation, false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
		UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
		if (Movement && Movement->MovementMode == MOVE_None)
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
	}
	Publish(StealthTags::Event_Left, 0.f, Left->GetOwner() ? Left->GetOwner()->GetFName() : NAME_None);
	Left->NotifyUsed(/*bEntered*/ false);
}

void UStealthComponent::LimitView(const UHidingSpotComponent& InSpot)
{
	APlayerController* PC = GetPlayerController();
	APlayerCameraManager* Camera = PC ? PC->PlayerCameraManager.Get() : nullptr;
	if (!Camera || bViewLimited)
	{
		return;
	}
	FreeViewLimits = FVector4f(Camera->ViewPitchMin, Camera->ViewPitchMax, Camera->ViewYawMin, Camera->ViewYawMax);
	LimitedController = PC;
	bViewLimited = true;
	const FRotator View = InSpot.GetViewTransform().Rotator().GetNormalized();
	Camera->ViewPitchMin = static_cast<float>(View.Pitch) - InSpot.PitchRange;
	Camera->ViewPitchMax = static_cast<float>(View.Pitch) + InSpot.PitchRange;
	Camera->ViewYawMin = static_cast<float>(View.Yaw) - InSpot.YawRange;
	Camera->ViewYawMax = static_cast<float>(View.Yaw) + InSpot.YawRange;
	Camera->StartCameraFade(1.f, 0.f, StealthComponentPrivate::FadeSeconds, FLinearColor::Black);
}

void UStealthComponent::FreeView()
{
	if (!bViewLimited)
	{
		return;
	}
	bViewLimited = false;
	const APlayerController* PC = LimitedController.Get();
	if (APlayerCameraManager* Camera = PC ? PC->PlayerCameraManager.Get() : nullptr)
	{
		Camera->ViewPitchMin = FreeViewLimits.X;
		Camera->ViewPitchMax = FreeViewLimits.Y;
		Camera->ViewYawMin = FreeViewLimits.Z;
		Camera->ViewYawMax = FreeViewLimits.W;
		Camera->StartCameraFade(1.f, 0.f, StealthComponentPrivate::FadeSeconds, FLinearColor::Black);
	}
	LimitedController.Reset();
}

// ---- Throwing ------------------------------------------------------------------------------------

bool UStealthComponent::CanCarryMore() const
{
	return Carried.Num() < UStealthSettings::Get()->MaxCarried;
}

bool UStealthComponent::Carry(const FThrowableKind& Kind)
{
	if (!CanCarryMore())
	{
		return false;
	}
	Carried.Add(Kind);
	return true;
}

FText UStealthComponent::GetCarriedName() const
{
	return Carried.Num() > 0 ? Carried.Last().GetName() : FText::GetEmpty();
}

AThrowableProp* UStealthComponent::Throw()
{
	ACharacter* Character = GetCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || Spot || Carried.Num() == 0)
	{
		return nullptr;
	}
	const UStealthSettings* Settings = UStealthSettings::Get();
	const UCameraComponent* Camera = Character->FindComponentByClass<UCameraComponent>();
	const FVector Eyes = Camera ? Camera->GetComponentLocation() : Character->GetPawnViewLocation();
	const FRotator Aim = Character->GetControlRotation().GetNormalized();
	const FVector Direction = FRotator(FMath::Min(80.0, Aim.Pitch + Settings->ThrowPitch), Aim.Yaw, 0.0).Vector();

	// Nose against a wall, it leaves from the hand, not from behind the wall.
	FVector Start = Eyes + Direction * 55.f;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(StealthThrow), false, Character);
	if (World->LineTraceSingleByChannel(Hit, Eyes, Start + Direction * 15.f, ECC_Visibility, Params))
	{
		Start = Eyes;
	}

	const FThrowableKind Kind = Carried.Last();
	AThrowableProp* Prop = AThrowableProp::SpawnThrown(*World, Kind, FTransform(FRotator(0.f, Aim.Yaw, 0.f), Start),
		Direction * Settings->ThrowSpeed + Character->GetVelocity() * 0.5f, Character);
	if (!Prop)
	{
		return nullptr;
	}
	Carried.Pop();
	Publish(StealthTags::Event_Thrown);
	return Prop;
}

// ---- Input ---------------------------------------------------------------------------------------

void UStealthComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (Tag == StealthTags::Action_Breath)
	{
		if (TriggerEvent == ETriggerEvent::Started)
		{
			if (!HoldBreath())
			{
				ForwardedInput::NotifyHoldEnded(GetOwner(), Tag);
			}
		}
		else if (TriggerEvent == ETriggerEvent::Completed || TriggerEvent == ETriggerEvent::Canceled)
		{
			ReleaseBreath();
		}
	}
	else if (Tag == StealthTags::Action_Throw)
	{
		if (ThrowPress.IsNewPress(TriggerEvent) && IActionGateInterface::CanActorPerform(GetOwner(), Tag))
		{
			Throw();
		}
	}
	else if (StealthComponentPrivate::MatchesAny(Tag, UStealthSettings::Get()->LeaveActions))
	{
		// Always asked, hidden or not: the press that gets in is then known, and does not get out.
		if (LeavePress.IsNewPress(TriggerEvent) && Spot && Now() - HiddenSince > StealthComponentPrivate::MinHiddenSeconds)
		{
			Leave();
		}
	}
}

bool UStealthComponent::CanPerformAction(const FGameplayTag& ActionTag) const
{
	return !Spot || !StealthComponentPrivate::MatchesAny(ActionTag, UStealthSettings::Get()->BlockedWhileHidden);
}

// ---- Save ----------------------------------------------------------------------------------------

FInstancedStruct UStealthComponent::CaptureState_Implementation() const
{
	FStealthSaveData Data;
	Data.Carried = Carried;
	return FInstancedStruct::Make(Data);
}

void UStealthComponent::RestoreState_Implementation(const FInstancedStruct& InState)
{
	EndHiding(/*bPutBack*/ false); // the save says where the character stands
	bHoldingBreath = false;
	Breath = 1.f;
	Exertion = 0.f;
	if (const FStealthSaveData* Data = InState.GetPtr<FStealthSaveData>())
	{
		Carried = Data->Carried;
	}
}
