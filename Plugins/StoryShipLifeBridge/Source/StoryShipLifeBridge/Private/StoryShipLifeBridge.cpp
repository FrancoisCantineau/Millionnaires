#include "StoryShipLifeBridge.h"

#include "Modules/ModuleManager.h"
#include "ReadableDocument.h"
#include "ShipLifeSubsystem.h"
#include "StoryArchiveAsset.h"
#include "StoryReaderSubsystem.h"
#include "StorySubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "StoryShipLifeBridge"

IMPLEMENT_MODULE(FDefaultModuleImpl, StoryShipLifeBridge)

void UStoryShipLifeBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UShipLifeSubsystem* ShipLife = Collection.InitializeDependency<UShipLifeSubsystem>();
	Super::Initialize(Collection);
	if (ShipLife)
	{
		ShipLife->OnDocumentOpened.AddDynamic(this, &UStoryShipLifeBridge::HandleDocumentOpened);
		BoundShipLife = ShipLife;
	}
}

void UStoryShipLifeBridge::Deinitialize()
{
	if (UShipLifeSubsystem* ShipLife = BoundShipLife.Get())
	{
		ShipLife->OnDocumentOpened.RemoveDynamic(this, &UStoryShipLifeBridge::HandleDocumentOpened);
	}
	BoundShipLife.Reset();
	Super::Deinitialize();
}

void UStoryShipLifeBridge::HandleDocumentOpened(AReadableDocument* Document)
{
	UStoryReaderSubsystem* Reader = UStoryReaderSubsystem::Get(Document);
	if (!Reader)
	{
		return;
	}
	// A recording is started and stopped by the object itself: its page stays until the player leaves.
	if (Reader->IsReading(Document) && !Document->Voice)
	{
		Reader->ClosePage();
		return;
	}
	FStoryPage Page;
	Page.Title = Document->Title;
	Page.Author = Document->Author;
	Page.Body = Document->Body;
	Page.Footer = GameText::Get(TEXT("Story.Page.Footer"), LOCTEXT("Footer", "Walk away, or use it again, to put it down"));
	const UStorySubsystem* Story = UStorySubsystem::Get(Document);
	const UStoryArchiveAsset* Archive = Story ? Story->GetArchive() : nullptr;
	if (const FStoryFragment* Fragment = Archive ? Archive->FindFragment(Document->GetDocumentId()) : nullptr)
	{
		Page.Date = Fragment->Date;
	}
	Reader->ShowPage(Page, Document);
}

#undef LOCTEXT_NAMESPACE
