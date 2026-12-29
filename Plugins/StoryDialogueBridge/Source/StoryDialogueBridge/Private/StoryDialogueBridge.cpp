#include "StoryDialogueBridge.h"

#include "Comms/CommsSubsystem.h"
#include "DialogueSpeaker.h"
#include "Engine/GameInstance.h"
#include "Modules/ModuleManager.h"
#include "StoryArchiveAsset.h"
#include "StorySubsystem.h"
#include "StoryVoicesSettings.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, StoryDialogueBridge)

void UStoryDialogueBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UStorySubsystem* Story = Collection.InitializeDependency<UStorySubsystem>();
	Super::Initialize(Collection);
	if (Story)
	{
		PresentedHandle = Story->OnFragmentPresented.AddUObject(this, &UStoryDialogueBridge::HandlePresented);
		BoundStory = Story;
	}
}

void UStoryDialogueBridge::Deinitialize()
{
	if (UStorySubsystem* Story = BoundStory.Get())
	{
		Story->OnFragmentPresented.Remove(PresentedHandle);
	}
	BoundStory.Reset();
	Super::Deinitialize();
}

void UStoryDialogueBridge::HandlePresented(const FStoryFragment& Fragment)
{
	const UGameInstance* GameInstance = GetGameInstance();
	UCommsSubsystem* Radio = GameInstance ? UCommsSubsystem::Get(GameInstance->GetWorld()) : nullptr;
	if (!Radio)
	{
		return;
	}
	const UStoryVoicesSettings* Settings = GetDefault<UStoryVoicesSettings>();
	for (const FStorySpokenLine& Line : Fragment.Spoken)
	{
		FCommsMessage Message;
		Message.Text = Line.Text;
		Message.Priority = Settings->Priority;
		Message.MaxWaitSeconds = Settings->MaxWaitSeconds;
		if (const FStoryRadioVoice* Voice = Settings->Voices.Find(Line.Speaker))
		{
			Message.Speaker = Voice->Speaker.LoadSynchronous();
			if (!Voice->Channel.IsNone())
			{
				Message.Channel = FGameplayTag::RequestGameplayTag(Voice->Channel, /*ErrorIfNotFound*/ false);
			}
		}
		Radio->QueueMessage(Message);
	}
}
