#include "TerminalsAccessBridge.h"

#include "AccessControlTags.h"
#include "AccessLockComponent.h"
#include "AccessSubsystem.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "KeyItemFragment.h"
#include "TerminalSubsystem.h"
#include "Text/GameTextSettings.h"

#include "GameFramework/Actor.h"

#define LOCTEXT_NAMESPACE "TerminalsAccess"

namespace TerminalsAccessTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Access, "Terminal.Command.Access", "Terminal commands on the Access Lock of the linked actor.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Access_Unlock, "Terminal.Command.Access.Unlock", "Opens the Access Lock of the linked actor remotely.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Access_Lock, "Terminal.Command.Access.Lock", "Locks the Access Lock of the linked actor again.");
}

namespace TerminalsAccessPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}
}

using namespace TerminalsAccessPrivate;

// ---- Handler -----------------------------------------------------------------------------------

UTerminalAccessLockHandler::UTerminalAccessLockHandler()
{
	Commands.AddTag(TerminalsAccessTags::Terminal_Command_Access);
}

FTerminalCommandResult UTerminalAccessLockHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	UAccessLockComponent* Lock = Context.LinkedActor ? Context.LinkedActor->FindComponentByClass<UAccessLockComponent>() : nullptr;
	if (!Lock)
	{
		return FTerminalCommandResult::Fail(Txt(TEXT("Terminals.NotLinked"), LOCTEXT("NotLinked", "DEVICE NOT RESPONDING.")));
	}
	if (Context.Command.Command.MatchesTagExact(TerminalsAccessTags::Terminal_Command_Access_Lock))
	{
		if (!Lock->bRelockable)
		{
			return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsAccess.CannotLock"), LOCTEXT("CannotLock", "THIS LOCK CANNOT BE ENGAGED REMOTELY.")));
		}
		Lock->Lock();
		return FTerminalCommandResult::Ok(Txt(TEXT("Terminals.Lock.Locked"), LOCTEXT("Locked", "LOCK ENGAGED.")));
	}
	if (!Lock->IsLocked())
	{
		return FTerminalCommandResult::Ok(Txt(TEXT("TerminalsAccess.AlreadyOpen"), LOCTEXT("AlreadyOpen", "ALREADY UNLOCKED.")));
	}
	Lock->Unlock(Context.User, AccessControlTags::Access_Method_Remote);
	return FTerminalCommandResult::Ok(Txt(TEXT("Terminals.Lock.Unlocked"), LOCTEXT("Unlocked", "LOCK RELEASED.")));
}

FTerminalCommandStatus UTerminalAccessLockHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UAccessLockComponent* Lock = Context.LinkedActor ? Context.LinkedActor->FindComponentByClass<UAccessLockComponent>() : nullptr;
	if (!Lock)
	{
		return FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Offline"), LOCTEXT("Offline", "OFFLINE")), true);
	}
	return Lock->IsLocked()
		? FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Locked"), LOCTEXT("StatusLocked", "LOCKED")))
		: FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Unlocked"), LOCTEXT("StatusOpen", "OPEN")));
}

// ---- Badges ------------------------------------------------------------------------------------

bool UTerminalKeyBadgeProvider::HoldsBadge_Implementation(AActor* User, FGameplayTag Badge) const
{
	if (!User || !Badge.IsValid())
	{
		return false;
	}
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(User))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (Slot.IsEmpty())
			{
				continue;
			}
			const UKeyItemFragment* Key = Slot.ItemDef->FindFragment<UKeyItemFragment>();
			if (Key && Key->Opens(Badge))
			{
				return true;
			}
		}
	}
	return false;
}

// ---- Bridge ------------------------------------------------------------------------------------

void UTerminalsAccessBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UTerminalSubsystem* TerminalSubsystem = Collection.InitializeDependency<UTerminalSubsystem>();
	UAccessSubsystem* AccessSubsystem = Collection.InitializeDependency<UAccessSubsystem>();
	Super::Initialize(Collection);

	Terminals = TerminalSubsystem;
	Access = AccessSubsystem;
	if (TerminalSubsystem)
	{
		Handler = NewObject<UTerminalAccessLockHandler>(TerminalSubsystem);
		Provider = NewObject<UTerminalKeyBadgeProvider>(TerminalSubsystem);
		TerminalSubsystem->RegisterHandler(Handler);
		TerminalSubsystem->RegisterCredentialProvider(Provider);
	}
	if (AccessSubsystem)
	{
		AccessSubsystem->OnAccessRestored.AddDynamic(this, &UTerminalsAccessBridge::SyncKnowledge);
	}
	SyncKnowledge();
}

void UTerminalsAccessBridge::Deinitialize()
{
	if (UAccessSubsystem* AccessSubsystem = Access.Get())
	{
		AccessSubsystem->OnAccessRestored.RemoveDynamic(this, &UTerminalsAccessBridge::SyncKnowledge);
	}
	if (UTerminalSubsystem* TerminalSubsystem = Terminals.Get())
	{
		TerminalSubsystem->UnregisterHandler(Handler);
		TerminalSubsystem->UnregisterCredentialProvider(Provider);
	}
	Handler = nullptr;
	Provider = nullptr;
	Super::Deinitialize();
}

void UTerminalsAccessBridge::SyncKnowledge()
{
	UAccessSubsystem* AccessSubsystem = Access.Get();
	UTerminalSubsystem* TerminalSubsystem = Terminals.Get();
	if (!AccessSubsystem || !TerminalSubsystem)
	{
		return;
	}
	for (const FGameplayTag& Tag : AccessSubsystem->GetKnowledge())
	{
		TerminalSubsystem->Learn(Tag);
	}
}

#undef LOCTEXT_NAMESPACE
