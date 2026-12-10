#include "ServiceAutomatonProfile.h"

#include "ServiceTask.h"
#include "Misc/DataValidation.h"

#define LOCTEXT_NAMESPACE "ServiceAutomatonProfile"

const FServiceRequest* UServiceAutomatonProfile::FindRequest(FName RequestId) const
{
	return Requests.FindByPredicate([RequestId](const FServiceRequest& Request) { return Request.Id == RequestId; });
}

#if WITH_EDITOR
EDataValidationResult UServiceAutomatonProfile::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	TSet<FName> Seen;
	for (const FServiceRequest& Request : Requests)
	{
		if (Request.Id.IsNone())
		{
			Context.AddError(LOCTEXT("NoId", "A request has no Id."));
			Result = EDataValidationResult::Invalid;
		}
		else if (Seen.Contains(Request.Id))
		{
			Context.AddError(FText::Format(LOCTEXT("DupId", "Request id {0} is used twice."), FText::FromName(Request.Id)));
			Result = EDataValidationResult::Invalid;
		}
		Seen.Add(Request.Id);
		if (Request.Tasks.Num() == 0)
		{
			Context.AddWarning(FText::Format(LOCTEXT("NoTasks", "Request {0} has no step."), FText::FromName(Request.Id)));
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
