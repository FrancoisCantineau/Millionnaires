#include "StoryReaderSubsystem.h"

#include "Core/GameplayEventContext.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "StoryArchiveAsset.h"
#include "StoryArchiveSettings.h"
#include "StorySubsystem.h"

UStoryReaderSubsystem* UStoryReaderSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UStoryReaderSubsystem>() : nullptr;
}

bool UStoryReaderSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStoryReaderSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!GameInstance)
	{
		return;
	}
	if (UStorySubsystem* Story = GameInstance->GetSubsystem<UStorySubsystem>())
	{
		PresentedHandle = Story->OnFragmentPresented.AddUObject(this, &UStoryReaderSubsystem::HandlePresented);
	}
	if (UGameplayEventBus* Bus = GameInstance->GetSubsystem<UGameplayEventBus>())
	{
		for (const FName& EventName : GetDefault<UStoryArchiveSettings>()->CloseEvents)
		{
			const FGameplayTag EventTag = FGameplayTag::RequestGameplayTag(EventName, /*ErrorIfNotFound*/ false);
			if (EventTag.IsValid())
			{
				Subscriptions.Emplace(EventTag, Bus->SubscribeNative(EventTag, this, [this](const FEventContext&) { ClosePage(); }));
			}
		}
	}
}

void UStoryReaderSubsystem::Deinitialize()
{
	ClosePage();
	if (const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UStorySubsystem* Story = GameInstance->GetSubsystem<UStorySubsystem>())
		{
			Story->OnFragmentPresented.Remove(PresentedHandle);
		}
		if (UGameplayEventBus* Bus = GameInstance->GetSubsystem<UGameplayEventBus>())
		{
			for (const TPair<FGameplayTag, FDelegateHandle>& Subscription : Subscriptions)
			{
				Bus->Unsubscribe(Subscription.Key, Subscription.Value);
			}
		}
	}
	Subscriptions.Reset();
	Super::Deinitialize();
}

TStatId UStoryReaderSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UStoryReaderSubsystem, STATGROUP_Tickables);
}

void UStoryReaderSubsystem::HandlePresented(const FStoryFragment& Fragment)
{
	// What is heard is not a page: it can be read again in the file.
	if (Fragment.Spoken.Num() > 0 || !GetDefault<UStoryArchiveSettings>()->bShowNoticedPages)
	{
		return;
	}
	FStoryPage Page;
	Page.Title = Fragment.Title;
	Page.Author = Fragment.Author;
	Page.Date = Fragment.Date;
	Page.Body = Fragment.Body;
	Page.bNoticed = Fragment.Kind == EStoryFragmentKind::Seen;
	ShowPage(Page, nullptr);
}

void UStoryReaderSubsystem::ShowPage(const FStoryPage& Page, AActor* Source)
{
	ClosePage();
	const UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Reader = PC ? PC->GetPawn() : nullptr;
	if (!Reader)
	{
		return;
	}
	const UStoryArchiveSettings* Settings = GetDefault<UStoryArchiveSettings>();
	UClass* PageClass = Settings->PageClass.LoadSynchronous();
	Widget = CreateWidget<UStoryPageWidget>(PC, PageClass ? PageClass : UStoryPageWidget::StaticClass());
	if (!Widget)
	{
		return;
	}
	Widget->SetPage(Page);
	Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
	Widget->AddToViewport(Settings->ZOrder);

	PageSource = Source;
	OpenedAt = Reader->GetActorLocation();
	SecondsLeft = Source ? -1.f : Settings->NoticedSeconds + Page.Body.ToString().Len() / FMath::Max(1.f, Settings->LettersPerSecond);
}

void UStoryReaderSubsystem::ClosePage()
{
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	PageSource.Reset();
	SecondsLeft = -1.f;
}

void UStoryReaderSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Widget)
	{
		return;
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Reader = PC ? PC->GetPawn() : nullptr;
	if (!Reader)
	{
		ClosePage();
		return;
	}
	const UStoryArchiveSettings* Settings = GetDefault<UStoryArchiveSettings>();
	const bool bByItself = SecondsLeft >= 0.f;
	const float Limit = bByItself ? Settings->NoticedCloseDistance : Settings->CloseDistance;
	// Measured from where the reader stood: a big or high object does not close its own page.
	bool bClose = FVector::DistSquared(Reader->GetActorLocation(), OpenedAt) > FMath::Square(Limit) || (!bByItself && !PageSource.IsValid());
	if (bByItself)
	{
		SecondsLeft = FMath::Max(0.f, SecondsLeft - DeltaTime);
		bClose |= SecondsLeft <= 0.f;
	}
	if (bClose)
	{
		ClosePage();
	}
}
