// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/Ennemy/Ability/Conditions/HealthTresholdCondition.h"

#include "FunctionLibrary/HealthLibrary.h"

bool UHealthTresholdCondition::CheckCondition_Implementation(AActor* Owner) const
{
	if (!Owner)
	{
		return false;
	}
	float CurrentHealthPercent = GetHealthPercent(Owner);
	
	return CurrentHealthPercent >= MinHealthPercent && 
		   CurrentHealthPercent <= MaxHealthPercent;
}

float UHealthTresholdCondition::GetHealthPercent(AActor* Owner) const
{
	return UHealthLibrary::GetHealthPercent(Owner);
}
