#include "ServiceSubsystem.h"

#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ServiceAutomataLog.h"
#include "ServiceAutomatonComponent.h"
#include "ServiceAutomatonProfile.h"
#include "ServiceMess.h"
#include "ServiceSaveSubsystem.h"
#include "ServiceSpot.h"
#include "ServiceTags.h"
#include "ServiceTask.h"

UServiceSubsystem* UServiceSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UServiceSubsystem>() : nullptr;
}

bool UServiceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UServiceSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		TWeakObjectPtr<UServiceSubsystem> WeakThis(this);
		CommandHandle = Bus->SubscribeNative(ServiceTags::Event_Service_Command, this, [WeakThis](const FEventContext& Context)
		{
			if (UServiceSubsystem* Self = WeakThis.Get())
			{
				Self->HandleCommand(Context);
			}
		}, /*bIncludeChildTags*/ true);
	}
}

void UServiceSubsystem::Deinitialize()
{
	if (CommandHandle.IsValid())
	{
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
		{
			Bus->Unsubscribe(ServiceTags::Event_Service_Command, CommandHandle);
		}
		CommandHandle.Reset();
	}
	ZoneResolver = nullptr;
	Super::Deinitialize();
}

// --- Registry ---------------------------------------------------------------------------------

void UServiceSubsystem::RegisterAutomaton(UServiceAutomatonComponent* Automaton)
{
	if (Automaton && !Automata.Contains(Automaton))
	{
		Automata.Add(Automaton);
		OnAutomatonRegistered.Broadcast(Automaton);
	}
}

void UServiceSubsystem::UnregisterAutomaton(UServiceAutomatonComponent* Automaton)
{
	Automata.Remove(Automaton);
}

void UServiceSubsystem::RegisterSpot(UServiceSpotComponent* Spot)
{
	if (Spot)
	{
		Spots.AddUnique(Spot);
	}
}

void UServiceSubsystem::UnregisterSpot(UServiceSpotComponent* Spot)
{
	Spots.Remove(Spot);
}

void UServiceSubsystem::RegisterMess(UServiceMessComponent* Mess)
{
	if (Mess)
	{
		Messes.AddUnique(Mess);
	}
}

void UServiceSubsystem::UnregisterMess(UServiceMessComponent* Mess)
{
	Messes.Remove(Mess);
}

TArray<UServiceAutomatonComponent*> UServiceSubsystem::GetAutomata() const
{
	TArray<UServiceAutomatonComponent*> Result;
	for (const TWeakObjectPtr<UServiceAutomatonComponent>& Weak : Automata)
	{
		if (UServiceAutomatonComponent* Automaton = Weak.Get())
		{
			Result.Add(Automaton);
		}
	}
	return Result;
}

// --- Queries ----------------------------------------------------------------------------------

UServiceAutomatonComponent* UServiceSubsystem::FindAutomaton(FGameplayTag Role, FVector Near, bool bPoweredOnly) const
{
	UServiceAutomatonComponent* Best = nullptr;
	double BestDist = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<UServiceAutomatonComponent>& Weak : Automata)
	{
		UServiceAutomatonComponent* Automaton = Weak.Get();
		if (!Automaton || !Automaton->HasRole(Role) || (bPoweredOnly && !Automaton->IsPowered()))
		{
			continue;
		}
		const double Dist = FVector::DistSquared(Near, Automaton->GetAutomatonLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = Automaton;
		}
	}
	return Best;
}

UServiceSpotComponent* UServiceSubsystem::FindSpot(FGameplayTag SpotTag, FVector Near, bool bRandom, float MaxDistance) const
{
	TArray<UServiceSpotComponent*> Candidates;
	UServiceSpotComponent* Nearest = nullptr;
	double BestDist = TNumericLimits<double>::Max();
	const double MaxDistSq = MaxDistance > 0.f ? FMath::Square(static_cast<double>(MaxDistance)) : TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<UServiceSpotComponent>& Weak : Spots)
	{
		UServiceSpotComponent* Spot = Weak.Get();
		if (!Spot || (SpotTag.IsValid() && !Spot->SpotTag.MatchesTag(SpotTag)))
		{
			continue;
		}
		const double Dist = FVector::DistSquared(Near, Spot->GetComponentLocation());
		if (Dist > MaxDistSq)
		{
			continue;
		}
		Candidates.Add(Spot);
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Nearest = Spot;
		}
	}
	if (bRandom && Candidates.Num() > 0)
	{
		return Candidates[FMath::RandHelper(Candidates.Num())];
	}
	return Nearest;
}

UServiceMessComponent* UServiceSubsystem::FindNearestMess(FVector Near, float MaxDistance, const UServiceAutomatonComponent* For) const
{
	UServiceMessComponent* Best = nullptr;
	double BestDist = MaxDistance > 0.f ? FMath::Square(static_cast<double>(MaxDistance)) : TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<UServiceMessComponent>& Weak : Messes)
	{
		UServiceMessComponent* Mess = Weak.Get();
		if (!Mess || !Mess->IsDirty() || Mess->IsClaimedByOther(For) || !Mess->GetOwner())
		{
			continue;
		}
		const double Dist = FVector::DistSquared(Near, Mess->GetOwner()->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = Mess;
		}
	}
	return Best;
}

int32 UServiceSubsystem::CountDirtyMesses() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<UServiceMessComponent>& Weak : Messes)
	{
		const UServiceMessComponent* Mess = Weak.Get();
		Count += (Mess && Mess->IsDirty()) ? 1 : 0;
	}
	return Count;
}

FGameplayTag UServiceSubsystem::ResolveZone(const FVector& Location) const
{
	return ZoneResolver ? ZoneResolver(Location) : FGameplayTag();
}

// --- Commands ---------------------------------------------------------------------------------

int32 UServiceSubsystem::SendCommand(FGameplayTag Command, FName RequestId, FGameplayTagContainer Roles, FVector Location, float Radius, AActor* Requester)
{
	int32 Accepted = 0;
	for (UServiceAutomatonComponent* Automaton : GetAutomata())
	{
		const bool bRoleOk = Roles.IsEmpty() || (Automaton->Profile && Automaton->Profile->Roles.HasAny(Roles));
		const bool bPlaceOk = Radius <= 0.f || FVector::DistSquared(Location, Automaton->GetAutomatonLocation()) <= FMath::Square(Radius);
		if (!bRoleOk || !bPlaceOk)
		{
			continue;
		}
		if (Command == ServiceTags::Event_Service_Command_Request)
		{
			Accepted += Automaton->RequestService(RequestId, Requester) ? 1 : 0;
		}
		else if (Command == ServiceTags::Event_Service_Command_Malfunction)
		{
			Automaton->StartMalfunction(-1.f);
			++Accepted;
		}
		else if (Command == ServiceTags::Event_Service_Command_Reboot)
		{
			Automaton->Reboot();
			++Accepted;
		}
	}
	return Accepted;
}

void UServiceSubsystem::HandleCommand(const FEventContext& Context)
{
	FGameplayTagContainer Roles;
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		if (Tag.MatchesTag(ServiceTags::Service_Role))
		{
			Roles.AddTag(Tag);
		}
	}
	SendCommand(Context.EventTag, Context.Name, Roles, Context.Location, Context.Magnitude, Context.Instigator.Get());
}

// --- Console ----------------------------------------------------------------------------------

namespace ServiceConsole
{
	TArray<UServiceAutomatonComponent*> Match(UWorld* World, const FString& Filter)
	{
		TArray<UServiceAutomatonComponent*> Result;
		if (const UServiceSubsystem* Service = World ? World->GetSubsystem<UServiceSubsystem>() : nullptr)
		{
			for (UServiceAutomatonComponent* Automaton : Service->GetAutomata())
			{
				const FString Name = GetNameSafe(Automaton->GetOwner());
				if (Filter.IsEmpty() || Filter.Equals(TEXT("all"), ESearchCase::IgnoreCase) || Name.Contains(Filter)
					|| Automaton->GetDisplayName().ToString().Contains(Filter))
				{
					Result.Add(Automaton);
				}
			}
		}
		return Result;
	}

	const TCHAR* StateName(EServiceAutomatonState State)
	{
		switch (State)
		{
		case EServiceAutomatonState::Off: return TEXT("off");
		case EServiceAutomatonState::Rebooting: return TEXT("rebooting");
		case EServiceAutomatonState::Idle: return TEXT("idle");
		default: return TEXT("working");
		}
	}
}

static FAutoConsoleCommandWithWorldAndArgs GServiceListCommand(
	TEXT("service.list"),
	TEXT("Lists the service automata: state, power, malfunction, current step, requests and uses left."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UServiceSubsystem* Service = World ? World->GetSubsystem<UServiceSubsystem>() : nullptr;
		for (UServiceAutomatonComponent* Automaton : ServiceConsole::Match(World, Args.Num() > 0 ? Args[0] : FString()))
		{
			const UServiceTask* Task = Automaton->GetCurrentTask();
			UE_LOG(LogServiceAutomata, Display, TEXT("%s (%s): %s%s, mains %s, battery %.0f s, zone %s, step %s"),
				*Automaton->GetDisplayName().ToString(), *GetNameSafe(Automaton->GetOwner()),
				ServiceConsole::StateName(Automaton->GetState()), Automaton->IsMalfunctioning() ? TEXT(" MALFUNCTION") : TEXT(""),
				Automaton->HasMainsPower() ? TEXT("on") : TEXT("off"), Automaton->GetBatteryLeft(),
				*Automaton->GetCurrentPowerZone().ToString(), Task ? *Task->Describe() : TEXT("-"));
			if (Automaton->Profile)
			{
				for (const FServiceRequest& Request : Automaton->Profile->Requests)
				{
					const FText Reason = Automaton->GetUnavailableReason(Request.Id);
					UE_LOG(LogServiceAutomata, Display, TEXT("    %s: uses %d %s"), *Request.Id.ToString(), Automaton->GetUsesLeft(Request.Id),
						Reason.IsEmpty() ? TEXT("") : *FString::Printf(TEXT("(%s)"), *Reason.ToString()));
				}
			}
		}
		if (Service)
		{
			UE_LOG(LogServiceAutomata, Display, TEXT("Dirty messes: %d"), Service->CountDirtyMesses());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GServiceRequestCommand(
	TEXT("service.request"),
	TEXT("service.request <automaton name|all> <RequestId>: asks as the player."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2 || !World)
		{
			return;
		}
		APlayerController* PC = World->GetFirstPlayerController();
		AActor* Player = PC ? PC->GetPawn() : nullptr;
		for (UServiceAutomatonComponent* Automaton : ServiceConsole::Match(World, Args[0]))
		{
			const bool bOk = Automaton->RequestService(FName(*Args[1]), Player);
			UE_LOG(LogServiceAutomata, Display, TEXT("%s: %s"), *Automaton->GetDisplayName().ToString(), bOk ? TEXT("serving") : TEXT("refused"));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GServiceMalfunctionCommand(
	TEXT("service.malfunction"),
	TEXT("service.malfunction <automaton name|all> [seconds|off]: starts (or ends) a malfunction."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const bool bOff = Args.Num() > 1 && Args[1].Equals(TEXT("off"), ESearchCase::IgnoreCase);
		const float Seconds = Args.Num() > 1 && !bOff ? FCString::Atof(*Args[1]) : -1.f;
		for (UServiceAutomatonComponent* Automaton : ServiceConsole::Match(World, Args.Num() > 0 ? Args[0] : FString()))
		{
			if (bOff)
			{
				Automaton->EndMalfunction();
			}
			else
			{
				Automaton->StartMalfunction(Seconds);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GServicePowerCommand(
	TEXT("service.power"),
	TEXT("service.power <automaton name|all> <on|off|mainsoff|mainson>: script switch or mains."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2)
		{
			return;
		}
		const FString Mode = Args[1].ToLower();
		for (UServiceAutomatonComponent* Automaton : ServiceConsole::Match(World, Args[0]))
		{
			if (Mode == TEXT("mainsoff") || Mode == TEXT("mainson"))
			{
				Automaton->SetMainsPower(Mode == TEXT("mainson"));
			}
			else
			{
				Automaton->SetPowered(Mode == TEXT("on"));
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GServiceResetCommand(
	TEXT("service.reset"),
	TEXT("Every automaton full again, every mess back (new game)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(World))
		{
			Save->ResetAll();
		}
	}));
