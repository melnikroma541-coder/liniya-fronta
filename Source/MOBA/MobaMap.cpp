#include "MobaMap.h"
#include "MapData.h"

float FMobaMap::Sample(const unsigned char* G, double X, double Y)
{
	const double U = FMath::Clamp((X + MapData::Half) / MapData::Cell, 0., MapData::N - 1.001), V = FMath::Clamp((Y + MapData::Half) / MapData::Cell, 0., MapData::N - 1.001); const int32 I = int32(U), J = int32(V); const float A = U - I, B = V - J;
	return FMath::Lerp(FMath::Lerp(float(G[J * MapData::N + I]), float(G[J * MapData::N + I + 1]), A), FMath::Lerp(float(G[J * MapData::N + MapData::N + I]), float(G[J * MapData::N + MapData::N + I + 1]), A), B);
}
bool FMobaMap::Walk(const FVector2D& P) { return FMath::Abs(P.X) < Half - 60 && FMath::Abs(P.Y) < Half - 60 && Sample(MapData::Walk, P.X, P.Y) >= .5f; }
float FMobaMap::Height(double X, double Y) { return Sample(MapData::Hgt, X, Y) + MapData::HMin; }
float FMobaMap::Dirt(double X, double Y) { return Sample(MapData::Dirt, X, Y) / 255; }
bool FMobaMap::Clear(const FVector2D& A, const FVector2D& B)
{
	const FVector2D D = B - A; const double L = D.Size(); if (L < 1) return true; const FVector2D U = D / L, S(-U.Y * 32, U.X * 32);
	for (double T = 0; T <= L; T += 45) { const FVector2D P = A + U * T; if (!Walk(P)) return false; if (T > 60 && T < L - 60 && (!Walk(P + S) || !Walk(P - S))) return false; }
	return Walk(B);
}
FVector2D FMobaMap::Snap(const FVector2D& P)
{
	const FVector2D Q(FMath::Clamp(P.X, -Half + 100., Half - 100.), FMath::Clamp(P.Y, -Half + 100., Half - 100.)); if (Walk(Q)) return Q;
	for (float R = 40; R < 3000; R += 40) for (int32 I = 0, K = FMath::Max(8, int32(R / 22)); I < K; ++I) { const float A = 2 * PI * I / K; const FVector2D T = Q + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R; if (Walk(T)) return Q + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (R + 25); }
	return Q;
}
/** A* over the grid, then pulled tight */
bool FMobaMap::Path(const FVector2D& A, const FVector2D& B, TArray<FVector2D>& Out)
{
	Out.Reset(); static TArray<float> Cost; static TArray<int32> From; Cost.Init(1e9f, MapData::N * MapData::N); From.Init(-1, MapData::N * MapData::N);
	auto Node = [](const FVector2D& P) { const int32 I = FMath::Clamp(FMath::RoundToInt((P.X + MapData::Half) / MapData::Cell), 0, MapData::N - 1), J = FMath::Clamp(FMath::RoundToInt((P.Y + MapData::Half) / MapData::Cell), 0, MapData::N - 1); if (MapData::Walk[J * MapData::N + I]) return J * MapData::N + I; for (int32 R = 1; R < 8; ++R) for (int32 b = -R; b <= R; ++b) for (int32 a = -R; a <= R; ++a) { const int32 X = I + a, Y = J + b; if (X >= 0 && Y >= 0 && X < MapData::N && Y < MapData::N && MapData::Walk[Y * MapData::N + X]) return Y * MapData::N + X; } return -1; };
	const int32 S = Node(A), E = Node(B); if (S < 0 || E < 0) return false;
	auto Guess = [E](int32 K) { const float X = FMath::Abs(K % MapData::N - E % MapData::N), Y = FMath::Abs(K / MapData::N - E / MapData::N); return FMath::Max(X, Y) + .414f * FMath::Min(X, Y); };
	struct FOpen { float F; int32 K; bool operator<(const FOpen& O) const { return F < O.F; } }; TArray<FOpen> Open; Open.HeapPush({Guess(S), S}); Cost[S] = 0;
	while (Open.Num())
	{
		FOpen C; Open.HeapPop(C); if (C.K == E) break; if (C.F > Cost[C.K] + Guess(C.K) + .01f) continue; const int32 I = C.K % MapData::N, J = C.K / MapData::N;
		for (int32 b = -1; b <= 1; ++b) for (int32 a = -1; a <= 1; ++a)
		{
			const int32 X = I + a, Y = J + b; if ((!a && !b) || X < 1 || Y < 1 || X >= MapData::N - 1 || Y >= MapData::N - 1) continue; const int32 K = Y * MapData::N + X; if (!MapData::Walk[K] || (a && b && (!MapData::Walk[J * MapData::N + X] || !MapData::Walk[Y * MapData::N + I]))) continue;
			const float Wall = MapData::Walk[K - 1] && MapData::Walk[K + 1] && MapData::Walk[K - MapData::N] && MapData::Walk[K + MapData::N] ? 0 : .7f, G = Cost[C.K] + (a && b ? 1.414f : 1) + Wall; if (G < Cost[K]) { Cost[K] = G; From[K] = C.K; Open.HeapPush({G + Guess(K), K}); }
		}
	}
	if (E != S && From[E] < 0) return false;
	TArray<FVector2D> P; P.Add(Walk(B) ? B : FVector2D(E % MapData::N * MapData::Cell - MapData::Half, E / MapData::N * MapData::Cell - MapData::Half)); for (int32 K = From[E]; K >= 0 && K != S; K = From[K]) P.Add(FVector2D(K % MapData::N * MapData::Cell - MapData::Half, K / MapData::N * MapData::Cell - MapData::Half)); Algo::Reverse(P);
	FVector2D At = A; int32 I = 0; while (I < P.Num()) { int32 J = I; for (int32 K = I + 1; K < FMath::Min(P.Num(), I + 34); ++K) if (Clear(At, P[K])) J = K; Out.Add(At = P[J]); I = J + 1; }
	return true;
}
float FMobaMap::LaneLen(int32 L) { return MapData::LaneLen[L]; }
FVector2D FMobaMap::LaneAt(int32 L, float S) { const float T = FMath::Clamp(S / MapData::LaneLen[L], 0.f, .9999f) * (MapData::LaneN - 1); const int32 I = int32(T); const MapData::P2 A = MapData::Lanes[L][I], B = MapData::Lanes[L][I + 1]; return FMath::Lerp(FVector2D(A.X, A.Y), FVector2D(B.X, B.Y), T - I); }
float FMobaMap::Along(int32 L, const FVector2D& P, float* Off)
{
	double Best = 1e18; float S = 0;
	for (int32 I = 0; I < MapData::LaneN - 1; ++I) { const FVector2D A(MapData::Lanes[L][I].X, MapData::Lanes[L][I].Y), B(MapData::Lanes[L][I + 1].X, MapData::Lanes[L][I + 1].Y), V = B - A; const double T = FMath::Clamp(FVector2D::DotProduct(P - A, V) / V.SizeSquared(), 0., 1.), D = (P - A - V * T).SizeSquared(); if (D < Best) { Best = D; S = (I + T) / (MapData::LaneN - 1) * MapData::LaneLen[L]; } }
	if (Off) *Off = FMath::Sqrt(Best); return S;
}
FVector2D FMobaMap::Base(float S) { return FVector2D(MapData::Base.X, MapData::Base.Y) * S; }
FVector2D FMobaMap::Home(float S) { return FVector2D(MapData::Home.X, MapData::Home.Y) * S; }
FVector2D FMobaMap::Pit(int32 I) { return FVector2D(MapData::Pit.X, MapData::Pit.Y) * (I ? -1 : 1); }
int32 FMobaMap::CampNum() { return MapData::CampN; }
FVector2D FMobaMap::CampAt(int32 I) { return FVector2D(MapData::Camps[I].X, MapData::Camps[I].Y); }
int32 FMobaMap::CampSize(int32 I) { return MapData::Camps[I].Size; }
