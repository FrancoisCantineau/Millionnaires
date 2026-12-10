#include "DeckMapGeometry.h"

namespace
{
	FVector2D RotateAround(const FDeckMapRoom& Room, double LX, double LY)
	{
		const double A = FMath::DegreesToRadians(static_cast<double>(Room.Rotation));
		const FVector2D C = Room.GetCenter();
		return FVector2D(C.X + LX * FMath::Cos(A) - LY * FMath::Sin(A), C.Y + LX * FMath::Sin(A) + LY * FMath::Cos(A));
	}

	void AddEllipse(const FDeckMapRoom& Room, double A, double B, int32 Segments, TArray<FVector2D>& Out)
	{
		for (int32 i = 0; i < Segments; ++i)
		{
			const double Q = 2.0 * PI * i / Segments;
			Out.Add(RotateAround(Room, A * FMath::Cos(Q), B * FMath::Sin(Q)));
		}
	}
}

namespace DeckMapGeometry
{
	EDeckMapShape ShapeFromString(const FString& Shape)
	{
		if (Shape.Equals(TEXT("round"), ESearchCase::IgnoreCase)) return EDeckMapShape::Round;
		if (Shape.Equals(TEXT("chamfer"), ESearchCase::IgnoreCase)) return EDeckMapShape::Chamfer;
		if (Shape.Equals(TEXT("ellipse"), ESearchCase::IgnoreCase)) return EDeckMapShape::Ellipse;
		if (Shape.Equals(TEXT("ring"), ESearchCase::IgnoreCase)) return EDeckMapShape::Ring;
		if (Shape.Equals(TEXT("arc"), ESearchCase::IgnoreCase)) return EDeckMapShape::Arc;
		return EDeckMapShape::Rect;
	}

	void BuildOutline(const FDeckMapRoom& Room, FDeckMapOutline& Out, int32 Segments)
	{
		Out = FDeckMapOutline();
		const double W = FMath::Max(Room.Size.X, 0.1);
		const double H = FMath::Max(Room.Size.Y, 0.1);
		const double HW = W * 0.5;
		const double HH = H * 0.5;
		// Small rooms do not need 40 points.
		const int32 Seg = FMath::Clamp(FMath::RoundToInt(FMath::Max(W, H) * 1.5), 12, FMath::Max(12, Segments));

		switch (Room.Shape)
		{
		case EDeckMapShape::Ellipse:
			AddEllipse(Room, HW, HH, Seg, Out.Outer);
			break;

		case EDeckMapShape::Round:
		{
			const double K = FMath::Min(W, H) * 0.22;
			const int32 CornerSteps = 4;
			// Corner centres, clockwise on the plan starting top-right (Y down).
			const FVector2D Centres[4] = {
				FVector2D(HW - K, -HH + K), FVector2D(HW - K, HH - K), FVector2D(-HW + K, HH - K), FVector2D(-HW + K, -HH + K) };
			const double StartAngles[4] = { -90.0, 0.0, 90.0, 180.0 };
			for (int32 c = 0; c < 4; ++c)
			{
				for (int32 s = 0; s <= CornerSteps; ++s)
				{
					const double Q = FMath::DegreesToRadians(StartAngles[c] + 90.0 * s / CornerSteps);
					Out.Outer.Add(RotateAround(Room, Centres[c].X + K * FMath::Cos(Q), Centres[c].Y + K * FMath::Sin(Q)));
				}
			}
			break;
		}

		case EDeckMapShape::Chamfer:
		{
			const double K = FMath::Min(W, H) * 0.22;
			const FVector2D P[8] = {
				FVector2D(-HW + K, -HH), FVector2D(HW - K, -HH), FVector2D(HW, -HH + K), FVector2D(HW, HH - K),
				FVector2D(HW - K, HH), FVector2D(-HW + K, HH), FVector2D(-HW, HH - K), FVector2D(-HW, -HH + K) };
			for (const FVector2D& L : P)
			{
				Out.Outer.Add(RotateAround(Room, L.X, L.Y));
			}
			break;
		}

		case EDeckMapShape::Ring:
		{
			const double T = FMath::Max(1.0, FMath::Min3(static_cast<double>(Room.Thickness), HW - 0.5, HH - 0.5));
			Out.bBand = true;
			Out.bClosed = true;
			AddEllipse(Room, HW, HH, Seg, Out.Outer);
			AddEllipse(Room, HW - T, HH - T, Seg, Out.Inner);
			break;
		}

		case EDeckMapShape::Arc:
		{
			const double T = FMath::Max(0.5, FMath::Min3(static_cast<double>(Room.Thickness), HW - 0.2, HH - 0.2));
			const double Sw = FMath::Clamp(static_cast<double>(Room.Sweep), 5.0, 359.0);
			const double T0 = FMath::DegreesToRadians(-90.0 - Sw * 0.5);
			const double T1 = FMath::DegreesToRadians(-90.0 + Sw * 0.5);
			const int32 N = FMath::Max(3, FMath::RoundToInt(Seg * Sw / 360.0) + 1);
			Out.bBand = true;
			Out.bClosed = false;
			for (int32 i = 0; i < N; ++i)
			{
				const double Q = FMath::Lerp(T0, T1, static_cast<double>(i) / (N - 1));
				Out.Outer.Add(RotateAround(Room, HW * FMath::Cos(Q), HH * FMath::Sin(Q)));
				Out.Inner.Add(RotateAround(Room, (HW - T) * FMath::Cos(Q), (HH - T) * FMath::Sin(Q)));
			}
			break;
		}

		case EDeckMapShape::Rect:
		default:
			Out.Outer.Add(RotateAround(Room, -HW, -HH));
			Out.Outer.Add(RotateAround(Room, HW, -HH));
			Out.Outer.Add(RotateAround(Room, HW, HH));
			Out.Outer.Add(RotateAround(Room, -HW, HH));
			break;
		}
	}

	bool PolygonContains(const TArray<FVector2D>& Polygon, const FVector2D& Point)
	{
		bool bInside = false;
		const int32 N = Polygon.Num();
		for (int32 i = 0, j = N - 1; i < N; j = i++)
		{
			const FVector2D& A = Polygon[i];
			const FVector2D& B = Polygon[j];
			if (((A.Y > Point.Y) != (B.Y > Point.Y)) &&
				(Point.X < (B.X - A.X) * (Point.Y - A.Y) / (B.Y - A.Y) + A.X))
			{
				bInside = !bInside;
			}
		}
		return bInside;
	}

	bool ContainsPoint(const FDeckMapOutline& Outline, const FVector2D& Point)
	{
		if (!Outline.bBand)
		{
			return PolygonContains(Outline.Outer, Point);
		}
		if (Outline.bClosed)
		{
			return PolygonContains(Outline.Outer, Point) && !PolygonContains(Outline.Inner, Point);
		}
		// Open band: outer forward then inner backward makes one closed polygon.
		TArray<FVector2D> Loop = Outline.Outer;
		for (int32 i = Outline.Inner.Num() - 1; i >= 0; --i)
		{
			Loop.Add(Outline.Inner[i]);
		}
		return PolygonContains(Loop, Point);
	}

	FVector2D GetAnchor(const FDeckMapRoom& Room, const FDeckMapOutline& Outline)
	{
		if (Outline.bBand && Outline.Outer.Num() > 0 && Outline.Outer.Num() == Outline.Inner.Num())
		{
			// Middle of the band: the top of a ring, the middle of an arc.
			int32 Index = Outline.Outer.Num() / 2;
			if (Outline.bClosed)
			{
				// Point i is at angle 2*PI*i/N; the top of the ellipse (Y down) is at 3/4 of the loop.
				Index = (Outline.Outer.Num() * 3) / 4;
			}
			return (Outline.Outer[Index] + Outline.Inner[Index]) * 0.5;
		}
		return Room.GetCenter();
	}
}
