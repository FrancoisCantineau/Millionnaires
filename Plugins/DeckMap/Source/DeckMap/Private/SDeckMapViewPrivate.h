#pragma once

// Shared by the SDeckMapView*.cpp files (SDeckMapView is split by topic).

#include "CoreMinimal.h"
#include "DeckMapTypes.h"

namespace DeckMapViewPrivate
{
	inline FLinearColor WithAlpha(FLinearColor C, float A)
	{
		C.A = A;
		return C;
	}

	inline FLinearColor Scale(const FLinearColor& C, float S)
	{
		return FLinearColor(C.R * S, C.G * S, C.B * S, C.A);
	}

	inline FString MarkerKey(const FDeckMapMarker& M)
	{
		return M.Source.ToString() + TEXT("/") + M.Id.ToString();
	}

	inline constexpr float RailWidth = 150.f;
}
