// Plays games with the real rules of the director (PacingModel.cpp) and its real settings (PacingSettings.cpp).
// What the ship and the player do is a guess: names in CAPITALS are to be replaced by what the first play tests show.
// Usage: see run_pacing.py.
#include "PacingModel.h"
#include "PacingSettings.h"
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>

namespace
{
	// From the config and the C++ defaults of the systems.
	constexpr double RANDOM_PROBLEM_MEAN = 337.0, RANDOM_PROBLEM_MIN = 112.0; // 4.5 and 1.5 game hours of 75 s
	constexpr double CAMPAIGN_INTERVAL = 600.0, NEST_INTERVAL = 60.0;
	// Guesses.
	constexpr double CALL_MEAN = 480.0, ESCALATION_MEAN = 900.0, APEX_MEAN = 3600.0;
	constexpr double OUTING_SHARE_WITH_NEST = 0.25, REVEAL_TURNS_BAD = 0.3;

	struct FHappening { double Time; std::string Kind; };

	struct FResult
	{
		std::vector<FHappening> Heavy;
		double InPhase[3] = {};
		double Longest = 0, Out = 0, LongestWait = 0, LongestCrest = 0;
		int PileUps = 0, Problems = 0, Reveals = 0, Crests = 0, Nudges = 0;
	};

	FResult Play(unsigned Seed, double Seconds, bool bDirector, bool bTrace)
	{
		std::mt19937 Rng(Seed);
		auto Rand = [&](double A, double B) { return std::uniform_real_distribution<double>(A, B)(Rng); };
		auto Expo = [&](double Mean) { return std::exponential_distribution<double>(1.0 / Mean)(Rng); };
		const UPacingSettings Settings;
		FPacingModel Model;
		Model.Configure(Settings.Tuning, Settings.Kinds);
		Model.Reset();
		FResult R;

		double T = 0, Impulse = 0, Hold = 0, Fight = 0, RevealReady = 45, Push = 0, LastHeavyOut = 0, Held = 0;
		bool bOut = false, bNest = false;
		double SwitchAt = Rand(120, 300), Health = 1;
		std::map<std::string, double> FirstAsk;
		int KnownPhase = -1;

		auto Fear = [&](double Amount) { Impulse = std::min(0.9, Impulse + Amount); Hold = 3; };
		auto Trace = [&](const char* What) { if (bTrace) { std::printf("%6.0f  %-6s %.2f  %s\n", T, Model.GetPhase() == EPacingPhase::Calm ? "calm" : Model.GetPhase() == EPacingPhase::Rising ? "rising" : "crest", Model.GetIntensity(), What); } };
		auto Heavy = [&](const char* Kind)
		{
			for (const FHappening& Other : R.Heavy)
			{
				if (T - Other.Time < 20 && Other.Kind != Kind && Other.Kind != "Setback" && std::string(Kind) != "Setback") { ++R.PileUps; break; }
			}
			R.Heavy.push_back({ T, Kind });
			if (bOut) { R.Longest = std::max(R.Longest, T - LastHeavyOut); LastHeavyOut = T; }
			Trace(Kind);
		};
		// Returns the wait (0 = it happens now).
		auto Ask = [&](const char* Kind, const char* Asker)
		{
			const double Wait = bDirector ? Model.GetWait(Kind, Asker) : 0.0;
			const std::string Key = std::string(Kind) + Asker;
			if (Wait > 0) { FirstAsk.emplace(Key, T); }
			else
			{
				if (FirstAsk.count(Key) && Model.FindRule(Kind)->MaxWaitSeconds > 0) { R.LongestWait = std::max(R.LongestWait, T - FirstAsk[Key]); }
				FirstAsk.erase(Key);
				Model.Report(Kind, Asker);
			}
			return Wait;
		};

		double NextRandom = std::max(RANDOM_PROBLEM_MIN, Expo(RANDOM_PROBLEM_MEAN)), NextCampaign = 60, NextCall = Expo(CALL_MEAN);
		double NextWorse = Expo(ESCALATION_MEAN), NextApex = 1200 + Expo(APEX_MEAN), NextNest = 0, NextScare = 30, NextLife = 25;

		constexpr double Dt = 0.25;
		for (; T < Seconds; T += Dt)
		{
			if (Hold > 0) { Hold -= Dt; } else { Impulse = std::max(0.0, Impulse - 0.06 * Dt); }
			Model.SetMeasured(static_cast<float>(Impulse + (bOut ? 0.12 : 0.0) + (Fight > 0 ? 0.4 : 0.0)));
			Model.SetStrain("Health", static_cast<float>(std::clamp(1 - Health / 0.6, 0.0, 1.0)));
			Model.Tick(static_cast<float>(Dt));
			const int Phase = static_cast<int>(Model.GetPhase());
			R.InPhase[Phase] += Dt;
			if (Phase != KnownPhase) { KnownPhase = Phase; R.Crests += Phase == 2; Trace("---"); }
			if (Phase == 2) { R.LongestCrest = std::max<double>(R.LongestCrest, Model.GetPhaseTime()); }
			R.Out += bOut ? Dt : 0;

			if (T >= SwitchAt && Fight <= 0)
			{
				bOut = !bOut;
				bNest = bOut && Rand(0, 1) < OUTING_SHARE_WITH_NEST;
				SwitchAt = T + (bOut ? Rand(300, 900) : Rand(120, 420));
				LastHeavyOut = T;
				NextNest = T + 120;
				FirstAsk.clear();
				if (!bOut) { Health = std::min(1.0, Health + 0.4); }
			}
			if (T >= NextRandom)
			{
				if (const double Wait = Ask("Problem", "RandomIncident")) { NextRandom = T + Wait; Held += Wait; }
				else { Heavy("Problem"); Fear(0.2); ++R.Problems; const double Drawn = std::max(RANDOM_PROBLEM_MIN, Expo(RANDOM_PROBLEM_MEAN)), Caught = std::min(Held, Drawn - RANDOM_PROBLEM_MIN); Held -= Caught; NextRandom = T + Drawn - Caught; }
			}
			if (T >= NextCampaign)
			{
				if (Ask("Problem", "Campaign") > 0) { NextCampaign = T + 1; }
				else { Heavy("Problem"); Fear(0.2); ++R.Problems; NextCampaign = T + CAMPAIGN_INTERVAL; }
			}
			if (T >= NextWorse) { NextWorse = T + Expo(ESCALATION_MEAN); Model.Report("Setback", ""); Fear(0.25); Heavy("Setback"); }
			if (T >= NextCall) { if (const double Wait = Ask("Call", "Crew")) { NextCall = T + Wait; } else { NextCall = T + Expo(CALL_MEAN); Trace("Call"); } }
			if (bOut && T >= NextApex)
			{
				if (const double Wait = Ask("Apex", "Apex")) { NextApex = T + Wait; }
				else { Heavy("Apex"); Fear(0.5); Fight = Rand(30, 80); NextApex = T + 1200 + Expo(APEX_MEAN); }
			}
			if (bNest && T >= NextNest)
			{
				if (const double Wait = Ask("Spawn", "Nest")) { NextNest = T + Wait; }
				else { Heavy("Spawn"); Fear(0.35); Fight = std::max(Fight, Rand(8, 25)); NextNest = T + NEST_INTERVAL; }
			}
			Push = std::max(0.0, Push - Dt);
			if (bOut && T >= RevealReady && Fight <= 0 && Ask("Reveal", "Creatures") <= 0)
			{
				Heavy("Reveal"); Fear(0.35); ++R.Reveals;
				const double Aggression = 0.25 + (bDirector ? 0.15 * Model.GetRise01() + (Push > 0 ? 0.25 : 0) : 0);
				// The cooldown of the creatures, then the time one takes to find a place to show itself.
				RevealReady = T + 45 - 33 * Aggression + Expo(120 * (1.25 - Aggression));
				if (Rand(0, 1) < REVEAL_TURNS_BAD) { Fight = Rand(10, 30); Model.Report("Shock", ""); Fear(0.45); }
			}
			if (Fight > 0)
			{
				Fight -= Dt;
				if (std::fmod(T, 6.0) < Dt) { Model.Report("Shock", ""); Fear(0.6); Health = std::max(0.15, Health - 0.05); }
			}
			if (T >= NextScare)
			{
				if (const double Wait = Ask("Omen", "Ambience")) { NextScare = T + Wait; }
				else { NextScare = T + Rand(35, 75); Fear(0.08); Trace("Omen"); }
			}
			if (T >= NextLife) { if (const double Wait = Ask("Life", "Ship")) { NextLife = T + Wait; } else { NextLife = T + Rand(50, 120); } }
			if (const int Level = Model.TakeNudge(); Level > 0 && bDirector) { ++R.Nudges; Trace("nudge"); if (Level >= 2 && bOut) { Push = 45; RevealReady = std::min(RevealReady, T + Rand(5, 40)); } }
		}
		return R;
	}
}

namespace
{
	int Failures = 0;
	void Expect(bool bTrue, const char* What)
	{
		if (!bTrue) { ++Failures; std::printf("WRONG: %s\n", What); }
	}

	/** The promises of the director, one by one. */
	void CheckRules()
	{
		const UPacingSettings Settings;
		auto Fresh = [&] { FPacingModel M; M.Configure(Settings.Tuning, Settings.Kinds); M.Reset(); return M; };
		auto Run = [](FPacingModel& M, float Seconds) { for (float T = 0; T < Seconds; T += 0.1f) { M.Tick(0.1f); } };

		FPacingModel M = Fresh();
		Expect(M.GetWait("SomethingNew", "X") == 0, "a kind without a rule is never held");
		Expect(M.GetWait("Problem", "A") > 0, "no problem in the calm of the start");
		Expect(M.GetWait("Call", "A") == 0, "a call may come in a calm");
		Run(M, Settings.Tuning.StartCalmSeconds + 1);
		Expect(M.GetPhase() == EPacingPhase::Rising, "the start calm ends");
		Expect(M.GetWait("Problem", "A") == 0, "a problem fits at the start of a rise");
		M.Report("Problem", "A");
		const float Load = M.GetLoad();
		M.Report("Problem", "");
		Expect(M.GetLoad() == Load, "told twice, counted once");
		Expect(M.GetWait("Problem", "B") > 0 && M.GetWait("Spawn", "N") > 0, "nothing heavy right after it");

		// Held to the limit, by a moment that never gets better.
		M = Fresh();
		for (const char* Kind : { "Problem", "Spawn", "Apex", "Call" })
		{
			M = Fresh();
			M.SetMeasured(1);
			Run(M, 1);
			float Waited = 0;
			for (float Wait; (Wait = M.GetWait(Kind, "A")) > 0 && Waited < 2000; Waited += Wait) { Run(M, Wait); }
			const float Limit = M.FindRule(Kind)->MaxWaitSeconds;
			Expect(Waited >= Limit - 6 && Waited <= Limit + 6, "held to its limit, no longer");
		}
		M = Fresh();
		M.SetMeasured(1);
		Run(M, 1);
		for (float T = 0; T < 239; T += 1) { M.GetWait("Problem", "A"); M.GetWait("Apex", "B"); Run(M, 1); }
		Run(M, 3);
		Expect(M.GetWait("Problem", "A") == 0, "the first overdue goes");
		M.Report("Problem", "A");
		Expect(M.GetWait("Apex", "B") > 0, "the second waits its turn");

		M = Fresh();
		Run(M, 80);
		M.Report("Shock", "");
		M.Report("Setback", "");
		M.Report("Problem", "");
		Run(M, 0.2f);
		Expect(M.GetPhase() == EPacingPhase::Crest, "enough at once makes a crest");
		Run(M, 60);
		Expect(M.GetPhase() == EPacingPhase::Calm, "a crest is followed by a calm");
		const float Healthy = M.GetCalmLeft();
		M = Fresh();
		M.SetStrain("Health", 1);
		Run(M, 80);
		const float Ceiling = M.GetCeiling();
		M.SetStrain("Health", 0);
		Expect(M.GetCeiling() > Ceiling, "less fits for a wounded player");
		M.SetStrain("Health", 1);
		M.SetPhase(EPacingPhase::Crest);
		while (M.GetPhase() == EPacingPhase::Crest) { M.Tick(0.1f); }
		Expect(M.GetCalmLeft() > Healthy + 5, "a longer calm for a wounded player");

		M = Fresh();
		Run(M, 70);
		M.Relieve();
		Expect(M.GetPhase() == EPacingPhase::Calm, "something done ends a rise");
		M = Fresh();
		int Nudges = 0, Highest = 0;
		for (int T = 0; T < 520; ++T) { Run(M, 1); if (const int Level = M.TakeNudge()) { ++Nudges; Highest = Level; } }
		Expect(Nudges == 4 && Highest == 3, "silences are filled, harder and harder, up to 3");
		Run(M, 30);
		Expect(M.GetPhase() == EPacingPhase::Calm, "a rise that leads nowhere falls back");
	}
}

int main(int Count, char** Args)
{
	const std::string Mode = Count > 1 ? Args[1] : "";
	if (Mode == "rules")
	{
		CheckRules();
		return Failures;
	}
	if (Mode == "trace")
	{
		Play(Count > 2 ? std::atoi(Args[2]) : 1, 3600, true, true);
		return 0;
	}
	const int Games = Count > 2 ? std::atoi(Args[2]) : 100;
	const double Hours = 3;
	for (const bool bDirector : { false, true })
	{
		FResult S;
		double Longest = 0;
		int Heavy = 0;
		for (int Game = 0; Game < Games; ++Game)
		{
			const FResult R = Play(1000 + Game, Hours * 3600, bDirector, false);
			Heavy += static_cast<int>(R.Heavy.size()); S.PileUps += R.PileUps; S.Problems += R.Problems; S.Reveals += R.Reveals; S.Crests += R.Crests; S.Nudges += R.Nudges;
			for (int P = 0; P < 3; ++P) { S.InPhase[P] += R.InPhase[P]; }
			Longest += R.Longest;
			S.LongestWait = std::max(S.LongestWait, R.LongestWait);
			S.LongestCrest = std::max(S.LongestCrest, R.LongestCrest);
		}
		const double H = Games * Hours;
		std::printf("director=%d heavy_per_hour=%.2f pileups_per_hour=%.3f problems_per_hour=%.3f reveals_per_hour=%.2f crests_per_hour=%.2f nudges_per_hour=%.2f longest_silence_out_min=%.2f calm=%.3f rising=%.3f crest=%.3f longest_wait=%.0f longest_crest=%.0f\n",
			bDirector, Heavy / H, S.PileUps / H, S.Problems / H, S.Reveals / H, S.Crests / H, S.Nudges / H, Longest / Games / 60,
			S.InPhase[0] / H / 3600, S.InPhase[1] / H / 3600, S.InPhase[2] / H / 3600, S.LongestWait, S.LongestCrest);
	}
}
