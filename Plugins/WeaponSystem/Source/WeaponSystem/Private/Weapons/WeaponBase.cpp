// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "WeaponBase" Source
 * Notes: Used as the basic implementation for weapons.
 */



#include "Weapons/WeaponBase.h"
#include "WeaponSystemTags.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "WeaponSystemModule.h"
#include "Weapons/Components/Attack/AttackModeComponentBase.h"
#include "Weapons/WeaponDamageEffect.h"
#include "Weapons/WeaponHitEvents.h"
#include "CombatCoreTags.h"
#include "Text/GameTextSettings.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameFramework/Character.h"
#include "Weapons/Components/Executor/AttackExecutorBase.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/Resources/WeaponResourceComponentBase.h"
#include "Perception/AISense_Hearing.h"
#include "AbilitySystemComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "WeaponBase"



#pragma region Setup

// Sets default values
AWeaponBase::AWeaponBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	/** Components setup */
	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	RootComponent = WeaponMesh;

	//Add the ability system component
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(AscReplicationMode);
	
}

/**
* Called whenever the actor is modified
*/
void AWeaponBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
}

// Called when the game starts or when spawned
void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();

	// The executor set in the data asset is a template shared by every weapon using that data:
	// give this weapon its own copy so per-attack state (beam, charge...) is not shared.
	if (WeaponData && WeaponData->ExecutorType)
	{
		AttackExecutor = DuplicateObject<UAttackExecutorBase>(WeaponData->ExecutorType, this);
		AttackExecutor->Initialize(this);
	}
	else
	{
		UE_LOG(LogWeaponSystem, Warning, TEXT("[Weapon] %s has no WeaponData or no Executor Type: it cannot attack."), *GetName());
	}

	if (!bAttributesInitialized)
	{
		InitializeWeaponAttributes();
		bAttributesInitialized = true;
	}
	
	if (IsValid(AbilitySystemComponent))
	{
		WeaponAttributesSet = AbilitySystemComponent->GetSet<UWeaponAttributeSet>();
	}

	if (UWeaponDurabilityComponent* Durability = GetDurability())
	{
		LastCondition = static_cast<uint8>(Durability->GetCondition());
		LastDurability = Durability->GetDurabilityPercent();
		Durability->OnJammed.AddUniqueDynamic(this, &AWeaponBase::HandleJammed);
		Durability->OnJamCleared.AddUniqueDynamic(this, &AWeaponBase::HandleJamCleared);
		Durability->OnBroken.AddUniqueDynamic(this, &AWeaponBase::HandleBroken);
		Durability->OnDurabilityChanged.AddUniqueDynamic(this, &AWeaponBase::HandleDurabilityChanged);
	}
}

void AWeaponBase::InitializeWeaponAttributes()
{
	if (!AbilitySystemComponent || !WeaponData || !InitialStatsGameplayEffect) return;

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();

	FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
		InitialStatsGameplayEffect,
		1.f,
		Context
	);

	if (!SpecHandle.IsValid()) return;
	
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_MaxAmmo, WeaponData->MaxAmmo);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_CurrentAmmo, WeaponData->BaseAmmo);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_Damage, WeaponData->BaseDamage);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_AttackRate, WeaponData->AttackRate);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_AttackRange, WeaponData->AttackRange);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_ProjectilesCount, WeaponData->ProjectilesPerShot);

	// Appliquer à l'ASC
	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
}


#pragma endregion

UAbilitySystemComponent* AWeaponBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AWeaponBase::SetHandling(float SpreadMultiplier, float ReloadTimeMultiplier)
{
	HandlingSpread = FMath::Max(0.f, SpreadMultiplier);
	HandlingReloadTime = FMath::Max(0.05f, ReloadTimeMultiplier);
}

const FName AWeaponBase::AttackNoiseTag(TEXT("WeaponAttack"));

void AWeaponBase::PerformAttack(FWeaponContextStruct ContextStruct)
{
	// Optional durability: broken or jammed weapons don't attack, worn ones spread more.
	// Weapons without the component are unchanged.
	if (UWeaponDurabilityComponent* Durability = FindComponentByClass<UWeaponDurabilityComponent>())
	{
		if (!Durability->TryUse())
		{
			return;
		}
		const float SpreadMultiplier = Durability->GetSpreadMultiplier() * StatMods.Spread;
		ContextStruct.SpreadAngle *= SpreadMultiplier;
		ContextStruct.VerticalSpreadAngle *= SpreadMultiplier;
	}
	ContextStruct.SpreadAngle *= HandlingSpread;
	ContextStruct.VerticalSpreadAngle *= HandlingSpread;

	if (AttackExecutor)
	{
		AttackExecutor->ExecuteAttack(ContextStruct);
	}

	ReportAttackNoise();
	OnAttackPerformed.Broadcast();
	WeaponHitEvents::PublishState(this, WeaponSystemTags::Event_Weapon_Fired, GetResourceComponent() ? static_cast<float>(GetResourceComponent()->GetCurrentAmmo()) : -1.f);
}

void AWeaponBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeTimer);
	}
	Super::EndPlay(EndPlayReason);
}

#pragma region NativeFire

UWeaponDurabilityComponent* AWeaponBase::GetDurability() const
{
	return FindComponentByClass<UWeaponDurabilityComponent>();
}

void AWeaponBase::StartTrigger()
{
	if (UAttackModeComponentBase* AttackMode = FindComponentByClass<UAttackModeComponentBase>())
	{
		AttackMode->StartAttacking();
	}
}

void AWeaponBase::StopTrigger()
{
	if (UAttackModeComponentBase* AttackMode = FindComponentByClass<UAttackModeComponentBase>())
	{
		AttackMode->StopAttacking();
	}
}

void AWeaponBase::StopEverything()
{
	if (UAttackModeComponentBase* AttackMode = FindComponentByClass<UAttackModeComponentBase>())
	{
		AttackMode->AbortAttacking();
	}
	if (UWeaponResourceComponentBase* Resource = GetResourceComponent())
	{
		Resource->CancelReload();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeTimer);
	}
}

void AWeaponBase::GetAim(FVector& OutStart, FVector& OutDirection) const
{
	FRotator Rotation = GetActorRotation();
	OutStart = GetActorLocation();
	if (const AActor* Holder = GetOwner())
	{
		const APawn* Pawn = Cast<APawn>(Holder);
		if (const APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr)
		{
			Player->GetPlayerViewPoint(OutStart, Rotation);
		}
		else
		{
			Holder->GetActorEyesViewPoint(OutStart, Rotation);
		}
	}
	OutDirection = Rotation.Vector();
}

bool AWeaponBase::FireNative(float DamageScale)
{
	UWorld* World = GetWorld();
	if (!World || !WeaponData || !AttackExecutor || World->GetTimerManager().IsTimerActive(StrikeTimer))
	{
		return false;
	}
	UWeaponDurabilityComponent* Durability = GetDurability();
	UWeaponResourceComponentBase* Resource = GetResourceComponent();
	const bool bJammedBefore = Durability && (Durability->IsJammed() || Durability->IsBroken());
	if (Resource && !bJammedBefore)
	{
		if (Resource->IsReloading())
		{
			if (!Resource->CanInterruptReload())
			{
				return false;
			}
			Resource->CancelReload();
		}
		if (!Resource->CanConsume())
		{
			Resource->Consume(); // the dry click
			return false;
		}
	}
	// A jam keeps the round: it is still in the chamber.
	if (Durability && !Durability->TryUseWithoutWear())
	{
		return false;
	}
	if (Resource)
	{
		Resource->Consume();
	}

	OnStrikeStarted.Broadcast(WeaponData->StrikeDelay);
	if (WeaponData->StrikeDelay > 0.f)
	{
		World->GetTimerManager().SetTimer(StrikeTimer, FTimerDelegate::CreateUObject(this, &AWeaponBase::Strike, DamageScale), WeaponData->StrikeDelay, false);
	}
	else
	{
		Strike(DamageScale);
	}
	return true;
}

void AWeaponBase::Strike(float DamageScale)
{
	if (!WeaponData || !AttackExecutor)
	{
		return;
	}
	AActor* Shooter = GetOwner() ? GetOwner() : this;
	APawn* ShooterPawn = Cast<APawn>(Shooter);
	UWeaponDurabilityComponent* Durability = GetDurability();
	const bool bMelee = WeaponData->WeaponType == EWeaponType::Melee;

	FWeaponContextStruct Context;
	Context.Instigator = ShooterPawn;
	Context.ProjectileCount = bMelee ? 1 : FMath::Max(WeaponData->ProjectilesPerShot, 1);
	Context.Range = WeaponData->AttackRange;
	Context.SpreadAngle = 2.f * WeaponData->SpreadAngle * StatMods.Spread * HandlingSpread * (Durability ? Durability->GetSpreadMultiplier() : 1.f);
	Context.VerticalSpreadAngle = Context.SpreadAngle;
	Context.Penetration = WeaponData->Penetration;
	Context.WeaponEffects = WeaponData->Effects;
	Context.ExplosionRadius = WeaponData->ExplosionRadius;
	Context.bUseAim = true;
	GetAim(Context.AimStart, Context.AimDirection);

	// The damage calculation needs a source with an ability system: the shooter's, else the weapon's own.
	UAbilitySystemComponent* Source = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Shooter);
	if (!Source)
	{
		Source = AbilitySystemComponent;
	}
	if (Source)
	{
		const float Damage = WeaponData->BaseDamage * StatMods.Damage * DamageScale * (Durability ? Durability->GetDamageMultiplier() : 1.f);
		FGameplayEffectContextHandle EffectContext = Source->MakeEffectContext();
		EffectContext.AddInstigator(Shooter, this);
		EffectContext.AddSourceObject(this);
		Context.DamageSpec = Source->MakeOutgoingSpec(UWeaponDamageEffect::StaticClass(), 1.f, EffectContext);
		if (Context.DamageSpec.IsValid())
		{
			Context.DamageSpec.Data->SetSetByCallerMagnitude(CombatCoreTags::Damage_Calculation, FMath::Max(Damage, 0.01f));
		}
	}
	Context.DamageData.SourceActor = Shooter;
	Context.DamageData.SourceASC = Source;
	Context.DamageData.DamageSpec = Context.DamageSpec;
	Context.DamageData.AdditionalEffects = WeaponData->Effects;
	Context.DamageData.Radius = WeaponData->ExplosionRadius;
	Context.DamageData.Origin = Context.AimStart;
	Context.DamageData.DamageKinds = WeaponData->DamageKinds;
	Context.DamageData.Causer = this;

	AttackExecutor->ExecuteAttack(Context);

	// A swing in the air costs nothing; a shot always wears the barrel.
	if (Durability && (!bMelee || AttackExecutor->DidLastAttackHit()))
	{
		Durability->WearFromUse();
	}

	if (WeaponData->AttackSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, WeaponData->AttackSound, GetActorLocation());
	}
	if (WeaponData->AttackVFX && WeaponMesh)
	{
		UGameplayStatics::SpawnEmitterAttached(WeaponData->AttackVFX, WeaponMesh, TEXT("Muzzle"));
	}
	if (ACharacter* Character = Cast<ACharacter>(Shooter); Character && WeaponData->AttackMontage)
	{
		Character->PlayAnimMontage(WeaponData->AttackMontage);
	}
	const float Kick = WeaponData->RecoilPitch * StatMods.Recoil;
	if (APlayerController* Player = ShooterPawn && Kick > 0.f ? Cast<APlayerController>(ShooterPawn->GetController()) : nullptr)
	{
		FRotator Rotation = Player->GetControlRotation();
		Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) + Kick, -89.f, 89.f);
		Rotation.Yaw += FMath::FRandRange(-0.35f, 0.35f) * Kick;
		Player->SetControlRotation(Rotation);
	}

	ReportAttackNoise();
	OnAttackPerformed.Broadcast();
	const UWeaponResourceComponentBase* Resource = GetResourceComponent();
	WeaponHitEvents::PublishState(this, WeaponSystemTags::Event_Weapon_Fired, Resource ? static_cast<float>(Resource->GetCurrentAmmo()) : -1.f);
}

#pragma endregion

#pragma region State

void AWeaponBase::SetQuirks(const TArray<TSoftObjectPtr<UWeaponQuirk>>& InQuirks)
{
	Quirks.Reset();
	StatMods = FWeaponStatMods();
	for (const TSoftObjectPtr<UWeaponQuirk>& Soft : InQuirks)
	{
		if (UWeaponQuirk* Quirk = Soft.LoadSynchronous())
		{
			Quirks.Add(Quirk);
			StatMods.Combine(Quirk->Mods);
		}
	}
}

FText AWeaponBase::GetDisplayName() const
{
	const FText Name = WeaponData && !WeaponData->WeaponName.IsEmpty() ? WeaponData->WeaponName : FText::FromString(GetClass()->GetName());
	TArray<FText> Parts;
	for (const TObjectPtr<UWeaponQuirk>& Quirk : Quirks)
	{
		if (Quirk && !Quirk->DisplayName.IsEmpty())
		{
			Parts.Add(Quirk->DisplayName);
		}
	}
	return Parts.IsEmpty() ? Name
		: FText::Format(GameText::Get(TEXT("Weapon.NameWithQuirks"), LOCTEXT("NameWithQuirks", "{0} ({1})")), Name, FText::Join(FText::FromString(TEXT(", ")), Parts));
}

FWeaponState AWeaponBase::CaptureState() const
{
	FWeaponState State;
	if (UsesNativeFire())
	{
		State.Data = WeaponData.Get();
	}
	else
	{
		State.WeaponClass = GetClass();
	}
	if (const UWeaponDurabilityComponent* Durability = GetDurability())
	{
		State.Condition = Durability->GetDurabilityPercent();
		State.RepairCeiling = Durability->RepairCeiling;
		State.bJammed = Durability->IsJammed();
	}
	if (const UAmmoWeaponComponent* Ammo = Cast<UAmmoWeaponComponent>(GetResourceComponent()))
	{
		State.Magazine = Ammo->CurrentMagazine;
		State.Reserve = Ammo->MaxReserveAmmo == -1 ? -1 : Ammo->CurrentReserveAmmo;
	}
	for (const TObjectPtr<UWeaponQuirk>& Quirk : Quirks)
	{
		State.Quirks.Add(Quirk.Get());
	}
	State.Origin = Origin;
	return State;
}

void AWeaponBase::ApplyState(const FWeaponState& State)
{
	Origin = State.Origin;
	if (UWeaponDurabilityComponent* Durability = GetDurability())
	{
		Durability->RepairCeiling = FMath::Clamp(State.RepairCeiling, 0.f, 1.f);
		if (State.Condition >= 0.f)
		{
			Durability->SetDurability(FMath::Clamp(State.Condition, 0.f, 1.f) * Durability->MaxDurability);
		}
		Durability->SetJammed(State.bJammed);
	}
	if (UAmmoWeaponComponent* Ammo = Cast<UAmmoWeaponComponent>(GetResourceComponent()))
	{
		Ammo->RestoreRounds(State.Magazine, State.Reserve);
	}
}

void AWeaponBase::HandleJammed()
{
	WeaponHitEvents::PublishState(this, WeaponSystemTags::Event_Weapon_Jammed);
}

void AWeaponBase::HandleJamCleared()
{
	WeaponHitEvents::PublishState(this, WeaponSystemTags::Event_Weapon_JamCleared);
}

void AWeaponBase::HandleBroken()
{
	WeaponHitEvents::PublishState(this, WeaponSystemTags::Event_Weapon_Broken);
}

void AWeaponBase::HandleDurabilityChanged(float Current, float Max)
{
	const UWeaponDurabilityComponent* Durability = GetDurability();
	if (!Durability)
	{
		return;
	}
	const float Percent = Durability->GetDurabilityPercent();
	const uint8 Condition = static_cast<uint8>(Durability->GetCondition());
	const float Before = LastDurability;
	const uint8 ConditionBefore = LastCondition;
	LastDurability = Percent;
	LastCondition = Condition;
	if (Percent > Before + 0.005f) // not the rounding of an upgrade that rescales the maximum
	{
		WeaponHitEvents::PublishState(this, WeaponSystemTags::Event_Weapon_Repaired, Percent);
	}
	else if (Condition > ConditionBefore && !Durability->IsBroken()) // breaking has its own event
	{
		WeaponHitEvents::PublishState(this, WeaponSystemTags::Event_Weapon_Worn, Percent);
	}
}

#pragma endregion

void AWeaponBase::ReportAttackNoise() const
{
	if (!WeaponData || WeaponData->NoiseLoudness <= 0.f || !GetWorld())
	{
		return;
	}
	AActor* Shooter = GetOwner() ? GetOwner() : const_cast<AWeaponBase*>(this);
	UAISense_Hearing::ReportNoiseEvent(GetWorld(), GetActorLocation(), WeaponData->NoiseLoudness * StatMods.Noise, Shooter, WeaponData->NoiseRange * StatMods.Noise, AttackNoiseTag);
}

void AWeaponBase::RequestReload()
{
	if (UWeaponDurabilityComponent* Durability = FindComponentByClass<UWeaponDurabilityComponent>())
	{
		if (Durability->IsJammed())
		{
			Durability->ClearJam();
			return;
		}
	}
	if (UWeaponResourceComponentBase* Resource = GetResourceComponent())
	{
		Resource->Reload();
	}
}

UWeaponResourceComponentBase* AWeaponBase::GetResourceComponent() const
{
	return FindComponentByClass<UWeaponResourceComponentBase>();
}

void AWeaponBase::InterruptAttack()
{
	if (AttackExecutor)
	{
		AttackExecutor->EndAttackExecution();
	}
}

#undef LOCTEXT_NAMESPACE
