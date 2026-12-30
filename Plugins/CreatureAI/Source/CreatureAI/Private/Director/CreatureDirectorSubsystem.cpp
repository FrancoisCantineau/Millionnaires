#include "Director/CreatureDirectorSubsystem.h"
#include "CreatureAIModule.h"
#include "CreatureAISettings.h"
#include "CreatureAITags.h"
#include "CreatureBrainComponent.h"
#include "CreatureSpotFinder.h"
#include "FunctionLibrary/VisibilityLibrary.h"

#include "Beat/GameplayBeatSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/Controller.h"

namespace
{
	FAutoConsoleCommandWithWorldAndArgs CmdCreatureAggression(
		TEXT("creature.Aggression"),
		TEXT("creature.Aggression <0..1> forces the creatures' aggression; -1 gives it back to the director."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr)
			{
				const float Value = Args.Num() > 0 ? FCString::Atof(*Args[0]) : -1.0f;
				Director->SetAggressionOverride(Value);
				UE_LOG(LogCreatureAI, Display, TEXT("Creature aggression: %.2f"), Director->GetAggression());
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdCreatureSignature(
		TEXT("creature.Signature"),
		TEXT("Spawns the signature creature now (behind the player, in the dark)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr)
			{
				const APawn* Spawned = Director->SpawnSignatureCreature();
				UE_LOG(LogCreatureAI, Display, TEXT("Signature creature: %s"), Spawned ? *Spawned->GetName() : TEXT("not spawned (class not set, or no dark hidden spot)"));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdCreaturePressure(
		TEXT("creature.Pressure"),
		TEXT("Adds one mission pressure step to the creature director (creature.Pressure reset to clear)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr)
			{
				if (Args.Num() > 0 && Args[0].Equals(TEXT("reset"), ESearchCase::IgnoreCase))
				{
					Director->ResetPressure();
				}
				else
				{
					Director->AddPressureStep();
				}
				UE_LOG(LogCreatureAI, Display, TEXT("Creature pressure steps: %d, aggression %.2f"), Director->GetPressureSteps(), Director->GetAggression());
			}
		}));
}

UCreatureDirectorSubsystem* UCreatureDirectorSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr;
}

bool UCreatureDirectorSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCreatureDirectorSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	BindEventBus();

	const UCreatureAISettings* Settings = UCreatureAISettings::Get();
	if (!Settings->SignatureCreatureClass.IsNull())
	{
		InWorld.GetTimerManager().SetTimer(SignatureTimer, this, &UCreatureDirectorSubsystem::CheckSignature, Settings->SignatureCheckInterval, true);
	}
	BroadcastAggression();
}

void UCreatureDirectorSubsystem::Deinitialize()
{
	UnbindEventBus();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SignatureTimer);
		World->GetTimerManager().ClearTimer(SignatureLifeTimer);
	}
	Brains.Reset();
	Tokens.Reset();
	Super::Deinitialize();
}

// --- Event bus -------------------------------------------------------------------------------

void UCreatureDirectorSubsystem::BindEventBus()
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	const UCreatureAISettings* Settings = UCreatureAISettings::Get();
	TArray<FGameplayTag> Listened = { CreatureAITags::Event_Atmosphere_BuildUp, CreatureAITags::Event_Atmosphere_Lull, CreatureAITags::Event_Atmosphere_Peak };
	auto AddByName = [&Listened](FName Name)
	{
		if (!Name.IsNone())
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Name, /*ErrorIfNotFound*/ false);
			if (Tag.IsValid())
			{
				Listened.AddUnique(Tag);
			}
		}
	};
	AddByName(Settings->PressureEventTag);
	for (const FName& Name : Settings->PressureResetEventTags)
	{
		AddByName(Name);
	}

	for (const FGameplayTag& Tag : Listened)
	{
		const FDelegateHandle Handle = Bus->SubscribeNative(Tag, this, [this](const FEventContext& Context) { HandleBusEvent(Context); });
		BusHandles.Emplace(Tag, Handle);
	}
}

void UCreatureDirectorSubsystem::UnbindEventBus()
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	if (UGameplayEventBus* Bus = GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	BusHandles.Reset();
}

void UCreatureDirectorSubsystem::HandleBusEvent(const FEventContext& Context)
{
	const UCreatureAISettings* Settings = UCreatureAISettings::Get();
	const FGameplayTag& Tag = Context.EventTag;

	if (Tag == CreatureAITags::Event_Atmosphere_Lull)
	{
		bLull = true;
		bPeak = false;
	}
	else if (Tag == CreatureAITags::Event_Atmosphere_Peak)
	{
		bPeak = true;
		bLull = false;
	}
	else if (Tag == CreatureAITags::Event_Atmosphere_BuildUp)
	{
		bLull = false;
		bPeak = false;
	}
	else if (Tag.GetTagName() == Settings->PressureEventTag)
	{
		AddPressureStep();
		return;
	}
	else if (Settings->PressureResetEventTags.Contains(Tag.GetTagName()))
	{
		ResetPressure();
		return;
	}
	BroadcastAggression();
}

// --- Aggression ------------------------------------------------------------------------------

float UCreatureDirectorSubsystem::GetAggression() const
{
	if (AggressionOverride >= 0.0f)
	{
		return FMath::Clamp(AggressionOverride, 0.0f, 1.0f);
	}

	const UCreatureAISettings* Settings = UCreatureAISettings::Get();
	float Value = Settings->BaseAggression + Settings->AggressionPerPressureStep * PressureSteps;
	if (bPeak)
	{
		Value += Settings->PeakAggressionBonus;
	}
	for (const TPair<FName, float>& Boost : Boosts)
	{
		Value += Boost.Value;
	}
	if (bLull)
	{
		Value *= 0.6f;
	}
	return FMath::Clamp(Value, 0.0f, 1.0f);
}

void UCreatureDirectorSubsystem::SetAggressionOverride(float Value)
{
	AggressionOverride = Value;
	BroadcastAggression();
}

void UCreatureDirectorSubsystem::SetAggressionBoost(FName Key, float Amount)
{
	if (FMath::IsNearlyZero(Amount))
	{
		Boosts.Remove(Key);
	}
	else
	{
		Boosts.Add(Key, Amount);
	}
	BroadcastAggression();
}

void UCreatureDirectorSubsystem::AddPressureStep()
{
	++PressureSteps;
	BroadcastAggression();
}

void UCreatureDirectorSubsystem::ResetPressure()
{
	PressureSteps = 0;
	BroadcastAggression();
}

void UCreatureDirectorSubsystem::BroadcastAggression()
{
	const float Value = GetAggression();
	if (!FMath::IsNearlyEqual(Value, LastBroadcastAggression))
	{
		LastBroadcastAggression = Value;
		OnAggressionChanged.Broadcast(Value);
	}
}

// --- Brains ----------------------------------------------------------------------------------

void UCreatureDirectorSubsystem::RegisterBrain(UCreatureBrainComponent* Brain)
{
	if (Brain)
	{
		Brains.AddUnique(Brain);
	}
}

void UCreatureDirectorSubsystem::UnregisterBrain(UCreatureBrainComponent* Brain)
{
	Brains.Remove(Brain);
}

TArray<UCreatureBrainComponent*> UCreatureDirectorSubsystem::GetBrains() const
{
	TArray<UCreatureBrainComponent*> Result;
	for (const TWeakObjectPtr<UCreatureBrainComponent>& Weak : Brains)
	{
		if (UCreatureBrainComponent* Brain = Weak.Get())
		{
			Result.Add(Brain);
		}
	}
	return Result;
}

// --- Tokens ----------------------------------------------------------------------------------

float UCreatureDirectorSubsystem::GetRevealCooldownRemaining() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}
	const FVector2D Range = UCreatureAISettings::Get()->RevealCooldownRange;
	const float Cooldown = FMath::Lerp(Range.X, Range.Y, GetAggression()) * (bPeak ? 0.5f : 1.0f);
	return FMath::Max(0.0f, LastRevealTime + Cooldown - World->GetTimeSeconds());
}

bool UCreatureDirectorSubsystem::TryAcquireToken(FGameplayTag Token, const UObject* Holder)
{
	const UWorld* World = GetWorld();
	if (!World || !Holder || !Token.IsValid())
	{
		return false;
	}
	const UCreatureAISettings* Settings = UCreatureAISettings::Get();
	const float Now = World->GetTimeSeconds();

	TArray<TWeakObjectPtr<const UObject>>& Holders = Tokens.FindOrAdd(Token);
	Holders.RemoveAll([](const TWeakObjectPtr<const UObject>& Weak) { return !Weak.IsValid(); });
	if (Holders.Contains(Holder))
	{
		return true;
	}

	if (Token == CreatureAITags::Token_Reveal)
	{
		if ((bLull && Settings->bBlockRevealsDuringLull) || Holders.Num() > 0 || GetRevealCooldownRemaining() > 0.0f)
		{
			return false;
		}
		if (UGameplayBeatSubsystem::GetWait(World, TEXT("Reveal"), TEXT("Creatures")) > 0.0f)
		{
			return false;
		}
		UGameplayBeatSubsystem::Report(World, TEXT("Reveal"), TEXT("Creatures"));
		LastRevealTime = Now;
	}
	else if (Token == CreatureAITags::Token_Attack)
	{
		if (Holders.Num() >= Settings->MaxSimultaneousAttackers)
		{
			return false;
		}
	}
	else if (Token == CreatureAITags::Token_ShadowStep)
	{
		if (Now - LastShadowStepTime < Settings->ShadowStepCooldown)
		{
			return false;
		}
		LastShadowStepTime = Now;
	}
	else if (Holders.Num() > 0)
	{
		return false; // unknown tokens: one holder at a time
	}

	Holders.Add(Holder);
	return true;
}

void UCreatureDirectorSubsystem::ReleaseToken(FGameplayTag Token, const UObject* Holder)
{
	if (TArray<TWeakObjectPtr<const UObject>>* Holders = Tokens.Find(Token))
	{
		Holders->Remove(Holder);
	}
}

void UCreatureDirectorSubsystem::ReleaseAllTokens(const UObject* Holder)
{
	for (TPair<FGameplayTag, TArray<TWeakObjectPtr<const UObject>>>& Pair : Tokens)
	{
		Pair.Value.Remove(Holder);
	}
}

// --- Signature creature ----------------------------------------------------------------------

void UCreatureDirectorSubsystem::CheckSignature()
{
	const UWorld* World = GetWorld();
	if (!World || SignatureCreature.IsValid())
	{
		return;
	}
	const UCreatureAISettings* Settings = UCreatureAISettings::Get();
	if (World->GetTimeSeconds() - LastSignatureTime < Settings->SignatureMinInterval || bLull)
	{
		return;
	}
	const float Chance = FMath::Lerp(Settings->SignatureChanceRange.X, Settings->SignatureChanceRange.Y, GetAggression());
	if (FMath::FRand() < Chance)
	{
		SpawnSignatureCreature();
	}
}

APawn* UCreatureDirectorSubsystem::SpawnSignatureCreature()
{
	UWorld* World = GetWorld();
	const UCreatureAISettings* Settings = UCreatureAISettings::Get();
	if (!World || SignatureCreature.IsValid())
	{
		return SignatureCreature.Get();
	}

	UClass* Class = Settings->SignatureCreatureClass.LoadSynchronous();
	APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!Class || !Player)
	{
		return nullptr;
	}

	FCreatureSpotQuery Query;
	Query.Center = Player->GetActorLocation();
	Query.Viewer = Player;
	Query.MinDistance = Settings->SignatureSpawnDistance.X;
	Query.MaxDistance = Settings->SignatureSpawnDistance.Y;
	Query.bMustBeHidden = true;
	Query.bHiddenByWallsOnly = true; // never pop into existence where the player could turn and see
	Query.bMustBeDark = true;
	Query.WeightBehind = 2.0f;
	Query.WeightCover = 0.5f;
	Query.WeightNearQuerier = 0.0f;

	FCreatureSpot Spot;
	if (!UCreatureSpotFinder::FindSpot(World, Query, Spot))
	{
		return nullptr;
	}

	FVector SpawnLocation = Spot.Location;
	if (const ACharacter* DefaultCharacter = Cast<ACharacter>(Class->GetDefaultObject()))
	{
		SpawnLocation.Z += DefaultCharacter->GetCapsuleComponent() ? DefaultCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	}
	const FRotator Rotation(0.0f, (Player->GetActorLocation() - SpawnLocation).Rotation().Yaw, 0.0f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	APawn* Pawn = World->SpawnActor<APawn>(Class, SpawnLocation, Rotation, Params);
	if (!Pawn)
	{
		return nullptr;
	}
	if (!Pawn->GetController())
	{
		Pawn->SpawnDefaultController();
	}

	SignatureCreature = Pawn;
	SignatureSpawnTime = World->GetTimeSeconds();
	LastSignatureTime = SignatureSpawnTime;
	World->GetTimerManager().SetTimer(SignatureLifeTimer, this, &UCreatureDirectorSubsystem::UpdateSignature, Settings->SignatureLifetime, false);

	if (UGameInstance* GameInstance = World->GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GameInstance->GetSubsystem<UGameplayEventBus>())
		{
			FEventContext Context = FEventContext::Make(CreatureAITags::Event_Threat_Spawned, Pawn, Player);
			Context.AdditionalTags.AddTag(CreatureAITags::Archetype_Signature);
			Bus->Broadcast(CreatureAITags::Event_Threat_Spawned, Context);
		}
	}
	UE_LOG(LogCreatureAI, Log, TEXT("Signature creature %s spawned %.0f cm from the player."), *Pawn->GetName(), FVector::Dist(Pawn->GetActorLocation(), Player->GetActorLocation()));
	return Pawn;
}

void UCreatureDirectorSubsystem::UpdateSignature()
{
	UWorld* World = GetWorld();
	APawn* Pawn = SignatureCreature.Get();
	if (!World || !Pawn)
	{
		SignatureCreature.Reset();
		return;
	}

	// Leaves only when nobody sees it go.
	APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0);
	if (Player && UVisibilityLibrary::GetActorViewInfo(Player, Pawn).bVisible)
	{
		World->GetTimerManager().SetTimer(SignatureLifeTimer, this, &UCreatureDirectorSubsystem::UpdateSignature, 5.0f, false);
		return;
	}

	if (AController* Controller = Pawn->GetController())
	{
		Controller->UnPossess();
		Controller->Destroy();
	}
	Pawn->Destroy();
	SignatureCreature.Reset();
}
