#include "MobaFoliage.h"
#include "MobaMap.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

AMobaFoliage::AMobaFoliage() { RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); }
void AMobaFoliage::BeginPlay()
{
	Super::BeginPlay(); if (!FApp::CanEverRender()) return;
	FRandomStream R(5); const float E = FMobaMap::Half + 700;
	auto Scatter = [&](const TCHAR* Name, int32 N, int32 Where, float MinS, float MaxS, float Cull)   // 0 grass, 1 pebbles on dirt and in the river, 2 flowers
	{
		UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/Nature/%s.%s"), Name, Name)); if (!M) return;
		UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(this); C->SetStaticMesh(M); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->SetCullDistances(int32(Cull * .7f), int32(Cull)); C->SetupAttachment(RootComponent); C->RegisterComponent();
		TArray<FTransform> T; T.Reserve(int32(N * Density));
		for (int32 i = 0; i < int32(N * Density); ++i)
		{
			const float X = R.FRandRange(-E, E), Y = R.FRandRange(-E, E), Z = FMobaMap::Height(X, Y), D = FMobaMap::Dirt(X, Y); const float Base = FMath::Min((FVector2D(X, Y) - FMobaMap::Base(1)).Size(), (FVector2D(X, Y) - FMobaMap::Base(-1)).Size()); const bool bWet = Z < -34;
			if (Base < 1180 || (FMobaMap::Home(1) - FVector2D(X, Y)).Size() < 560 || (FMobaMap::Home(-1) - FVector2D(X, Y)).Size() < 560) continue;
			if (Where == 1 ? !bWet && D < .4f : bWet || D > R.FRandRange(.05f, .55f)) continue;
			if (Where == 2 && !FMobaMap::Walk(FVector2D(X, Y)) ) continue;
			if (Where != 1 && FMath::PerlinNoise2D(FVector2D(X, Y) / 260) + R.FRand() * .9f < .1f) continue;   // bare patches
			T.Add(FTransform(FRotator(R.FRandRange(-6, 6), R.FRand() * 360, R.FRandRange(-6, 6)), FVector(X, Y, Z - 1), FVector(R.FRandRange(MinS, MaxS))));
		}
		C->AddInstances(T, false);
	};
	Scatter(TEXT("SM_GrassA"), 150000, 0, .95f, 1.7f, 5200); Scatter(TEXT("SM_GrassB"), 80000, 0, .85f, 1.5f, 5200); Scatter(TEXT("SM_GrassC"), 130000, 0, 1, 1.7f, 4400);
	Scatter(TEXT("SM_Flower"), 9000, 2, .8f, 1.3f, 4400); Scatter(TEXT("SM_Pebble"), 24000, 1, .4f, 1.5f, 4400);
}
