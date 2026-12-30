#include "StoryArchiveAsset.h"

const FStoryFragment* UStoryArchiveAsset::FindFragment(FName Id) const
{
	return Fragments.FindByPredicate([Id](const FStoryFragment& Fragment) { return Fragment.Id == Id; });
}

const FStoryThread* UStoryArchiveAsset::FindThread(const FGameplayTag& Tag) const
{
	return Threads.FindByPredicate([&Tag](const FStoryThread& Thread) { return Thread.Tag == Tag; });
}
