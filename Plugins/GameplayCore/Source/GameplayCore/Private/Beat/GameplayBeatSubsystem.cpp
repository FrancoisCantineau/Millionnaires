#include "Beat/GameplayBeatSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

UGameplayBeatSubsystem* UGameplayBeatSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGameplayBeatSubsystem>() : nullptr;
}

float UGameplayBeatSubsystem::GetWait(const UObject* WorldContext, FName Kind, FName Asker)
{
	float WaitSeconds = 0.f;
	if (const UGameplayBeatSubsystem* Beats = Get(WorldContext))
	{
		Beats->OnAsk.Broadcast(Kind, Asker, WaitSeconds);
	}
	return FMath::Max(0.f, WaitSeconds);
}

void UGameplayBeatSubsystem::Report(const UObject* WorldContext, FName Kind, FName Asker)
{
	if (const UGameplayBeatSubsystem* Beats = Get(WorldContext))
	{
		Beats->OnBeat.Broadcast(Kind, Asker);
	}
}
