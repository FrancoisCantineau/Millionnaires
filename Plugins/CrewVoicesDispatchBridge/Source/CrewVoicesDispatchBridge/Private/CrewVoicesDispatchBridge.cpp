#include "CrewVoicesDispatchBridge.h"

#include "CrewVoicesSubsystem.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CrewVoicesDispatchBridge)

void UCrewVoicesDispatchBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Voices = Collection.InitializeDependency<UCrewVoicesSubsystem>();
	Super::Initialize(Collection);
	if (Dispatch && Voices)
	{
		Voices->SetCastProvider(this);
		Dispatch->OnWordLine.BindUObject(this, &UCrewVoicesDispatchBridge::WordLine);
	}
}

void UCrewVoicesDispatchBridge::Deinitialize()
{
	if (Dispatch && Dispatch->OnWordLine.IsBoundToObject(this))
	{
		Dispatch->OnWordLine.Unbind();
	}
	Dispatch = nullptr;
	Voices = nullptr;
	Super::Deinitialize();
}

TArray<FCrewVoiceMember> UCrewVoicesDispatchBridge::GetCrewCast() const
{
	TArray<FCrewVoiceMember> Cast;
	if (!Dispatch)
	{
		return Cast;
	}
	for (const FDispatchAgentState& Agent : Dispatch->GetCrew())
	{
		if (!Agent.IsInCrew())
		{
			continue;
		}
		FCrewVoiceMember& Member = Cast.AddDefaulted_GetRef();
		Member.Id = Agent.AgentId;
		Member.Stress01 = Agent.Stress01;
		Member.bAtMicrophone = Agent.IsInShip() && Agent.Status != EDispatchAgentStatus::Resting;
	}
	return Cast;
}

bool UCrewVoicesDispatchBridge::WordLine(FDispatchLineRequest& Request)
{
	if (!Voices || !Voices->IsCrewCharacter(Request.AgentId))
	{
		return false; // a line of the control room, or someone the book does not know
	}
	FCrewVoiceRequest Wanted;
	Wanted.Situation = FName(*(TEXT("Dispatch.") + Request.List.ToString()));
	Wanted.Speaker = Request.AgentId;
	Wanted.Subject = Request.SubjectId;
	if (Request.Zone.IsValid())
	{
		Wanted.About.AddTag(Request.Zone);
	}
	if (Request.Resource.IsValid())
	{
		Wanted.About.AddTag(Request.Resource);
	}
	// A number is only worth saying when there is something to count.
	Wanted.Words.Add(TEXT("Zone"), Request.ZoneName);
	Wanted.Words.Add(TEXT("Resource"), Request.ResourceName);
	if (Request.Amount >= 1.f)
	{
		Wanted.Words.Add(TEXT("Amount"), FText::AsNumber(FMath::RoundToInt(Request.Amount)));
	}
	FCrewSpokenLine Line;
	if (!Voices->FindLine(Wanted, Line))
	{
		return false;
	}
	Request.Text = Line.Text;
	Request.Voice = Line.Voice;
	return true;
}
