#include "StealthSettings.h"

UStealthSettings::UStealthSettings()
{
	StepNoises = { TEXT("Footstep"), TEXT("Landing") };
	BlockedWhileHidden = { TEXT("Action.Interact"), TEXT("Action.Jump"), TEXT("Action.Prone"), TEXT("Action.Sprint"), TEXT("Traversal.Move") };
	LeaveActions = { TEXT("Action.Interact"), TEXT("Action.Jump") };
}
