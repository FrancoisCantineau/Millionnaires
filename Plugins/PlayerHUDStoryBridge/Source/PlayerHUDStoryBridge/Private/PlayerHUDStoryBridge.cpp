#include "PlayerHUDStoryBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"
#include "PlayerHUDSubsystem.h"
#include "PlayerHUDTypes.h"
#include "StoryArchiveAsset.h"
#include "StorySubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDStoryBridge"

IMPLEMENT_MODULE(FDefaultModuleImpl, PlayerHUDStoryBridge)

void UPlayerHUDStoryBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UStorySubsystem* Story = Collection.InitializeDependency<UStorySubsystem>();
	Super::Initialize(Collection);
	if (Story)
	{
		Story->OnFragmentFound.AddDynamic(this, &UPlayerHUDStoryBridge::HandleFragmentFound);
		BoundStory = Story;
	}
}

void UPlayerHUDStoryBridge::Deinitialize()
{
	if (UStorySubsystem* Story = BoundStory.Get())
	{
		Story->OnFragmentFound.RemoveDynamic(this, &UPlayerHUDStoryBridge::HandleFragmentFound);
	}
	BoundStory.Reset();
	Super::Deinitialize();
}

void UPlayerHUDStoryBridge::HandleFragmentFound(FName FragmentId)
{
	const UStorySubsystem* Story = BoundStory.Get();
	const UStoryArchiveAsset* Archive = Story ? Story->GetArchive() : nullptr;
	const FStoryFragment* Fragment = Archive ? Archive->FindFragment(FragmentId) : nullptr;
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	UPlayerHUDSubsystem* HUD = World ? World->GetSubsystem<UPlayerHUDSubsystem>() : nullptr;
	if (!Fragment || !HUD || Fragment->Threads.IsEmpty())
	{
		return; // a code on a scrap of paper: nothing for the file
	}

	// One line: a question that can now be answered, else the first one this fragment is about.
	const FStoryThread* Shown = nullptr;
	bool bReady = false;
	for (const FStoryThread& Thread : Archive->Threads)
	{
		if (!Fragment->Threads.HasTagExact(Thread.Tag))
		{
			continue;
		}
		const EStoryThreadState State = Story->GetThreadState(Thread.Tag);
		if (State == EStoryThreadState::Ready)
		{
			Shown = &Thread;
			bReady = true;
			break;
		}
		if (!Shown && State != EStoryThreadState::Deduced)
		{
			Shown = &Thread;
		}
	}
	if (!Shown)
	{
		return;
	}
	FHUDNotice Notice;
	Notice.Id = TEXT("Story");
	Notice.Text = FText::Format(bReady
		? GameText::Get(TEXT("HUD.Story.Ready"), LOCTEXT("Ready", "Everything is there: {0}"))
		: GameText::Get(TEXT("HUD.Story.Found"), LOCTEXT("Found", "Added to the file: {0}")), Shown->Title);
	HUD->ShowNotice(Notice, bReady ? 7.f : 5.f);
}

#undef LOCTEXT_NAMESPACE
