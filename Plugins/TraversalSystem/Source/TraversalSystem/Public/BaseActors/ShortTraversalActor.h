// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TraversalActor.h"
#include "ShortTraversalActor.generated.h"

/** Traversal actor crossed in one montage (vault, small step). */
UCLASS()
class TRAVERSALSYSTEM_API AShortTraversalActor : public ATraversalActor
{
	GENERATED_BODY()

public :

	virtual UAnimMontage* GetMontageForContext(float Input, ETraversalHand Hand, bool bExiting, bool bEnter, bool bIsEntry, bool bIsExit) const override;
};
