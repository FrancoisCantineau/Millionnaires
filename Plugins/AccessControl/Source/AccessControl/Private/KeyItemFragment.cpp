#include "KeyItemFragment.h"

bool UKeyItemFragment::Opens(const FGameplayTag& RequiredKey) const
{
	if (!RequiredKey.IsValid())
	{
		return false;
	}
	// RequiredKey "Key.Quarters.Cabin12" matches a key id "Key.Quarters" (its parent).
	for (const FGameplayTag& KeyId : OpensKeyIds)
	{
		if (RequiredKey.MatchesTag(KeyId))
		{
			return true;
		}
	}
	return false;
}
