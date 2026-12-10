// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ShipData.h"
#include "Engine/DataAsset.h"
#include "RoomDataAsset.generated.h"

/** A room the map generator can place: its class, size, door slots and zone type. */
UCLASS()
class SHIPWORLD_API URoomDataAsset : public UDataAsset
{
	GENERATED_BODY()

public :
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rooms")
	FRoomStruct RoomDataStruct;
};
