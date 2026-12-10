#include "DispatchCrewMomentsProvider.h"

#include "CrewMomentsSubsystem.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Engine/GameInstance.h"

void UDispatchCrewMomentsProvider::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UDispatchSubsystem>();
	UCrewMomentsSubsystem* Moments = Collection.InitializeDependency<UCrewMomentsSubsystem>();
	Super::Initialize(Collection);
	if (Moments)
	{
		Moments->SetCrewProvider(this);
	}
}

UDispatchSubsystem* UDispatchCrewMomentsProvider::GetDispatch() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UDispatchSubsystem>() : nullptr;
}

TArray<FCrewMomentMember> UDispatchCrewMomentsProvider::GetCrewAboard() const
{
	TArray<FCrewMomentMember> Result;
	const UDispatchSubsystem* Dispatch = GetDispatch();
	if (!Dispatch)
	{
		return Result;
	}
	for (const FDispatchAgentState& Agent : Dispatch->GetCrew())
	{
		if (!Agent.IsInShip())
		{
			continue;
		}
		FCrewMomentMember& Member = Result.AddDefaulted_GetRef();
		Member.Id = Agent.AgentId;
		Member.Name = Dispatch->GetAgentDisplayName(Agent.AgentId);
		Member.Stress01 = Agent.Stress01;
		Member.Fatigue01 = Agent.Fatigue01;
		Member.bAwake = Agent.Status != EDispatchAgentStatus::Resting;
	}
	return Result;
}

void UDispatchCrewMomentsProvider::ChangeStress(FName MemberId, float Delta01)
{
	if (UDispatchSubsystem* Dispatch = GetDispatch())
	{
		Dispatch->AddAgentStress(MemberId, Delta01);
	}
}

float UDispatchCrewMomentsProvider::GetStock(FGameplayTag Resource) const
{
	const UDispatchSubsystem* Dispatch = GetDispatch();
	return Dispatch && Resource.IsValid() ? Dispatch->GetStockpileAmount(Resource) : 0.f;
}

bool UDispatchCrewMomentsProvider::TakeStock(FGameplayTag Resource, float Amount)
{
	UDispatchSubsystem* Dispatch = GetDispatch();
	if (!Dispatch || !Resource.IsValid() || Dispatch->GetStockpileAmount(Resource) + KINDA_SMALL_NUMBER < Amount)
	{
		return false;
	}
	Dispatch->TakeFromStockpile(Resource, Amount);
	return true;
}

bool UDispatchCrewMomentsProvider::SendToRest(FName MemberId, float Hours)
{
	UDispatchSubsystem* Dispatch = GetDispatch();
	return Dispatch && Dispatch->RestAgent(MemberId, Hours);
}
