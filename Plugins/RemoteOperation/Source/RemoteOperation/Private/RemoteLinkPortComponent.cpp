#include "RemoteLinkPortComponent.h"

#include "RemoteOperableComponent.h"
#include "RemoteOperationSubsystem.h"
#include "RemoteOperationTags.h"
#include "RemoteOperatorComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture.h"

URemoteLinkPortComponent::URemoteLinkPortComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	ControllerItemCategory = RemoteOperationTags::Item_Tool_RemoteController;
}

void URemoteLinkPortComponent::BeginPlay()
{
	Super::BeginPlay();
	if (URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
	{
		Subsystem->RegisterPort(this);
	}
}

void URemoteLinkPortComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
	{
		Subsystem->UnregisterPort(this);
	}
	Super::EndPlay(EndPlayReason);
}

void URemoteLinkPortComponent::SetPowered(bool bInPowered)
{
	if (bPowered == bInPowered)
	{
		return;
	}
	bPowered = bInPowered;
	if (bPowered)
	{
		return;
	}
	// Power gone: every link through this port drops, the screen goes dark.
	if (URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
	{
		for (URemoteOperableComponent* Machine : Subsystem->GetMachines())
		{
			URemoteOperatorComponent* Operator = Machine ? Machine->GetOperator() : nullptr;
			if (Operator && Operator->GetPort() == this)
			{
				Operator->Unplug(ERemoteUnlinkReason::Forced);
			}
		}
	}
	ShowOnScreen(nullptr);
}

void URemoteLinkPortComponent::SetScreen(UPrimitiveComponent* Screen, int32 MaterialIndex, FName TextureParameter, UCameraComponent* ViewCamera)
{
	ScreenCamera = ViewCamera;
	ScreenParameter = TextureParameter;
	ScreenMaterial.Reset();
	if (Screen && Screen->GetMaterial(MaterialIndex))
	{
		ScreenMaterial = Screen->CreateAndSetMaterialInstanceDynamic(MaterialIndex);
	}
}

void URemoteLinkPortComponent::ShowOnScreen(UTexture* Texture)
{
	if (UMaterialInstanceDynamic* Material = ScreenMaterial.Get())
	{
		Material->SetTextureParameterValue(ScreenParameter, Texture);
	}
}

bool URemoteLinkPortComponent::AcceptsMachine(const URemoteOperableComponent* Machine) const
{
	if (!Machine)
	{
		return false;
	}
	if (!AllowedKinds.IsEmpty() && !Machine->Kind.MatchesAny(AllowedKinds))
	{
		return false;
	}
	if (Machines.Num() > 0)
	{
		return Machines.Contains(Machine->GetOwner());
	}
	return true;
}

TArray<URemoteOperableComponent*> URemoteLinkPortComponent::GetCandidateMachines() const
{
	TArray<URemoteOperableComponent*> Result;
	if (Machines.Num() > 0)
	{
		for (const AActor* Actor : Machines)
		{
			URemoteOperableComponent* Machine = Actor ? Actor->FindComponentByClass<URemoteOperableComponent>() : nullptr;
			if (Machine && AcceptsMachine(Machine))
			{
				Result.Add(Machine);
			}
		}
		return Result;
	}
	if (const URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
	{
		for (URemoteOperableComponent* Machine : Subsystem->GetMachines())
		{
			if (AcceptsMachine(Machine))
			{
				Result.Add(Machine);
			}
		}
	}
	return Result;
}

TArray<URemoteOperableComponent*> URemoteLinkPortComponent::GetLinkableMachines() const
{
	TArray<URemoteOperableComponent*> Result;
	const URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this);
	if (!bPowered || !Subsystem)
	{
		return Result;
	}
	const TArray<const AActor*> Ignored;
	for (URemoteOperableComponent* Machine : GetCandidateMachines())
	{
		if (Machine->IsAvailable() && Subsystem->ComputeSignal(Machine, this, Ignored) > 0.0f)
		{
			Result.Add(Machine);
		}
	}
	return Result;
}
