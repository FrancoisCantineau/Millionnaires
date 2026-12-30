#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayBeatSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnAskGameplayBeat, FName /*Kind*/, FName /*Asker*/, float& /*WaitSeconds*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGameplayBeat, FName /*Kind*/, FName /*Asker*/);

/**
 * "May I strike now?" Whatever is about to happen to the player on its own (a breakdown, a creature
 * showing itself, a call, a sound in the dark) asks here first, so that one place can keep things from
 * all happening at once. Nobody listening = the answer is always yes.
 *
 *   const float Wait = UGameplayBeatSubsystem::GetWait(this, TEXT("Problem"), TEXT("RandomIncident"));
 *   if (Wait > 0.f) { try again in Wait seconds }
 *   else if (it happened) { UGameplayBeatSubsystem::Report(this, TEXT("Problem"), TEXT("RandomIncident")); }
 *
 * Only for things that come by themselves. What the player causes, or left to get worse, never asks.
 *
 * Kinds used so far: Problem (something breaks), Reveal (a creature shows itself), Spawn (a creature
 * arrives), Apex (the rare one takes a body), Call (somebody calls), Omen (a scare sound), Life (a small
 * event of the place). A game adds its own.
 */
UCLASS()
class GAMEPLAYCORE_API UGameplayBeatSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGameplayBeatSubsystem* Get(const UObject* WorldContext);

	/** Real seconds to wait before asking again, 0 = go. Asker tells apart those who ask for the same kind. */
	UFUNCTION(BlueprintCallable, Category = "Beat", meta = (WorldContext = "WorldContext"))
	static float GetWait(const UObject* WorldContext, FName Kind, FName Asker = NAME_None);

	/** It happened. */
	UFUNCTION(BlueprintCallable, Category = "Beat", meta = (WorldContext = "WorldContext"))
	static void Report(const UObject* WorldContext, FName Kind, FName Asker = NAME_None);

	/** Raise WaitSeconds to hold a beat back. Never lower it. */
	FOnAskGameplayBeat OnAsk;

	FOnGameplayBeat OnBeat;
};
