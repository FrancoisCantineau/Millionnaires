#include "EndingScriptAsset.h"

const FEndingStage* UEndingScriptAsset::FindStage(FName Id) const
{
	return Id.IsNone() ? nullptr : Stages.FindByPredicate([Id](const FEndingStage& Stage) { return Stage.Id == Id; });
}

const FEndingEpilogue* UEndingScriptAsset::FindEpilogue(FName Id) const
{
	return Id.IsNone() ? nullptr : Epilogues.FindByPredicate([Id](const FEndingEpilogue& Epilogue) { return Epilogue.Id == Id; });
}
