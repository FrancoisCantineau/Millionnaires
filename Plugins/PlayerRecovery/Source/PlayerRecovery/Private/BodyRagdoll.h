#pragma once

class AActor;

/** Physics of a body lying in the level (private to the module). */
namespace BodyCarry
{
	/** Stops the ragdoll and brings the mesh back on the body's root (before moving it). */
	void FreezeRagdoll(AActor* Body);

	/** The body stays down: no capsule, no movement, the mesh ragdolls. */
	void LayDown(AActor* Body);
}
