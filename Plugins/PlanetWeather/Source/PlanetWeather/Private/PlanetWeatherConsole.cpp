#include "PlanetWeatherEventDefinition.h"
#include "PlanetWeatherLog.h"
#include "PlanetWeatherSubsystem.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace
{
	UPlanetWeatherSubsystem* GetWeather(UWorld* World)
	{
		return World ? UPlanetWeatherSubsystem::Get(World) : nullptr;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GPlanetWeatherList(
	TEXT("weather.list"),
	TEXT("Lists the weather events (forecast and running), the effect channels and the known definitions."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UPlanetWeatherSubsystem* Weather = GetWeather(World);
		if (!Weather)
		{
			return;
		}
		UE_LOG(LogPlanetWeather, Display, TEXT("Next random forecast in %.0f game s."), Weather->GetSecondsToNextRoll());
		for (const FPlanetWeatherForecast& Forecast : Weather->GetForecasts())
		{
			UE_LOG(LogPlanetWeather, Display, TEXT("  %s  (%.2f, ends in %.2f h)  id %s"), *Forecast.StatusText.ToString(),
				Forecast.Intensity, Forecast.HoursUntilEnd, *Forecast.Id.ToString());
		}
		for (const TPair<FGameplayTag, float>& Pair : Weather->GetEffects())
		{
			UE_LOG(LogPlanetWeather, Display, TEXT("  %s = %.2f"), *Pair.Key.ToString(), Pair.Value);
		}
		for (const UPlanetWeatherEventDefinition* Definition : Weather->GetDefinitions())
		{
			if (Definition)
			{
				UE_LOG(LogPlanetWeather, Display, TEXT("  def %s  kind %s  weight %.1f  from day %d%s"), *Definition->GetName(),
					*Definition->Kind.ToString(), Definition->Weight, Definition->MinDay, Definition->bRandom ? TEXT("") : TEXT("  (manual)"));
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GPlanetWeatherForce(
	TEXT("weather.force"),
	TEXT("weather.force <asset name or kind tag> [lead hours, default 0]: forecasts an event (0 = starts now)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UPlanetWeatherSubsystem* Weather = GetWeather(World);
		if (!Weather || Args.Num() == 0)
		{
			return;
		}
		const float Lead = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.f;
		for (UPlanetWeatherEventDefinition* Definition : Weather->GetDefinitions())
		{
			if (Definition && (Definition->GetName().Equals(Args[0], ESearchCase::IgnoreCase)
				|| Definition->Kind.ToString().Equals(Args[0], ESearchCase::IgnoreCase)
				|| Definition->Kind.ToString().EndsWith(TEXT(".") + Args[0], ESearchCase::IgnoreCase)))
			{
				Weather->ForceEvent(Definition, Lead);
				return;
			}
		}
		UE_LOG(LogPlanetWeather, Warning, TEXT("No weather event %s (see weather.list)."), *Args[0]);
	}));

static FAutoConsoleCommandWithWorldAndArgs GPlanetWeatherStop(
	TEXT("weather.stop"),
	TEXT("weather.stop [now]: ends every weather event (fades out, or at once with 'now')."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UPlanetWeatherSubsystem* Weather = GetWeather(World))
		{
			Weather->StopAll(Args.Num() > 0 && Args[0].Equals(TEXT("now"), ESearchCase::IgnoreCase));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GPlanetWeatherStrike(
	TEXT("weather.strike"),
	TEXT("weather.strike [strength 0..1]: a lightning strike now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UPlanetWeatherSubsystem* Weather = GetWeather(World))
		{
			Weather->TriggerStrike(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 1.f);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GPlanetWeatherGlitch(
	TEXT("weather.glitch"),
	TEXT("weather.glitch [strength 0..1] [seconds]: an interference burst now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UPlanetWeatherSubsystem* Weather = GetWeather(World))
		{
			Weather->TriggerGlitch(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 1.f, Args.Num() > 1 ? FCString::Atof(*Args[1]) : -1.f);
		}
	}));

static FAutoConsoleCommandWithArgs GPlanetWeatherDebug(
	TEXT("weather.debug"),
	TEXT("weather.debug 0/1: weather state on screen."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		UPlanetWeatherSubsystem::bDebugDraw = Args.Num() == 0 || FCString::Atoi(*Args[0]) != 0;
	}));
