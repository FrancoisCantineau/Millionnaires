#include "CreaturePerceptionLibrary.h"
#include "LightSenseLibrary.h"

#include "Components/LightComponent.h"
#include "GameFramework/Actor.h"

bool UCreaturePerceptionLibrary::IsCreatureNoticeable(const FActorViewInfo& View, float CreatureIlluminance, const FCreatureSenses& Senses)
{
	if (!View.bVisible || View.VisibleFraction + KINDA_SMALL_NUMBER < Senses.MinVisibleFraction)
	{
		return false;
	}
	if (Senses.MaxNoticeDistance > 0.0f && View.Distance > Senses.MaxNoticeDistance)
	{
		return false;
	}
	return CreatureIlluminance >= Senses.NoticeIlluminance || View.Distance <= Senses.NoticeDistanceInDark;
}

bool UCreaturePerceptionLibrary::IsCreatureSeenByPlayer(AActor* Creature, AActor* Player, const FCreatureSenses& Senses)
{
	if (!Creature || !Player)
	{
		return false;
	}
	const FActorViewInfo View = UVisibilityLibrary::GetActorViewInfo(Player, Creature, Senses.MaxNoticeDistance);
	if (!View.bVisible)
	{
		return false;
	}
	const float Lux = ULightSenseLibrary::GetActorIlluminance(Creature, Creature);
	return IsCreatureNoticeable(View, Lux, Senses);
}

bool UCreaturePerceptionLibrary::DoesActorCarryLight(const AActor* Actor)
{
	if (!Actor)
	{
		return false;
	}
	TInlineComponentArray<ULightComponent*> Lights(Actor);
	for (const ULightComponent* Light : Lights)
	{
		if (Light && Light->IsVisible() && Light->bAffectsWorld && Light->Intensity > 0.0f)
		{
			return true;
		}
	}
	return false;
}
