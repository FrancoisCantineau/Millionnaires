#include "PacingDirectorSubsystem.h"

#include "Beat/GameplayBeatSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "PacingSettings.h"
#include "PacingTags.h"

DEFINE_LOG_CATEGORY_STATIC(LogPacing, Log, All);

bool UPacingDirectorSubsystem::bDebugDraw = false;

namespace PacingDirectorPrivate
{
	constexpr int32 MaxHistory = 80;

	const TCHAR* PhaseName(EPacingPhase Phase)
	{
		switch (Phase)
		{
		case EPacingPhase::Rising: return TEXT("rising");
		case EPacingPhase::Crest:  return TEXT("crest");
		default:                   return TEXT("calm");
		}
	}

	FName HeldKey(FName Kind, FName Asker)
	{
		return Asker.IsNone() ? Kind : FName(*FString::Printf(TEXT("%s (%s)"), *Kind.ToString(), *Asker.ToString()));
	}

	FAutoConsoleCommandWithWorldAndArgs OnCommand(
		TEXT("pacing.on"),
		TEXT("Starts or stops the pacing, to compare. Usage: pacing.on 0|1"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPacingDirectorSubsystem* Director = UPacingDirectorSubsystem::Get(World))
			{
				Director->SetEnabled(Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !Director->IsEnabled());
				UE_LOG(LogPacing, Display, TEXT("%s"), *Director->Describe());
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs StatusCommand(
		TEXT("pacing.status"),
		TEXT("Phase, intensity and what fits now."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
		{
			if (const UPacingDirectorSubsystem* Director = UPacingDirectorSubsystem::Get(World))
			{
				UE_LOG(LogPacing, Display, TEXT("%s"), *Director->Describe());
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs DebugCommand(
		TEXT("pacing.debug"),
		TEXT("Shows the pacing on screen. Usage: pacing.debug 1"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			UPacingDirectorSubsystem::bDebugDraw = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !UPacingDirectorSubsystem::bDebugDraw;
		}));

	FAutoConsoleCommandWithWorldAndArgs HistoryCommand(
		TEXT("pacing.history"),
		TEXT("The last things that happened, or were held back."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
		{
			if (const UPacingDirectorSubsystem* Director = UPacingDirectorSubsystem::Get(World))
			{
				for (const FString& Line : Director->GetHistory())
				{
					UE_LOG(LogPacing, Display, TEXT("%s"), *Line);
				}
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs PhaseCommand(
		TEXT("pacing.phase"),
		TEXT("Goes to a phase. Usage: pacing.phase calm|rising|crest"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UPacingDirectorSubsystem* Director = UPacingDirectorSubsystem::Get(World);
			if (!Director || Args.Num() == 0)
			{
				return;
			}
			for (const EPacingPhase Phase : { EPacingPhase::Calm, EPacingPhase::Rising, EPacingPhase::Crest })
			{
				if (Args[0].Equals(PhaseName(Phase), ESearchCase::IgnoreCase))
				{
					Director->ForcePhase(Phase);
				}
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs NudgeCommand(
		TEXT("pacing.nudge"),
		TEXT("Acts as if nothing had happened for too long. Usage: pacing.nudge [1..3]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPacingDirectorSubsystem* Director = UPacingDirectorSubsystem::Get(World))
			{
				Director->Nudge(Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 3) : 1);
			}
		}));
}

using namespace PacingDirectorPrivate;

bool UPacingDirectorSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

UPacingDirectorSubsystem* UPacingDirectorSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPacingDirectorSubsystem>() : nullptr;
}

TStatId UPacingDirectorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPacingDirectorSubsystem, STATGROUP_Tickables);
}

void UPacingDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGameplayBeatSubsystem* Beats = Collection.InitializeDependency<UGameplayBeatSubsystem>();
	Super::Initialize(Collection);

	const UPacingSettings* Settings = GetDefault<UPacingSettings>();
	const FString MapName = GetWorld() ? UWorld::RemovePIEPrefix(GetWorld()->GetMapName()) : FString();
	bEnabled = Settings->bEnabled && !Settings->IgnoredMaps.Contains(MapName);
	Model.Configure(Settings->Tuning, Settings->Kinds);
	Model.Reset();
	KnownPhase = Model.GetPhase();
	if (Beats)
	{
		AskHandle = Beats->OnAsk.AddUObject(this, &UPacingDirectorSubsystem::HandleAsk);
		BeatHandle = Beats->OnBeat.AddUObject(this, &UPacingDirectorSubsystem::HandleBeat);
	}
}

void UPacingDirectorSubsystem::Deinitialize()
{
	if (UGameplayBeatSubsystem* Beats = GetWorld() ? GetWorld()->GetSubsystem<UGameplayBeatSubsystem>() : nullptr)
	{
		Beats->OnAsk.Remove(AskHandle);
		Beats->OnBeat.Remove(BeatHandle);
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	BusHandles.Reset();
	Super::Deinitialize();
}

void UPacingDirectorSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	ListenToBus();
}

void UPacingDirectorSubsystem::SetEnabled(bool bInEnabled)
{
	if (bEnabled != bInEnabled)
	{
		bEnabled = bInEnabled;
		Held.Reset();
		Model.Reset();
		KnownPhase = Model.GetPhase();
	}
}

void UPacingDirectorSubsystem::ListenToBus()
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld());
	if (!Bus)
	{
		return;
	}
	const UPacingSettings* Settings = GetDefault<UPacingSettings>();
	TWeakObjectPtr<UPacingDirectorSubsystem> WeakThis(this);
	auto Listen = [this, Bus](FName Event, TFunction<void(const FEventContext&)> Callback)
	{
		const FGameplayTag Tag = Event.IsNone() ? FGameplayTag() : FGameplayTag::RequestGameplayTag(Event, /*ErrorIfNotFound*/ false);
		if (Tag.IsValid())
		{
			BusHandles.Emplace(Tag, Bus->SubscribeNative(Tag, this, MoveTemp(Callback)));
		}
	};
	for (int32 Index = 0; Index < Settings->Events.Num(); ++Index)
	{
		Listen(Settings->Events[Index].Event, [WeakThis, Index](const FEventContext& Context)
		{
			if (UPacingDirectorSubsystem* Self = WeakThis.Get())
			{
				Self->HandleEvent(Context, Index);
			}
		});
	}
	for (const FName& Event : Settings->ReliefEvents)
	{
		Listen(Event, [WeakThis, Event](const FEventContext&)
		{
			if (UPacingDirectorSubsystem* Self = WeakThis.Get())
			{
				Self->HandleRelief(Event);
			}
		});
	}
	for (const FName& Event : Settings->SetbackEvents)
	{
		Listen(Event, [WeakThis, Event](const FEventContext&)
		{
			UPacingDirectorSubsystem* Self = WeakThis.Get();
			if (Self && Self->bEnabled)
			{
				Self->Note(FString::Printf(TEXT("player down: %s"), *Event.ToString()));
				Self->ForcePhase(EPacingPhase::Calm);
			}
		});
	}
}

void UPacingDirectorSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bEnabled)
	{
		Model.Tick(DeltaTime);
		NotePhase();
		const int32 Level = Model.TakeNudge();
		if (Level > 0)
		{
			Nudge(Level);
		}
	}
	if (bDebugDraw && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(reinterpret_cast<UPTRINT>(this)), 0.f, FColor::Yellow, Describe());
	}
}

void UPacingDirectorSubsystem::HandleAsk(FName Kind, FName Asker, float& WaitSeconds)
{
	if (!bEnabled)
	{
		return;
	}
	const float Wait = Model.GetWait(Kind, Asker);
	const FName Key = HeldKey(Kind, Asker);
	if (Wait <= 0.f)
	{
		Held.Remove(Key);
		return;
	}
	if (!Held.Contains(Key))
	{
		Held.Add(Key);
		Note(FString::Printf(TEXT("held: %s"), *Key.ToString()));
	}
	WaitSeconds = FMath::Max(WaitSeconds, Wait);
}

void UPacingDirectorSubsystem::HandleBeat(FName Kind, FName Asker)
{
	if (!bEnabled)
	{
		return;
	}
	Held.Remove(HeldKey(Kind, Asker));
	Note(HeldKey(Kind, Asker).ToString());
	Model.Report(Kind, Asker);
}

void UPacingDirectorSubsystem::HandleEvent(const FEventContext& Context, int32 RuleIndex)
{
	const TArray<FPacingEventRule>& Rules = GetDefault<UPacingSettings>()->Events;
	if (!Rules.IsValidIndex(RuleIndex))
	{
		return;
	}
	const FPacingEventRule& Rule = Rules[RuleIndex];
	if (Rule.MaxDistance > 0.f)
	{
		const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
		const APawn* Player = PC ? PC->GetPawn() : nullptr;
		if (!Player || FVector::DistSquared(Player->GetActorLocation(), Context.Location) > FMath::Square(Rule.MaxDistance))
		{
			return;
		}
	}
	HandleBeat(Rule.Kind, NAME_None);
}

void UPacingDirectorSubsystem::HandleRelief(FName Event)
{
	if (bEnabled)
	{
		Note(FString::Printf(TEXT("relief: %s"), *Event.ToString()));
		Model.Relieve();
		NotePhase();
	}
}

void UPacingDirectorSubsystem::ForcePhase(EPacingPhase NewPhase)
{
	Model.SetPhase(NewPhase);
	NotePhase();
}

void UPacingDirectorSubsystem::NotePhase()
{
	const EPacingPhase Phase = Model.GetPhase();
	if (Phase == KnownPhase)
	{
		return;
	}
	KnownPhase = Phase;
	Note(FString::Printf(TEXT("-> %s"), PhaseName(Phase)));
	Publish(Phase == EPacingPhase::Calm ? PacingTags::Event_Pacing_Calm
		: Phase == EPacingPhase::Rising ? PacingTags::Event_Pacing_Rising : PacingTags::Event_Pacing_Crest, Model.GetIntensity());
	OnPhaseChanged.Broadcast(Phase);
}

void UPacingDirectorSubsystem::Nudge(int32 Level)
{
	bool bHandled = false;
	OnNudge.Broadcast(Level, bHandled);
	Note(FString::Printf(TEXT("too quiet (%d)%s"), Level, bHandled ? TEXT("") : TEXT(", nobody answered")));
	if (!bHandled)
	{
		Publish(PacingTags::Event_Pacing_Nudge, static_cast<float>(Level));
	}
}

void UPacingDirectorSubsystem::Publish(const FGameplayTag& Tag, float Magnitude) const
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		FEventContext Context;
		Context.EventTag = Tag;
		Context.Magnitude = Magnitude;
		Context.WorldTimeSeconds = GetWorld()->GetTimeSeconds();
		Bus->Broadcast(Tag, Context);
	}
}

void UPacingDirectorSubsystem::Note(const FString& What)
{
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const FString Line = FString::Printf(TEXT("%5.0f s  %-6s %.2f  %s"), Time, PhaseName(Model.GetPhase()), Model.GetIntensity(), *What);
	UE_LOG(LogPacing, Verbose, TEXT("%s"), *Line);
	if (History.Num() >= MaxHistory)
	{
		History.RemoveAt(0);
	}
	History.Add(Line);
}

FString UPacingDirectorSubsystem::Describe() const
{
	if (!bEnabled)
	{
		return TEXT("Pacing: off");
	}
	FString Text = FString::Printf(TEXT("Pacing: %s for %.0f s  intensity %.2f (load %.2f)  fits %.2f  strain %.2f%s"),
		PhaseName(Model.GetPhase()), Model.GetPhaseTime(), Model.GetIntensity(), Model.GetLoad(), Model.GetCeiling(), Model.GetStrain(),
		bRefuge ? TEXT("  refuge") : TEXT(""));
	if (Model.GetPhase() == EPacingPhase::Calm)
	{
		Text += FString::Printf(TEXT("  calm left %.0f s"), Model.GetCalmLeft());
	}
	for (const FName& Key : Held)
	{
		Text += FString::Printf(TEXT("  [%s waits]"), *Key.ToString());
	}
	return Text;
}
