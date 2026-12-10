#include "IntercomSubsystem.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "IntercomCallerProfile.h"
#include "IntercomLog.h"
#include "IntercomSettings.h"
#include "IntercomStation.h"
#include "IntercomTags.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundBase.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Intercom"

// --- Profiles ---------------------------------------------------------------------------------

void UIntercomSubsystem::LoadProfiles()
{
	Profiles.Reset();
	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> Assets;
	AssetRegistry.GetAssetsByClass(UIntercomCallerProfile::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	for (const FAssetData& Asset : Assets)
	{
		if (UIntercomCallerProfile* Profile = Cast<UIntercomCallerProfile>(Asset.GetAsset()))
		{
			if (!Profile->CallerId.IsNone())
			{
				Profiles.Add(Profile->CallerId, Profile);
			}
		}
	}
	UE_LOG(LogIntercom, Log, TEXT("%d caller profile(s)."), Profiles.Num());
}

UIntercomCallerProfile* UIntercomSubsystem::FindCallerProfile(FName CallerId) const
{
	const TObjectPtr<UIntercomCallerProfile>* Found = Profiles.Find(CallerId);
	return Found ? Found->Get() : nullptr;
}

FText UIntercomSubsystem::GetCallerName(const FIntercomCall& Call) const
{
	if (!Call.Request.CallerName.IsEmpty())
	{
		return Call.Request.CallerName;
	}
	if (const UIntercomCallerProfile* Profile = FindCallerProfile(Call.Request.CallerId))
	{
		if (!Profile->CallerName.IsEmpty())
		{
			return Profile->CallerName;
		}
	}
	if (const FIntercomHeardVoice* Heard = Data.Heard.Find(Call.Request.CallerId))
	{
		if (!Heard->CallerName.IsEmpty())
		{
			return Heard->CallerName;
		}
	}
	return FText::FromName(Call.Request.CallerId);
}

// --- Lines ------------------------------------------------------------------------------------

void UIntercomSubsystem::QueueLine(const FIntercomCall& Call, const FIntercomLine& Line, float Delay)
{
	if (Line.IsEmpty())
	{
		return;
	}
	FPendingLine& Pending = PendingLines.AddDefaulted_GetRef();
	Pending.CallId = Call.CallId;
	Pending.Line = Line;
	Pending.At = Now + FMath::Max(0.f, Delay);
}

void UIntercomSubsystem::SpeakNow(const FIntercomCall& Call, const FIntercomLine& Line)
{
	const FText Name = GetCallerName(Call);
	for (AIntercomStation* Console : GetConsoles())
	{
		Console->PlayVoice(Line, Call.IsImpostor());
	}
	if (!Call.IsImpostor())
	{
		RecordHeardLine(Call.Request.CallerId, Name, Line);
	}
	if (FIntercomCall* Live = FindCallMutable(Call.CallId))
	{
		Live->StateEndsAt = Now + GetDefault<UIntercomSettings>()->IdleHangUpSeconds;
	}
	OnLineSpoken.Broadcast(Name, Line.Subtitle, Line.Voice);
	if (GetDefault<UIntercomSettings>()->bDebugSubtitles && GEngine && !Line.Subtitle.IsEmpty())
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor(255, 200, 120), FString::Printf(TEXT("[Intercom] %s : %s"), *Name.ToString(), *Line.Subtitle.ToString()));
	}
}

FIntercomLine UIntercomSubsystem::BuildOpening(const FIntercomCall& Call) const
{
	if (!Call.Request.Opening.IsEmpty() || Call.IsImpostor())
	{
		return Call.Request.Opening;
	}
	const UIntercomCallerProfile* Profile = FindCallerProfile(Call.Request.CallerId);
	return Profile ? Profile->DefaultOpening : FIntercomLine();
}

FIntercomLine UIntercomSubsystem::BuildAnswer(const FIntercomCall& Call, FGameplayTag Question) const
{
	// An impostor knows nothing: it answers with something the real voice said before.
	if (Call.IsImpostor())
	{
		return PickHeardLine(Call.Request.CallerId);
	}
	if (const FIntercomLine* Own = Call.Request.Answers.Find(Question))
	{
		return *Own;
	}
	const UIntercomCallerProfile* Profile = FindCallerProfile(Call.Request.CallerId);
	if (Profile)
	{
		if (const FIntercomLine* FromProfile = Profile->Answers.Find(Question))
		{
			return *FromProfile;
		}
	}
	FIntercomLine Generic;
	if (Question == IntercomTags::Question_Where && Call.Request.OriginStation)
	{
		Generic.Subtitle = FText::Format(GameText::Get(TEXT("Intercom.Answer.Where"), LOCTEXT("AnswerWhere", "I'm at {0}.")), Call.Request.OriginStation->GetStationNameOrDefault());
		return Generic;
	}
	if (Profile && !Profile->Fallback.IsEmpty())
	{
		return Profile->Fallback;
	}
	Generic.Subtitle = GameText::Get(TEXT("Intercom.Answer.Fallback"), LOCTEXT("AnswerFallback", "What? I can't hear you well..."));
	return Generic;
}

FIntercomLine UIntercomSubsystem::PickHeardLine(FName CallerId) const
{
	FIntercomLine Line;
	const FIntercomHeardVoice* Heard = Data.Heard.Find(CallerId);
	if (!Heard || Heard->Subtitles.Num() == 0)
	{
		return Line;
	}
	const int32 Index = FMath::RandRange(0, Heard->Subtitles.Num() - 1);
	Line.Subtitle = Heard->Subtitles[Index];
	if (Heard->Voices.IsValidIndex(Index))
	{
		Line.Voice = Heard->Voices[Index].LoadSynchronous();
	}
	return Line;
}

// --- Heard voices and impostors ---------------------------------------------------------------

void UIntercomSubsystem::RecordHeardLine(FName CallerId, const FText& CallerName, const FIntercomLine& Line)
{
	if (CallerId.IsNone() || Line.IsEmpty())
	{
		return;
	}
	FIntercomHeardVoice& Heard = Data.Heard.FindOrAdd(CallerId);
	if (!CallerName.IsEmpty())
	{
		Heard.CallerName = CallerName;
	}
	for (int32 i = 0; i < Heard.Subtitles.Num(); ++i)
	{
		if (Heard.Subtitles[i].EqualTo(Line.Subtitle) && Heard.Voices.IsValidIndex(i) && Heard.Voices[i].Get() == Line.Voice)
		{
			return;
		}
	}
	Heard.Subtitles.Add(Line.Subtitle);
	Heard.Voices.Add(TSoftObjectPtr<USoundBase>(Line.Voice.Get()));
	const int32 Max = FMath::Max(1, GetDefault<UIntercomSettings>()->HeardLinesPerCaller);
	while (Heard.Subtitles.Num() > Max)
	{
		Heard.Subtitles.RemoveAt(0);
		Heard.Voices.RemoveAt(0);
	}
}

TArray<FName> UIntercomSubsystem::GetHeardCallers() const
{
	TArray<FName> Result;
	for (const TPair<FName, FIntercomHeardVoice>& Pair : Data.Heard)
	{
		if (Pair.Value.Subtitles.Num() > 0)
		{
			Result.Add(Pair.Key);
		}
	}
	return Result;
}

bool UIntercomSubsystem::CanPlaceImpostorCall() const
{
	const UIntercomSettings* Settings = GetDefault<UIntercomSettings>();
	if (!HasWorkingConsole() || Data.RealCallsAnswered < Settings->RealCallsBeforeImpostors || GetHeardCallers().Num() == 0)
	{
		return false;
	}
	if (Now - LastImpostorAt < Settings->MinSecondsBetweenImpostors)
	{
		return false;
	}
	if (Calls.ContainsByPredicate([](const FIntercomCall& C) { return C.IsLive() && C.IsImpostor(); }))
	{
		return false;
	}
	// Share counted with this call included: (impostors + 1) / (calls + 1).
	const float Share = static_cast<float>(Data.ImpostorCallsPlaced + 1) / static_cast<float>(Data.CallsPlaced + 1);
	return Share <= Settings->MaxImpostorShare;
}

bool UIntercomSubsystem::MakeImpostorRequest(FName CallerId, AIntercomStation* Origin, FIntercomCallRequest& OutRequest) const
{
	const FIntercomHeardVoice* Heard = Data.Heard.Find(CallerId);
	if (!Heard || Heard->Subtitles.Num() == 0)
	{
		return false;
	}
	OutRequest = FIntercomCallRequest();
	OutRequest.CallerId = CallerId;
	OutRequest.CallerName = Heard->CallerName;
	OutRequest.OriginStation = Origin;
	OutRequest.OriginLocation = Origin ? Origin->GetActorLocation() : FVector::ZeroVector;
	OutRequest.Opening = PickHeardLine(CallerId);
	OutRequest.bImpostor = true;
	return true;
}

// --- Save -------------------------------------------------------------------------------------

FInstancedStruct UIntercomSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(Data);
}

void UIntercomSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FIntercomSaveData* Saved = InState.GetPtr<FIntercomSaveData>())
	{
		Data = *Saved;
	}
}

// --- Debug ------------------------------------------------------------------------------------

void UIntercomSubsystem::DumpToLog() const
{
	static const TCHAR* StateNames[] = { TEXT("ringing"), TEXT("waiting"), TEXT("connected"), TEXT("ended"), TEXT("missed") };
	UE_LOG(LogIntercom, Display, TEXT("Intercom: %d station(s), working console: %s, calls placed %d (impostors %d), real calls answered %d, impostor possible now: %s"),
		Stations.Num(), HasWorkingConsole() ? TEXT("yes") : TEXT("no"), Data.CallsPlaced, Data.ImpostorCallsPlaced, Data.RealCallsAnswered, CanPlaceImpostorCall() ? TEXT("yes") : TEXT("no"));
	for (const FIntercomCall& Call : Calls)
	{
		UE_LOG(LogIntercom, Display, TEXT("  #%d %s from %s: %s, ring %d/%d%s"), Call.CallId, *Call.Request.CallerId.ToString(),
			Call.Request.OriginStation ? *Call.Request.OriginStation->GetStationNameOrDefault().ToString() : TEXT("?"),
			StateNames[FMath::Clamp(static_cast<int32>(Call.State), 0, 4)], Call.Attempt, Call.Request.Attempts, Call.IsImpostor() ? TEXT(" IMPOSTOR") : TEXT(""));
	}
	for (const TPair<FName, FIntercomHeardVoice>& Pair : Data.Heard)
	{
		UE_LOG(LogIntercom, Display, TEXT("  heard %s: %d line(s)"), *Pair.Key.ToString(), Pair.Value.Subtitles.Num());
	}
}

static FAutoConsoleCommandWithWorldAndArgs GIntercomListCommand(
	TEXT("intercom.list"),
	TEXT("Lists intercom stations count, live calls (impostors marked) and the voices heard."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(World))
		{
			Intercom->DumpToLog();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GIntercomCallCommand(
	TEXT("intercom.call"),
	TEXT("intercom.call <CallerId> [fake]: a call from the station nearest the player (fake = impostor, needs that voice heard)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(World);
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!Intercom || Args.Num() < 1)
		{
			return;
		}
		const FVector Where = PC && PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : FVector::ZeroVector;
		FIntercomCallRequest Request;
		Request.CallerId = FName(*Args[0]);
		Request.OriginLocation = Where;
		if (Args.Num() > 1 && Args[1].Equals(TEXT("fake"), ESearchCase::IgnoreCase)
			&& !Intercom->MakeImpostorRequest(Request.CallerId, Intercom->FindNearestStation(Where), Request))
		{
			UE_LOG(LogIntercom, Warning, TEXT("No heard voice for %s."), *Args[0]);
			return;
		}
		UE_LOG(LogIntercom, Display, TEXT("Call id %d."), Intercom->PlaceCall(Request));
	}));

static FAutoConsoleCommandWithWorldAndArgs GIntercomAnswerCommand(
	TEXT("intercom.answer"),
	TEXT("intercom.answer [Where|Who|Personal|hangup]: picks up, asks a question, or hangs up."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(World);
		if (!Intercom)
		{
			return;
		}
		if (Args.Num() == 0)
		{
			Intercom->AnswerCall();
		}
		else if (Args[0].Equals(TEXT("hangup"), ESearchCase::IgnoreCase))
		{
			Intercom->HangUp();
		}
		else
		{
			Intercom->AskQuestion(FGameplayTag::RequestGameplayTag(FName(*(TEXT("Intercom.Question.") + Args[0])), false));
		}
	}));

#undef LOCTEXT_NAMESPACE
