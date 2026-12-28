#include "TerminalCommandHandler.h"

#include "Engine/World.h"

FTerminalCommandResult UTerminalCommandHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	return FTerminalCommandResult::Fail();
}

FTerminalCommandStatus UTerminalCommandHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	return FTerminalCommandStatus();
}

TArray<FTerminalEntry> UTerminalCommandHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	return TArray<FTerminalEntry>();
}

int32 UTerminalCommandHandler::GetMatchDepth(const FGameplayTag& Tag) const
{
	int32 Best = -1;
	for (const FGameplayTag& Handled : Commands)
	{
		if (Tag.MatchesTag(Handled))
		{
			TArray<FString> Parts;
			Handled.ToString().ParseIntoArray(Parts, TEXT("."));
			Best = FMath::Max(Best, Parts.Num());
		}
	}
	return Best;
}

UWorld* UTerminalCommandHandler::GetWorld() const
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}
	const UObject* Outer = GetOuter();
	return Outer ? Outer->GetWorld() : nullptr;
}

bool UTerminalCredentialProvider::HoldsBadge_Implementation(AActor* User, FGameplayTag Badge) const
{
	return false;
}

UWorld* UTerminalCredentialProvider::GetWorld() const
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}
	const UObject* Outer = GetOuter();
	return Outer ? Outer->GetWorld() : nullptr;
}
