#pragma once

// Shared by the ShopKiosk*.cpp files (AShopKiosk is split by topic).

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"

namespace ShopKioskPrivate
{
	/** The gripper holds items from above: it targets this far over them. */
	inline constexpr float GripOffset = 12.f;

	inline UStaticMeshComponent* MakeMesh(AActor* Owner, const TCHAR* Name, USceneComponent* Parent, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Component = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetupAttachment(Parent);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		if (Mesh)
		{
			Component->SetStaticMesh(Mesh);
		}
		return Component;
	}

	inline USceneComponent* MakeScene(AActor* Owner, const TCHAR* Name, USceneComponent* Parent, const FVector& Location)
	{
		USceneComponent* Component = Owner->CreateDefaultSubobject<USceneComponent>(Name);
		Component->SetupAttachment(Parent);
		Component->SetRelativeLocation(Location);
		return Component;
	}

	inline FGameplayTag RuntimeTag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(Name), /*ErrorIfNotFound*/ false);
	}
}
