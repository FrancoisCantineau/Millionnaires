// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ContextCameraSetupDataAsset.generated.h"

/** Camera setup of a context: view target or not, blend time, yaw and pitch limits, neck turn limits and responsiveness. */
UCLASS()
class CONTEXTFRAMEWORK_API UContextCameraSetupDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

	public:

	UPROPERTY(EditDefaultsOnly)
	bool bUseViewTarget = false;

	UPROPERTY(EditDefaultsOnly)
	float BlendTime = 0.3f;
	
	UPROPERTY(EditDefaultsOnly)
	float CameraYawMin = -180.f;

	UPROPERTY(EditDefaultsOnly)
	float CameraYawMax = 180.f;

	UPROPERTY(EditDefaultsOnly)
	float CameraPitchMin = -89.f;

	UPROPERTY(EditDefaultsOnly)
	float CameraPitchMax = 89.f;
	
	UPROPERTY(EditDefaultsOnly)
	float NeckYawLimit= 35.f;

	UPROPERTY(EditDefaultsOnly)
	float NeckPitchLimit= 25.f;

	UPROPERTY(EditDefaultsOnly)
	float NeckResponsiveness = 6.f;

	UPROPERTY(EditDefaultsOnly)
	float NeckDeadZone = 1.5f;
};
