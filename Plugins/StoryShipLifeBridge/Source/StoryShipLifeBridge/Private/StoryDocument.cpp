#include "StoryDocument.h"

#include "StoryArchiveAsset.h"
#include "StoryReaderSubsystem.h"
#include "StorySubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "StoryDocument"

void AStoryDocument::BeginPlay()
{
	Super::BeginPlay();
	const UStorySubsystem* Story = UStorySubsystem::Get(this);
	const UStoryArchiveAsset* Archive = Story ? Story->GetArchive() : nullptr;
	const FStoryFragment* Fragment = Archive ? Archive->FindFragment(FragmentId) : nullptr;
	if (!Fragment)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no story fragment \"%s\""), *GetName(), *FragmentId.ToString());
		return;
	}
	DocumentId = Fragment->Id;
	Title = Fragment->Title;
	Author = Fragment->Author;
	Body = Fragment->Body;
	KnowledgeTags = Fragment->Teaches;
	bHeard = Fragment->Kind == EStoryFragmentKind::Recorder;
}

FText AStoryDocument::GetInteractionDisplayName_Implementation() const
{
	if (Voice)
	{
		return Super::GetInteractionDisplayName_Implementation();
	}
	const UStoryReaderSubsystem* Reader = UStoryReaderSubsystem::Get(this);
	if (Reader && Reader->IsReading(this))
	{
		return GameText::Get(TEXT("Story.Prompt.PutDown"), LOCTEXT("PutDown", "Put down"));
	}
	return bHeard
		? FText::Format(GameText::Get(TEXT("Story.Prompt.Listen"), LOCTEXT("Listen", "Listen: {0}")), Title)
		: FText::Format(GameText::Get(TEXT("Story.Prompt.Read"), LOCTEXT("Read", "Read: {0}")), Title);
}

#undef LOCTEXT_NAMESPACE
