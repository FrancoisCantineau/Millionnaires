#include "TerminalSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"
#include "TerminalActor.h"
#include "TerminalBuiltinHandlers.h"
#include "TerminalCommandHandler.h"
#include "TerminalSettings.h"
#include "TerminalTags.h"
#include "TerminalsLog.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "Terminals"

void UTerminalSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Terminals"), this);
	}

	// Knowledge comes from the whole game (notes, voice logs, crewmates) through the bus. The tag
	// belongs to another plugin: looked up by name, harmless if it does not exist.
	KnowledgeEventTag = FGameplayTag::RequestGameplayTag(UTerminalSettings::Get()->KnowledgeEventTag, false);
	if (Bus && KnowledgeEventTag.IsValid())
	{
		TWeakObjectPtr<UTerminalSubsystem> WeakThis(this);
		KnowledgeHandle = Bus->SubscribeNative(KnowledgeEventTag, this, [WeakThis](const FEventContext& Context)
		{
			if (UTerminalSubsystem* Self = WeakThis.Get())
			{
				Self->HandleKnowledgeEvent(Context);
			}
		});
	}

	RegisterBuiltinHandlers();
	CreateConfiguredExtensions();
}

void UTerminalSubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			if (KnowledgeEventTag.IsValid())
			{
				Bus->Unsubscribe(KnowledgeEventTag, KnowledgeHandle);
			}
		}
	}
	Handlers.Reset();
	CredentialProviders.Reset();
	Terminals.Reset();
	Super::Deinitialize();
}

UTerminalSubsystem* UTerminalSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UTerminalSubsystem>() : nullptr;
}

void UTerminalSubsystem::RegisterBuiltinHandlers()
{
	RegisterHandler(NewObject<UTerminalLockHandler>(this));
	RegisterHandler(NewObject<UTerminalFunctionHandler>(this));
	RegisterHandler(NewObject<UTerminalEventHandler>(this));
}

void UTerminalSubsystem::CreateConfiguredExtensions()
{
	const UTerminalSettings* Settings = UTerminalSettings::Get();
	for (const TSoftClassPtr<UTerminalCommandHandler>& SoftClass : Settings->HandlerClasses)
	{
		if (UClass* Class = SoftClass.LoadSynchronous())
		{
			if (!Class->HasAnyClassFlags(CLASS_Abstract))
			{
				RegisterHandler(NewObject<UTerminalCommandHandler>(this, Class));
			}
		}
	}
	for (const TSoftClassPtr<UTerminalCredentialProvider>& SoftClass : Settings->CredentialProviderClasses)
	{
		if (UClass* Class = SoftClass.LoadSynchronous())
		{
			if (!Class->HasAnyClassFlags(CLASS_Abstract))
			{
				RegisterCredentialProvider(NewObject<UTerminalCredentialProvider>(this, Class));
			}
		}
	}
}

// ---- Handlers ----------------------------------------------------------------------------------

void UTerminalSubsystem::RegisterHandler(UTerminalCommandHandler* Handler)
{
	if (Handler)
	{
		Handlers.AddUnique(Handler);
	}
}

void UTerminalSubsystem::UnregisterHandler(UTerminalCommandHandler* Handler)
{
	Handlers.Remove(Handler);
}

void UTerminalSubsystem::RegisterCredentialProvider(UTerminalCredentialProvider* Provider)
{
	if (Provider)
	{
		CredentialProviders.AddUnique(Provider);
	}
}

void UTerminalSubsystem::UnregisterCredentialProvider(UTerminalCredentialProvider* Provider)
{
	CredentialProviders.Remove(Provider);
}

UTerminalCommandHandler* UTerminalSubsystem::FindHandler(const FGameplayTag& Command) const
{
	UTerminalCommandHandler* Best = nullptr;
	int32 BestDepth = -1;
	// Last registered wins on a tie: a game's own handler can replace a bridge's.
	for (UTerminalCommandHandler* Handler : Handlers)
	{
		const int32 Depth = Handler ? Handler->GetMatchDepth(Command) : -1;
		if (Depth >= 0 && Depth >= BestDepth)
		{
			Best = Handler;
			BestDepth = Depth;
		}
	}
	return Best;
}

FTerminalCommandResult UTerminalSubsystem::ExecuteCommand(const FTerminalCommandContext& Context)
{
	FTerminalCommandResult Result;
	UTerminalCommandHandler* Handler = FindHandler(Context.Command.Command);
	if (Handler)
	{
		Result = Handler->Execute(Context);
	}
	else
	{
		Result = FTerminalCommandResult::Ok(GameText::Get(TEXT("Terminals.Sent"), LOCTEXT("Sent", "COMMAND SENT.")));
		UE_LOG(LogTerminals, Log, TEXT("[Terminals] No handler for %s: only published on the bus."), *Context.Command.Command.ToString());
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			FGameplayTagContainer Tags;
			Tags.AddTag(Context.Command.Command);
			if (Context.Command.Target.IsValid()) { Tags.AddTag(Context.Command.Target); }
			if (Context.Command.TargetB.IsValid()) { Tags.AddTag(Context.Command.TargetB); }
			Bus->PublishEventWithDetails(TerminalTags::Event_Terminal_Command, Context.Terminal, Tags, Result.bSuccess ? 1.f : 0.f,
				Context.Command.Link, Context.User);
		}
	}
	return Result;
}

FTerminalCommandStatus UTerminalSubsystem::GetCommandStatus(const FTerminalCommandContext& Context) const
{
	const UTerminalCommandHandler* Handler = FindHandler(Context.Command.Command);
	return Handler ? Handler->GetStatus(Context) : FTerminalCommandStatus();
}

TArray<FTerminalEntry> UTerminalSubsystem::GetListEntries(const FTerminalCommandContext& Context) const
{
	const UTerminalCommandHandler* Handler = FindHandler(Context.Command.Command);
	return Handler ? Handler->GetListEntries(Context) : TArray<FTerminalEntry>();
}

bool UTerminalSubsystem::HoldsBadge(AActor* User, const FGameplayTag& Badge) const
{
	if (!User || !Badge.IsValid())
	{
		return false;
	}
	for (const UTerminalCredentialProvider* Provider : CredentialProviders)
	{
		if (Provider && Provider->HoldsBadge(User, Badge))
		{
			return true;
		}
	}
	return false;
}

// ---- Knowledge ---------------------------------------------------------------------------------

void UTerminalSubsystem::HandleKnowledgeEvent(const FEventContext& Context)
{
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		Learn(Tag);
	}
}

void UTerminalSubsystem::Learn(FGameplayTag Knowledge)
{
	if (!Knowledge.IsValid() || KnownTags.HasTagExact(Knowledge))
	{
		return;
	}
	KnownTags.AddTag(Knowledge);
	OnKnowledgeLearned.Broadcast(Knowledge);
}

void UTerminalSubsystem::Teach(const FGameplayTagContainer& Knowledge, AActor* Sender)
{
	FGameplayTagContainer New;
	for (const FGameplayTag& Tag : Knowledge)
	{
		if (!KnownTags.HasTagExact(Tag))
		{
			New.AddTag(Tag);
		}
	}
	if (New.IsEmpty())
	{
		return;
	}
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (Bus && KnowledgeEventTag.IsValid())
	{
		// Comes back through HandleKnowledgeEvent: learned here and by every other listener.
		Bus->PublishEventWithDetails(KnowledgeEventTag, Sender, New, 0.f, NAME_None, Sender);
	}
	for (const FGameplayTag& Tag : New)
	{
		Learn(Tag);
	}
}

// ---- Locks, documents, sessions ----------------------------------------------------------------

void UTerminalSubsystem::MarkLockOpen(FName LockId)
{
	if (!LockId.IsNone())
	{
		UnlockedLocks.Add(LockId);
	}
}

void UTerminalSubsystem::MarkDocumentRead(FName DocumentKey)
{
	if (!DocumentKey.IsNone())
	{
		ReadDocuments.Add(DocumentKey);
	}
}

int32 UTerminalSubsystem::AddFailedAttempt(FName LockId)
{
	int32& Count = FailedAttempts.FindOrAdd(LockId);
	return ++Count;
}

void UTerminalSubsystem::SetSessionAccount(FName TerminalId, FName AccountId)
{
	if (AccountId.IsNone())
	{
		Sessions.Remove(TerminalId);
	}
	else
	{
		Sessions.Add(TerminalId, AccountId);
	}
}

bool UTerminalSubsystem::GetValue(FName Key, int32& OutValue) const
{
	if (const int32* Found = Values.Find(Key))
	{
		OutValue = *Found;
		return true;
	}
	OutValue = 0;
	return false;
}

// ---- Placed terminals --------------------------------------------------------------------------

void UTerminalSubsystem::RegisterTerminal(ATerminalActor* Terminal)
{
	Terminals.RemoveAll([](const TWeakObjectPtr<ATerminalActor>& Weak) { return !Weak.IsValid(); });
	if (Terminal)
	{
		Terminals.AddUnique(Terminal);
		OnTerminalRegistered.Broadcast(Terminal);
	}
}

void UTerminalSubsystem::UnregisterTerminal(ATerminalActor* Terminal)
{
	Terminals.Remove(Terminal);
}

TArray<ATerminalActor*> UTerminalSubsystem::GetTerminals() const
{
	TArray<ATerminalActor*> Out;
	for (const TWeakObjectPtr<ATerminalActor>& Weak : Terminals)
	{
		if (ATerminalActor* Terminal = Weak.Get())
		{
			Out.Add(Terminal);
		}
	}
	return Out;
}

void UTerminalSubsystem::ResetTerminals()
{
	UnlockedLocks.Reset();
	ReadDocuments.Reset();
	KnownTags.Reset();
	Values.Reset();
	Texts.Reset();
	Sessions.Reset();
	FailedAttempts.Reset();
	LockoutEnds.Reset();
	OnRestored.Broadcast();
}

// ---- Save --------------------------------------------------------------------------------------

FInstancedStruct UTerminalSubsystem::CaptureState_Implementation() const
{
	FTerminalSaveData Data;
	Data.UnlockedLocks = UnlockedLocks.Array();
	Data.ReadDocuments = ReadDocuments.Array();
	Data.Knowledge = KnownTags;
	Data.Values = Values;
	Data.Texts = Texts;
	Data.Sessions = Sessions;
	return FInstancedStruct::Make(Data);
}

void UTerminalSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FTerminalSaveData* Data = InState.GetPtr<FTerminalSaveData>())
	{
		UnlockedLocks = TSet<FName>(Data->UnlockedLocks);
		ReadDocuments = TSet<FName>(Data->ReadDocuments);
		KnownTags = Data->Knowledge;
		Values = Data->Values;
		Texts = Data->Texts;
		Sessions = Data->Sessions;
		FailedAttempts.Reset();
		LockoutEnds.Reset();
		OnRestored.Broadcast();
	}
}

#undef LOCTEXT_NAMESPACE
