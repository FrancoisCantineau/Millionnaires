#include "ThrowableSaveSubsystem.h"

UThrowableSaveSubsystem::UThrowableSaveSubsystem()
{
	RecordKey = TEXT("Throwables");
	TrackedClass = AThrowableProp::StaticClass();
	bRecreateSpawned = true;
}

FInstancedStruct UThrowableSaveSubsystem::CaptureActor(const AActor& Actor) const
{
	FThrowableSaveData Data;
	Data.Kind = CastChecked<AThrowableProp>(&Actor)->Kind;
	return FInstancedStruct::Make(Data);
}

void UThrowableSaveSubsystem::RestoreActor(AActor& Actor, const FInstancedStruct& State)
{
	if (const FThrowableSaveData* Data = State.GetPtr<FThrowableSaveData>())
	{
		CastChecked<AThrowableProp>(&Actor)->SetKind(Data->Kind);
	}
}
