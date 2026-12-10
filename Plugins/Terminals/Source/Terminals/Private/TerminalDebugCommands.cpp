// Console commands to test terminals.
//   terminal.list                       placed terminals, power, user, page, logged-in account
//   terminal.learn <tag>                teaches a knowledge (a password's Code Knowledge...)
//   terminal.unlock <lock id>           opens a protected folder / file for good
//   terminal.power <terminal id|all> <on|off>
//   terminal.signal <terminal id|all> <0..1>   interference
//   terminal.reset                      forgets every opened folder, read file, knowledge, session

#include "TerminalActor.h"
#include "TerminalSession.h"
#include "TerminalSubsystem.h"
#include "TerminalsLog.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace TerminalDebug
{
	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Orange, Message);
		}
		UE_LOG(LogTerminals, Log, TEXT("[Terminals] %s"), *Message);
	}

	static TArray<ATerminalActor*> Find(UWorld* World, const FString& Id)
	{
		TArray<ATerminalActor*> Out;
		UTerminalSubsystem* Subsystem = UTerminalSubsystem::Get(World);
		if (!Subsystem)
		{
			return Out;
		}
		for (ATerminalActor* Terminal : Subsystem->GetTerminals())
		{
			if (Id.Equals(TEXT("all"), ESearchCase::IgnoreCase) || Terminal->GetTerminalId().ToString().Equals(Id, ESearchCase::IgnoreCase))
			{
				Out.Add(Terminal);
			}
		}
		return Out;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GTerminalListCmd(
	TEXT("terminal.list"),
	TEXT("terminal.list: placed terminals, power, user, page and account."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UTerminalSubsystem* Subsystem = UTerminalSubsystem::Get(World);
		if (!Subsystem)
		{
			return;
		}
		const TArray<ATerminalActor*> Terminals = Subsystem->GetTerminals();
		TerminalDebug::Print(FString::Printf(TEXT("%d terminal(s), %d knowledge tag(s)"), Terminals.Num(), Subsystem->GetKnowledge().Num()));
		for (const ATerminalActor* Terminal : Terminals)
		{
			const UTerminalSession* Session = Terminal->GetSession();
			TerminalDebug::Print(FString::Printf(TEXT("  %s %s user=%s mode=%s page=%s account=%s"),
				*Terminal->GetTerminalId().ToString(), Terminal->IsPowered() ? TEXT("ON") : TEXT("OFF"),
				Terminal->GetUser() ? *Terminal->GetUser()->GetName() : TEXT("-"),
				Session ? *UEnum::GetValueAsString(Session->GetMode()) : TEXT("-"),
				Session ? *Session->GetCurrentPageId().ToString() : TEXT("-"),
				Session ? *Session->GetAccountId().ToString() : TEXT("-")));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GTerminalLearnCmd(
	TEXT("terminal.learn"),
	TEXT("terminal.learn <tag>: teaches a knowledge (published on the bus, locks learn it too)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UTerminalSubsystem* Subsystem = UTerminalSubsystem::Get(World);
		const FGameplayTag Tag = Args.Num() > 0 ? FGameplayTag::RequestGameplayTag(FName(*Args[0]), false) : FGameplayTag();
		if (!Subsystem || !Tag.IsValid())
		{
			TerminalDebug::Print(TEXT("Usage: terminal.learn <existing gameplay tag>"));
			return;
		}
		Subsystem->Teach(FGameplayTagContainer(Tag), nullptr);
		TerminalDebug::Print(FString::Printf(TEXT("Learned %s"), *Tag.ToString()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GTerminalUnlockCmd(
	TEXT("terminal.unlock"),
	TEXT("terminal.unlock <lock id>: opens a protected folder / file / command for good (ids: <terminal id>.page.<page>, <terminal id>.doc.<document>, or the Lock Id)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UTerminalSubsystem* Subsystem = UTerminalSubsystem::Get(World);
		if (!Subsystem || Args.Num() < 1)
		{
			TerminalDebug::Print(TEXT("Usage: terminal.unlock <lock id>"));
			return;
		}
		Subsystem->MarkLockOpen(FName(*Args[0]));
		TerminalDebug::Print(FString::Printf(TEXT("Lock %s open"), *Args[0]));
	}));

static FAutoConsoleCommandWithWorldAndArgs GTerminalPowerCmd(
	TEXT("terminal.power"),
	TEXT("terminal.power <terminal id | all> <on | off>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2)
		{
			TerminalDebug::Print(TEXT("Usage: terminal.power <terminal id | all> <on | off>"));
			return;
		}
		const bool bOn = Args[1].Equals(TEXT("on"), ESearchCase::IgnoreCase) || Args[1] == TEXT("1");
		for (ATerminalActor* Terminal : TerminalDebug::Find(World, Args[0]))
		{
			Terminal->SetPowered(bOn);
			TerminalDebug::Print(FString::Printf(TEXT("%s %s"), *Terminal->GetTerminalId().ToString(), bOn ? TEXT("ON") : TEXT("OFF")));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GTerminalSignalCmd(
	TEXT("terminal.signal"),
	TEXT("terminal.signal <terminal id | all> <0..1>: interference (1 = clean)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2)
		{
			TerminalDebug::Print(TEXT("Usage: terminal.signal <terminal id | all> <0..1>"));
			return;
		}
		const float Quality = FCString::Atof(*Args[1]);
		for (ATerminalActor* Terminal : TerminalDebug::Find(World, Args[0]))
		{
			Terminal->SetSignalQuality(Quality);
			TerminalDebug::Print(FString::Printf(TEXT("%s signal %.2f"), *Terminal->GetTerminalId().ToString(), Quality));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GTerminalResetCmd(
	TEXT("terminal.reset"),
	TEXT("terminal.reset: forgets opened folders, read files, knowledge, sessions and bridge values."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UTerminalSubsystem* Subsystem = UTerminalSubsystem::Get(World))
		{
			Subsystem->ResetTerminals();
			TerminalDebug::Print(TEXT("Terminals reset."));
		}
	}));

#endif
