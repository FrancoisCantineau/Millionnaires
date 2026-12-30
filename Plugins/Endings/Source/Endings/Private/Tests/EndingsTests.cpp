#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/ISaveable.h"
#include "EndingScriptAsset.h"
#include "EndingSubsystem.h"
#include "EndingsSettings.h"
#include "EndingsTags.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "NativeGameplayTags.h"
#include "StructUtils/InstancedStruct.h"
#include "Time/GameClockSubsystem.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckEndings_Learned, "GameCheck.Endings.Learned");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckEndings_Lost, "GameCheck.Endings.Lost");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckEndings_Call, "GameCheck.Endings.Know.Call");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckEndings_Signature, "GameCheck.Endings.Know.Signature");

namespace EndingsTests
{
	const FName Office = TEXT("Office");
	const FName Beacon = TEXT("Beacon");

	void AddPage(FEndingEpilogue& Epilogue, const TCHAR* Words, FName Fact, int32 Min, int32 Max)
	{
		FEndingPage& Page = Epilogue.Pages.AddDefaulted_GetRef();
		Page.Text = FText::FromString(Words);
		if (!Fact.IsNone())
		{
			FEndingCondition& Condition = Page.Conditions.AddDefaulted_GetRef();
			Condition.Fact = Fact;
			Condition.Min = Min;
			Condition.Max = Max;
		}
	}

	/** Send the call (signed, or from the beacon), a day of waiting, then open the door. */
	UEndingScriptAsset* MakeScript(FGameTestObjects& Objects)
	{
		UEndingScriptAsset* Script = Objects.Make<UEndingScriptAsset>();
		Script->StartsWith.AddTag(TAG_GameCheckEndings_Call);

		FEndingChoice Send;
		Send.Id = TEXT("Send");
		Send.GoesTo = TEXT("Coming");
		FEndingNeed& Signature = Send.Needs.AddDefaulted_GetRef();
		Signature.Knows = TAG_GameCheckEndings_Signature;
		Signature.NotAskedAt.Add(Beacon);
		Signature.Missing = FText::FromName(Signature.Knows.GetTagName());

		FEndingChoice Open;
		Open.Id = TEXT("Open");
		Open.Ending = TEXT("Door");

		FEndingStage& Decision = Script->Stages.AddDefaulted_GetRef();
		Decision.Id = TEXT("Decision");
		Decision.Choices.Add(Send);
		FEndingStage& Coming = Script->Stages.AddDefaulted_GetRef();
		Coming.Id = TEXT("Coming");
		Coming.WaitHours = 24.f;
		Coming.AfterWait = TEXT("Docked");
		FEndingStage& Docked = Script->Stages.AddDefaulted_GetRef();
		Docked.Id = TEXT("Docked");
		Docked.Choices.Add(Open);

		FEndingCounter& Lost = Script->Counters.AddDefaulted_GetRef();
		Lost.Fact = TEXT("Lost");
		Lost.Event = TAG_GameCheckEndings_Lost.GetTag().GetTagName();
		Lost.bOncePerName = true;

		FEndingEpilogue& Door = Script->Epilogues.AddDefaulted_GetRef();
		Door.Id = TEXT("Door");
		AddPage(Door, TEXT("Always"), NAME_None, 0, 0);
		AddPage(Door, TEXT("Two lost"), TEXT("Lost"), 2, 2);
		AddPage(Door, TEXT("Nobody lost"), TEXT("Lost"), 0, 0);
		AddPage(Door, TEXT("Sent"), TEXT("Send"), 1, -1);
		return Script;
	}

	/** Declared before the world: the subsystem reads them when it is made. */
	struct FSettings
	{
		FGameTestObjects Objects;
		UEndingsSettings* Settings = GetMutableDefault<UEndingsSettings>();
		TGuardValue<TSoftObjectPtr<UEndingScriptAsset>> Script{ Settings->Script, TSoftObjectPtr<UEndingScriptAsset>(MakeScript(Objects)) };
		TGuardValue<FName> Learned{ Settings->KnowledgeEvent, TAG_GameCheckEndings_Learned.GetTag().GetTagName() };
		TGuardValue<float> Delay{ Settings->EpilogueDelay, 1.f };
	};

	void Learn(const FGameTestWorld& Test, const FGameplayTag& Knowledge)
	{
		Test.Game<UGameplayEventBus>()->PublishEventWithDetails(TAG_GameCheckEndings_Learned, nullptr, FGameplayTagContainer(Knowledge));
	}

	bool IsAt(const UEndingSubsystem& Endings, const TCHAR* Stage)
	{
		return Endings.GetStage() && Endings.GetStage()->Id == FName(Stage);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckEndingsDecision, "GameCheck.Endings.Decision", GameTest::Flags)
bool FGameCheckEndingsDecision::RunTest(const FString& Parameters)
{
	using namespace EndingsTests;
	const FSettings Settings;
	FGameTestWorld Test;
	UEndingSubsystem* Endings = Test.Begin(*this) ? Test.Game<UEndingSubsystem>() : nullptr;
	if (!Endings)
	{
		return false;
	}
	FText Answer;
	TestTrue(TEXT("Nothing to decide at first"), !Endings->GetStage() && Endings->GetOffers(Beacon).IsEmpty());
	Learn(Test, TAG_GameCheckEndings_Signature);
	TestTrue(TEXT("The wrong knowledge starts nothing"), !Endings->GetStage());
	Endings->ResetEndings();

	Learn(Test, TAG_GameCheckEndings_Call);
	TestTrue(TEXT("The decision begins"), IsAt(*Endings, TEXT("Decision")));
	const TArray<FEndingOffer> AtOffice = Endings->GetOffers(Office);
	const TArray<FEndingOffer> AtBeacon = Endings->GetOffers(Beacon);
	TestTrue(TEXT("Shown at the office, the signature is missing"), AtOffice.Num() == 1 && !AtOffice[0].IsOpen());
	TestTrue(TEXT("The beacon asks for none"), AtBeacon.Num() == 1 && AtBeacon[0].IsOpen());
	TestTrue(TEXT("Refused, and told why"), !Endings->Choose(TEXT("Send"), Office, nullptr, Answer) && !Answer.IsEmpty() && Endings->GetFact(TEXT("Send")) == 0);

	const FGameTestEvent Chosen(Test, EndingsTags::Event_Ending_Chosen);
	Learn(Test, TAG_GameCheckEndings_Signature);
	TestTrue(TEXT("Signed: it goes"), Endings->Choose(TEXT("Send"), Office, nullptr, Answer) && Chosen.Num() == 1 && Chosen.LastName() == FName(TEXT("Send")));
	TestTrue(TEXT("Help is on its way"), IsAt(*Endings, TEXT("Coming")) && Endings->GetWaitLeft() > 0.0 && Endings->GetOffers(Office).IsEmpty());
	Test.PassTime(Endings->GetWaitLeft() * 0.5);
	TestTrue(TEXT("Half way: not yet"), IsAt(*Endings, TEXT("Coming")));
	Test.PassTime(Endings->GetWaitLeft() + 1.0);
	TestTrue(TEXT("There at last"), IsAt(*Endings, TEXT("Docked")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckEndingsEpilogue, "GameCheck.Endings.Epilogue", GameTest::Flags)
bool FGameCheckEndingsEpilogue::RunTest(const FString& Parameters)
{
	using namespace EndingsTests;
	const FSettings Settings;
	FGameTestWorld Test;
	UEndingSubsystem* Endings = Test.Begin(*this) ? Test.Game<UEndingSubsystem>() : nullptr;
	if (!Endings)
	{
		return false;
	}
	UGameplayEventBus* Bus = Test.Game<UGameplayEventBus>();
	for (const TCHAR* Name : { TEXT("One"), TEXT("Two"), TEXT("One") })
	{
		Bus->PublishEventWithDetails(TAG_GameCheckEndings_Lost, nullptr, FGameplayTagContainer(), 0.f, FName(Name));
	}
	TestEqual(TEXT("The same one counts once"), Endings->GetFact(TEXT("Lost")), 2);

	FText Answer;
	Learn(Test, TAG_GameCheckEndings_Call);
	Endings->Choose(TEXT("Send"), Beacon, nullptr, Answer);
	Endings->EndWait();

	TArray<FString> Pages;
	int32 Shown = 0;
	const FDelegateHandle Handle = Endings->OnShow.AddLambda([&Pages, &Shown](const FEndingShow& Show)
	{
		++Shown;
		for (const FText& Page : Show.Pages)
		{
			Pages.Add(Page.ToString());
		}
	});
	TestTrue(TEXT("The door opens"), Endings->Choose(TEXT("Open"), Office, nullptr, Answer));
	TestTrue(TEXT("Time to read the answer, nothing else to choose"), Shown == 0 && Endings->GetOffers(Office).IsEmpty());

	const APawn* Player = Test.AddPlayer();
	if (!TestNotNull(TEXT("A player"), Player))
	{
		return false;
	}
	bool bAboutPlayer = false;
	Bus->SubscribeNative(EndingsTags::Event_Ending_Begins, Bus, [&bAboutPlayer, Player](const FEventContext& Context)
	{
		bAboutPlayer = Context.Instigator.Get() == Player;
	});
	Test.GetPlayer()->SetIgnoreMoveInput(true);
	Test.Tick(1.5f);
	TestEqual(TEXT("Fallen meanwhile: it waits"), Shown, 0);
	Test.GetPlayer()->SetIgnoreMoveInput(false);
	Test.Tick(1.5f);
	TestTrue(TEXT("What the player was using lets go"), bAboutPlayer);
	TestTrue(TEXT("The epilogue comes, once"), Shown == 1 && Endings->HasSeen(TEXT("Door")));
	TestTrue(TEXT("Only what is true in this game"), Pages == TArray<FString>({ TEXT("Always"), TEXT("Two lost"), TEXT("Sent") }));
	TestTrue(TEXT("The game goes on: the door is still closed"), IsAt(*Endings, TEXT("Docked")) && Endings->GetOffers(Office).Num() == 1);
	Endings->OnShow.Remove(Handle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckEndingsSave, "GameCheck.Endings.Save", GameTest::Flags)
bool FGameCheckEndingsSave::RunTest(const FString& Parameters)
{
	using namespace EndingsTests;
	const FSettings Settings;
	FInstancedStruct Saved;
	double Left = 0.0;
	{
		FGameTestWorld Test;
		UEndingSubsystem* Endings = Test.Begin(*this) ? Test.Game<UEndingSubsystem>() : nullptr;
		if (!Endings)
		{
			return false;
		}
		FText Answer;
		Learn(Test, TAG_GameCheckEndings_Call);
		Endings->Choose(TEXT("Send"), Beacon, nullptr, Answer);
		Test.PassTime(Endings->GetWaitLeft() * 0.25);
		Left = Endings->GetWaitLeft();
		Saved = ISaveable::Execute_CaptureState(Endings);
	}
	FGameTestWorld Test;
	UEndingSubsystem* Endings = Test.Begin(*this) ? Test.Game<UEndingSubsystem>() : nullptr;
	if (!Endings)
	{
		return false;
	}
	ISaveable::Execute_RestoreState(Endings, Saved);
	TestTrue(TEXT("Still on its way"), Left > 0.0 && IsAt(*Endings, TEXT("Coming")) && Endings->GetFact(TEXT("Send")) == 1);
	TestTrue(TEXT("The same time left"), FMath::IsNearlyEqual(Endings->GetWaitLeft(), Left, 1.0));
	Test.PassTime(Left + 1.0);
	TestTrue(TEXT("It arrives"), IsAt(*Endings, TEXT("Docked")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
