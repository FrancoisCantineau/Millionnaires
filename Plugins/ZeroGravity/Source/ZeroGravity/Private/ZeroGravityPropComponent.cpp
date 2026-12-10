#include "ZeroGravityPropComponent.h"

#include "ZeroGravityModule.h"
#include "ZeroGravitySubsystem.h"

#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

UZeroGravityPropComponent::UZeroGravityPropComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UZeroGravityPropComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UZeroGravitySubsystem* Subsystem = UZeroGravitySubsystem::Get(this))
	{
		Subsystem->RegisterProp(this);
	}
}

void UZeroGravityPropComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UZeroGravitySubsystem* Subsystem = UZeroGravitySubsystem::Get(this))
	{
		Subsystem->UnregisterProp(this);
	}
	Super::EndPlay(EndPlayReason);
}

UPrimitiveComponent* UZeroGravityPropComponent::GetPropMesh() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	TInlineComponentArray<UPrimitiveComponent*> Primitives(Owner);
	if (!MeshComponentName.IsNone())
	{
		for (UPrimitiveComponent* Primitive : Primitives)
		{
			if (Primitive && Primitive->GetFName() == MeshComponentName)
			{
				return Primitive;
			}
		}
		return nullptr;
	}

	if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Owner->GetRootComponent()))
	{
		return Root;
	}
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Cast<UStaticMeshComponent>(Primitive))
		{
			return Primitive;
		}
	}
	return nullptr;
}

bool UZeroGravityPropComponent::Release()
{
	if (bReleased)
	{
		return true;
	}
	if (bTried)
	{
		return false;
	}
	bTried = true;

	if (LiftOffChance < 1.0f && FMath::FRand() > LiftOffChance)
	{
		return false;
	}

	UPrimitiveComponent* Mesh = GetPropMesh();
	if (!Mesh)
	{
		UE_LOG(LogZeroGravity, Warning, TEXT("%s: Zero Gravity Prop found no mesh to release."), *GetNameSafe(GetOwner()));
		return false;
	}
	if (Mesh->Mobility != EComponentMobility::Movable)
	{
		UE_LOG(LogZeroGravity, Warning, TEXT("%s: Zero Gravity Prop needs a Movable mesh (%s is not)."), *GetNameSafe(GetOwner()), *Mesh->GetName());
		return false;
	}

	if (!Mesh->IsSimulatingPhysics())
	{
		Mesh->SetSimulatePhysics(true);
	}
	bReleased = Mesh->IsSimulatingPhysics();
	if (!bReleased)
	{
		UE_LOG(LogZeroGravity, Warning, TEXT("%s: %s cannot simulate physics (no simple collision?)."), *GetNameSafe(GetOwner()), *Mesh->GetName());
	}
	return bReleased;
}
