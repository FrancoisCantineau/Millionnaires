#include "SabotageBoard.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "SabotageSettings.h"
#include "SabotageSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "SabotageBoard"

// ---------------------------------------------------------------------------------------------
// Board
// ---------------------------------------------------------------------------------------------

ASabotageBoard::ASabotageBoard()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	Text->SetupAttachment(Mesh);
	Text->SetWorldSize(6.f);
	Text->SetHorizontalAlignment(EHTA_Left);
	Text->SetVerticalAlignment(EVRTA_TextTop);
	Text->SetTextRenderColor(FColor(235, 230, 215));
}

void ASabotageBoard::BeginPlay()
{
	Super::BeginPlay();
	if (USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this))
	{
		Sabotage->EnsureCaseStarted();
		Sabotage->OnCaseChanged.AddDynamic(this, &ASabotageBoard::HandleCaseChanged);
	}
	Refresh();
}

void ASabotageBoard::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this))
	{
		Sabotage->OnCaseChanged.RemoveDynamic(this, &ASabotageBoard::HandleCaseChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void ASabotageBoard::HandleCaseChanged()
{
	Refresh();
}

void ASabotageBoard::Refresh()
{
	const USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this);
	if (Text && Sabotage)
	{
		Text->SetText(Sabotage->BuildBoardText());
	}
}

void ASabotageBoard::Interact_Implementation(AActor* Interactor)
{
	Refresh();
	OnBoardOpened(Interactor);
	const USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this);
	if (Sabotage && GetDefault<USabotageSettings>()->bDebugMessages && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor::White, Sabotage->BuildBoardText().ToString());
	}
}

FText ASabotageBoard::GetInteractionDisplayName_Implementation() const
{
	return GameText::Get(TEXT("Sabotage.Prompt.Board"), LOCTEXT("Board", "Look at the evidence board"));
}

// ---------------------------------------------------------------------------------------------
// Suspect card
// ---------------------------------------------------------------------------------------------

ASabotageSuspectCard::ASabotageSuspectCard()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	Text->SetupAttachment(Mesh);
	Text->SetWorldSize(5.f);
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetTextRenderColor(FColor(235, 230, 215));
}

void ASabotageSuspectCard::BeginPlay()
{
	Super::BeginPlay();
	if (USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this))
	{
		Sabotage->OnCaseChanged.AddDynamic(this, &ASabotageSuspectCard::HandleCaseChanged);
	}
	Refresh();
}

void ASabotageSuspectCard::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this))
	{
		Sabotage->OnCaseChanged.RemoveDynamic(this, &ASabotageSuspectCard::HandleCaseChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void ASabotageSuspectCard::HandleCaseChanged()
{
	Refresh();
}

void ASabotageSuspectCard::Refresh()
{
	const USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this);
	if (!Sabotage)
	{
		return;
	}
	const ESabotageSuspectStatus Status = Sabotage->GetSuspectStatus(SuspectId);
	FText Line;
	switch (Status)
	{
	case ESabotageSuspectStatus::Unknown:
		Line = LOCTEXT("Unknown", "?");
		break;
	case ESabotageSuspectStatus::Cleared:
		Line = FText::Format(LOCTEXT("ClearedLine", "{0}\n({1})"), Sabotage->GetSuspectDisplayName(SuspectId),
			GameText::Get(TEXT("Sabotage.Status.Cleared"), LOCTEXT("StatusCleared", "ruled out")));
		break;
	case ESabotageSuspectStatus::Accused:
		Line = FText::Format(LOCTEXT("AccusedLine", "{0}\n({1})"), Sabotage->GetSuspectDisplayName(SuspectId),
			GameText::Get(TEXT("Sabotage.Status.Accused"), LOCTEXT("StatusAccused", "wrongly accused")));
		break;
	case ESabotageSuspectStatus::Culprit:
		Line = FText::Format(LOCTEXT("CulpritLine", "{0}\n({1})"), Sabotage->GetSuspectDisplayName(SuspectId),
			GameText::Get(TEXT("Sabotage.Status.Culprit"), LOCTEXT("StatusCulprit", "CULPRIT")));
		break;
	default:
		Line = Sabotage->GetSuspectDisplayName(SuspectId);
		break;
	}
	if (Text)
	{
		Text->SetText(Line);
	}
	if (Status != LastStatus)
	{
		LastStatus = Status;
		OnStatusChanged(Status);
	}
}

void ASabotageSuspectCard::Interact_Implementation(AActor* Interactor)
{
	USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this);
	const ESabotageSuspectStatus Status = Sabotage ? Sabotage->GetSuspectStatus(SuspectId) : ESabotageSuspectStatus::Unknown;
	if (!Sabotage || !Sabotage->IsCaseActive() || Status == ESabotageSuspectStatus::Unknown || Status == ESabotageSuspectStatus::Accused)
	{
		return;
	}
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time > ArmedUntil)
	{
		ArmedUntil = Time + ConfirmSeconds;
		return;
	}
	ArmedUntil = -1.0;
	Sabotage->Accuse(SuspectId, Interactor);
}

FText ASabotageSuspectCard::GetInteractionDisplayName_Implementation() const
{
	const USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this);
	if (!Sabotage || !Sabotage->IsCaseActive())
	{
		return FText::GetEmpty();
	}
	const ESabotageSuspectStatus Status = Sabotage->GetSuspectStatus(SuspectId);
	if (Status == ESabotageSuspectStatus::Unknown || Status == ESabotageSuspectStatus::Accused)
	{
		return FText::GetEmpty();
	}
	const FText Name = Sabotage->GetSuspectDisplayName(SuspectId);
	const UWorld* World = GetWorld();
	if (World && World->GetTimeSeconds() <= ArmedUntil)
	{
		return FText::Format(GameText::Get(TEXT("Sabotage.Prompt.Confirm"), LOCTEXT("Confirm", "Confirm: accuse {0}")), Name);
	}
	return FText::Format(GameText::Get(TEXT("Sabotage.Prompt.Accuse"), LOCTEXT("Accuse", "Accuse {0}")), Name);
}

#undef LOCTEXT_NAMESPACE
