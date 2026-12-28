#pragma once
#include "CoreMinimal.h"

/** The map as the rules see it: where one can walk, how high the ground is, where the lanes run. Data comes from Tools/map_layout.py */
struct FMobaMap
{
	static constexpr float Half = 6600;
	static float Sample(const unsigned char* Grid, double X, double Y);
	static bool Walk(const FVector2D& P);
	static float Height(double X, double Y);
	static float Dirt(double X, double Y);
	static bool Clear(const FVector2D& A, const FVector2D& B);              // straight walk possible
	static bool Path(const FVector2D& A, const FVector2D& B, TArray<FVector2D>& Out);
	static FVector2D Snap(const FVector2D& P);                               // closest walkable point
	static FVector2D LaneAt(int32 Lane, float S);                           // S runs from the blue base to the red one
	static float Along(int32 Lane, const FVector2D& P, float* Off = nullptr);
	static float LaneLen(int32 Lane);
	static FVector Ground(const FVector2D& P, float Up = 0) { return FVector(P.X, P.Y, Height(P.X, P.Y) + Up); }
	static FVector2D Base(float Side); static FVector2D Home(float Side); static FVector2D Pit(int32 I);
	static int32 CampNum(); static FVector2D CampAt(int32 I); static int32 CampSize(int32 I);
	static FVector2D ToMap(const FVector& P) { return FVector2D(P.X, P.Y) / (2 * Half) + .5; }
	static FVector FromMap(const FVector2D& M) { const FVector2D P = (M - .5) * 2 * Half; return Ground(P); }
};
