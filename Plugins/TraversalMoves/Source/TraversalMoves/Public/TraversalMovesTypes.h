#pragma once

#include "CoreMinimal.h"
#include "TraversalMovesTypes.generated.h"

/** The move that currently drives the body (prone is a stance, see IsProne). */
UENUM(BlueprintType)
enum class ETraversalMoveState : uint8
{
	None,
	/** Climbing onto a ledge (or out of a hang, or off the top of a ladder). */
	Mantling,
	/** Going over a low obstacle and landing behind it. */
	Vaulting,
	/** Hanging from a ledge by the hands. */
	Hanging,
	/** On a ladder. */
	Ladder,
	/** Sliding on the floor after a sprint. */
	Sliding
};

/** A ledge found in front of the character (FindLedge). */
USTRUCT(BlueprintType)
struct TRAVERSALMOVES_API FTraversalLedge
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	bool bValid = false;

	/** Point of the wall face just under the lip. */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	FVector WallPoint = FVector::ZeroVector;

	/** Horizontal normal of the wall face (points toward the character). */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	FVector WallNormal = FVector::ZeroVector;

	/** Point on the top surface, just behind the lip. */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	FVector TopPoint = FVector::ZeroVector;

	/** Height of the top above the character's feet (cm). */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	float Height = 0.0f;

	/** Where the capsule centre ends up after climbing (mantle). */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	FVector StandLocation = FVector::ZeroVector;

	/** Only a crouched body fits on top (low ceiling, duct mouth). */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	bool bNeedsCrouch = false;

	/** A mantle is possible (room on top, path clear). */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	bool bCanMantle = false;

	/** Hands can hold it (no NoLedgeHang tag). */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	bool bCanHang = false;

	/** A vault is possible (thin obstacle, floor behind it). */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	bool bCanVault = false;

	/** Where the capsule centre lands after a vault. */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	FVector VaultLandLocation = FVector::ZeroVector;

	/** Vault path: above the near edge, then beyond the far edge. */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	FVector VaultOverPoint = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	FVector VaultBeyondPoint = FVector::ZeroVector;

	/** The actor the ledge belongs to (a crate, a catwalk...). */
	UPROPERTY(BlueprintReadOnly, Category = "Traversal")
	TObjectPtr<AActor> Actor = nullptr;
};
