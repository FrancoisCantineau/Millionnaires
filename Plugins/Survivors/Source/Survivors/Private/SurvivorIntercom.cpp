#include "SurvivorIntercom.h"

#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "SurvivorComponent.h"
#include "SurvivorsSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "SurvivorIntercom"

ASurvivorIntercom::ASurvivorIntercom()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
}

USurvivorComponent* ASurvivorIntercom::FindSurvivor() const
{
	if (const AActor* Actor = Survivor.Get())
	{
		if (USurvivorComponent* Found = Actor->FindComponentByClass<USurvivorComponent>())
		{
			return Found;
		}
	}
	const USurvivorsSubsystem* Survivors = USurvivorsSubsystem::Get(this);
	return (Survivors && !SurvivorId.IsNone()) ? Survivors->FindSurvivor(SurvivorId) : nullptr;
}

void ASurvivorIntercom::SetMainsPower(bool bPowered)
{
	if (bHasPower != bPowered)
	{
		bHasPower = bPowered;
		OnPowerChanged(bPowered);
	}
}

void ASurvivorIntercom::Interact_Implementation(AActor* Interactor)
{
	if (!IsWorking())
	{
		return;
	}
	if (CallSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CallSound, GetActorLocation());
	}
	if (USurvivorComponent* Found = FindSurvivor())
	{
		Found->Talk(Interactor, this);
	}
}

FText ASurvivorIntercom::GetInteractionDisplayName_Implementation() const
{
	if (!IsWorking())
	{
		return GameText::Get(TEXT("Survivors.Prompt.IntercomDead"), LOCTEXT("IntercomDead", "Intercom (no power)"));
	}
	const USurvivorComponent* Found = FindSurvivor();
	if (Found && Found->HasMet() && !Found->IsAway()
		&& Found->GetState() != ESurvivorState::Dead && Found->GetState() != ESurvivorState::Gone)
	{
		return Found->GetTalkPrompt(/*bThroughDoor*/ true);
	}
	return bIsDoor ? GameText::Get(TEXT("Survivors.Prompt.Knock"), LOCTEXT("Knock", "Knock"))
		: GameText::Get(TEXT("Survivors.Prompt.Intercom"), LOCTEXT("Intercom", "Use the intercom"));
}

#undef LOCTEXT_NAMESPACE
