#include "ShortcutsDialogueBridge.h"

#include "Comms/CommsSubsystem.h"
#include "DialogueSpeaker.h"
#include "Engine/GameInstance.h"
#include "Modules/ModuleManager.h"
#include "ShortcutNetworkDefinition.h"
#include "ShortcutSubsystem.h"
#include "ShortcutVoicesSettings.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, ShortcutsDialogueBridge)

void UShortcutsDialogueBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UShortcutSubsystem* Shortcuts = Collection.InitializeDependency<UShortcutSubsystem>();
	Super::Initialize(Collection);
	if (Shortcuts)
	{
		Shortcuts->OnShortcutUnlocked.AddDynamic(this, &UShortcutsDialogueBridge::HandleShortcutUnlocked);
		BoundShortcuts = Shortcuts;
	}
}

void UShortcutsDialogueBridge::Deinitialize()
{
	if (UShortcutSubsystem* Shortcuts = BoundShortcuts.Get())
	{
		Shortcuts->OnShortcutUnlocked.RemoveDynamic(this, &UShortcutsDialogueBridge::HandleShortcutUnlocked);
	}
	BoundShortcuts.Reset();
	Super::Deinitialize();
}

void UShortcutsDialogueBridge::HandleShortcutUnlocked(FGameplayTag ShortcutTag)
{
	const UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	const UShortcutNetworkDefinition* Network = Shortcuts ? Shortcuts->GetNetwork() : nullptr;
	const FShortcutDef* Def = Network ? Network->FindShortcut(ShortcutTag) : nullptr;
	const UGameInstance* GameInstance = GetGameInstance();
	UCommsSubsystem* Radio = GameInstance ? UCommsSubsystem::Get(GameInstance->GetWorld()) : nullptr;
	if (!Def || Def->OpenedLine.IsEmpty() || !Radio)
	{
		return;
	}
	const UShortcutVoicesSettings* Settings = GetDefault<UShortcutVoicesSettings>();
	FCommsMessage Message;
	Message.Text = Def->OpenedLine;
	Message.Priority = Settings->Priority;
	Message.MaxWaitSeconds = Settings->MaxWaitSeconds;
	if (const FShortcutRadioVoice* Voice = Settings->Voices.Find(Def->Speaker))
	{
		Message.Speaker = Voice->Speaker.LoadSynchronous();
		if (!Voice->Channel.IsNone())
		{
			Message.Channel = FGameplayTag::RequestGameplayTag(Voice->Channel, /*ErrorIfNotFound*/ false);
		}
	}
	Radio->QueueMessage(Message);
}
