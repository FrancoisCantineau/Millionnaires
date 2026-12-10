#include "SabotageClue.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "SabotageCase.h"
#include "SabotageSettings.h"
#include "SabotageSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "SabotageClue"

ASabotageClue::ASabotageClue()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Mesh->SetSimulatePhysics(false);
}

void ASabotageClue::Setup(FName InClueId, const FGameplayTag& InTrait)
{
	ClueId = InClueId;
	Trait = InTrait;
	const USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this);
	const USabotageCase* Case = Sabotage ? Sabotage->GetCase() : nullptr;
	if (const FSabotageTraitInfo* Info = Case ? Case->FindTraitInfo(Trait) : nullptr)
	{
		Title = Info->ClueTitle;
		Description = Info->ClueDescription;
		if (!Info->ClueMesh.IsNull())
		{
			if (UStaticMesh* ClueMesh = Info->ClueMesh.LoadSynchronous())
			{
				Mesh->SetStaticMesh(ClueMesh);
			}
		}
	}
}

void ASabotageClue::Interact_Implementation(AActor* Interactor)
{
	if (GetDefault<USabotageSettings>()->bDebugMessages && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::White, FString::Printf(TEXT("%s\n%s"), *Title.ToString(), *Description.ToString()));
	}
	OnExamined(Interactor);
	if (USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this))
	{
		Sabotage->ExamineClue(ClueId, Interactor);
	}
	if (bTakenWhenExamined)
	{
		Destroy();
	}
}

FText ASabotageClue::GetInteractionDisplayName_Implementation() const
{
	const FText Name = Title.IsEmpty() ? GameText::Get(TEXT("Sabotage.DefaultClueName"), LOCTEXT("DefaultName", "something odd")) : Title;
	return FText::Format(GameText::Get(TEXT("Sabotage.Prompt.Examine"), LOCTEXT("Examine", "Examine {0}")), Name);
}

#undef LOCTEXT_NAMESPACE
