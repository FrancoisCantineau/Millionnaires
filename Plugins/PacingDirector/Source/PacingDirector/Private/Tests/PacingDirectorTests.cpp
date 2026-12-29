#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Beat/GameplayBeatSubsystem.h"
#include "PacingDirectorSubsystem.h"
#include "PacingSettings.h"

/** The rules themselves are measured outside of the engine (Tools/Pacing): here, that the game asks and obeys. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckPacingHold, "GameCheck.Pacing.Hold", GameTest::Flags)
bool FGameCheckPacingHold::RunTest(const FString& Parameters)
{
	static const FName Kind(TEXT("GameCheckScare"));
	static const FName Asker(TEXT("GameCheck"));
	FPacingKindRule Rule;
	Rule.Kind = Kind;
	Rule.Load = 0.3f;
	UPacingSettings* Settings = GetMutableDefault<UPacingSettings>();
	const TGuardValue<TArray<FPacingKindRule>> Kinds(Settings->Kinds, TArray<FPacingKindRule>{ Rule });
	const TGuardValue<FPacingTuning> Tuning(Settings->Tuning, FPacingTuning());

	FGameTestWorld Test;
	UPacingDirectorSubsystem* Director = Test.Begin(*this) ? Test.World<UPacingDirectorSubsystem>() : nullptr;
	if (!Director)
	{
		return false;
	}
	Director->SetEnabled(true);
	Director->ForcePhase(EPacingPhase::Calm);
	TestTrue(TEXT("Nothing strikes in the calm"), UGameplayBeatSubsystem::GetWait(Test.GetWorld(), Kind, Asker) > 0.f);
	TestEqual(TEXT("What it does not know is never held"), UGameplayBeatSubsystem::GetWait(Test.GetWorld(), TEXT("GameCheckUnknown"), Asker), 0.f);

	Director->ForcePhase(EPacingPhase::Rising);
	TestEqual(TEXT("Free to strike in the rise"), UGameplayBeatSubsystem::GetWait(Test.GetWorld(), Kind, Asker), 0.f);
	const float Before = Director->GetIntensity();
	UGameplayBeatSubsystem::Report(Test.GetWorld(), Kind, Asker);
	TestTrue(TEXT("Each strike raises the tension"), Director->GetIntensity() > Before);

	Director->ForcePhase(EPacingPhase::Crest);
	TestTrue(TEXT("No more on top of the crest"), UGameplayBeatSubsystem::GetWait(Test.GetWorld(), Kind, Asker) > 0.f);
	Director->SetEnabled(false);
	TestEqual(TEXT("Switched off, it holds nothing"), UGameplayBeatSubsystem::GetWait(Test.GetWorld(), Kind, Asker), 0.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
