#include "Noise/GameplayNoiseSubsystem.h"

#include "Components/ActorComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Perception/AISense_Hearing.h"

UGameplayNoiseSubsystem* UGameplayNoiseSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGameplayNoiseSubsystem>() : nullptr;
}

void UGameplayNoiseSubsystem::Report(const UObject* WorldContext, FVector Location, float Loudness, AActor* Source, float MaxRange, FName Tag)
{
	UGameplayNoiseSubsystem* Noises = Get(WorldContext);
	if (!Noises || Loudness <= 0.f)
	{
		return;
	}
	if (!Source)
	{
		// The hearing sense drops a noise nobody made.
		const AActor* Maker = Cast<AActor>(WorldContext);
		if (const UActorComponent* Component = Cast<UActorComponent>(WorldContext))
		{
			Maker = Component->GetOwner();
		}
		Source = const_cast<AActor*>(Maker);
	}
	if (!Source)
	{
		return;
	}

	FGameplayNoise Noise;
	Noise.Location = Location;
	Noise.Loudness = Loudness;
	Noise.Source = Source;
	Noise.MaxRange = MaxRange;
	Noise.Tag = Tag;
	Noises->OnFilterNoise.Broadcast(Noise);
	if (Noise.Loudness <= 0.f)
	{
		return;
	}
	Noises->OnNoise.Broadcast(Noise);
	UAISense_Hearing::ReportNoiseEvent(Noises->GetWorld(), Noise.Location, Noise.Loudness, Noise.Source, Noise.MaxRange, Noise.Tag);
}
