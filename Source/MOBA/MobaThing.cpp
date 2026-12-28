#include "MobaThing.h"
#include "MobaGame.h"
#include "MobaPlayer.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"

AMobaThing::AMobaThing()
{
	PrimaryActorTick.bCanEverTick = true; bReplicates = true; bAlwaysRelevant = true; SetNetUpdateFrequency(2);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh"); RootComponent = Mesh; Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void AMobaThing::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const { Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AMobaThing, Type); DOREPLIFETIME(AMobaThing, Team); DOREPLIFETIME(AMobaThing, Sub); DOREPLIFETIME(AMobaThing, Radius); DOREPLIFETIME(AMobaThing, By); }
static AMobaThing* Make(UWorld* W, EThing T, const FVector& P) { AMobaThing* A = W->SpawnActorDeferred<AMobaThing>(AMobaThing::StaticClass(), FTransform(FMobaMap::Ground(FVector2D(P)))); A->Type = T; return A; }
AMobaThing* AMobaThing::Put(AMobaUnit* U, EThing T, const FVector& P, float R, float L, float Pw, bool M)
{
	if (!U || !U->HasAuthority()) return nullptr;
	AMobaThing* A = Make(U->GetWorld(), T, P); A->Team = U->Team; A->By = U; A->Radius = R; A->Life = L; A->Power = Pw; A->bMaster = M; A->FinishSpawning(A->GetActorTransform()); return A;
}
AMobaThing* AMobaThing::PutRune(AMobaGame* G, uint8 S, const FVector& P) { AMobaThing* A = Make(G->GetWorld(), EThing::Rune, P); A->Sub = S; A->Life = 1e9f; A->FinishSpawning(A->GetActorTransform()); return A; }
void AMobaThing::BeginPlay()
{
	Super::BeginPlay(); if (AMobaGame* G = AMobaGame::Of(this)) G->Things.Add(this);
	const TCHAR* N = Type == EThing::Ward ? TEXT("Ward") : Type == EThing::Trap ? TEXT("Trap") : Type == EThing::Flower ? TEXT("Bloom") : Type == EThing::Owl ? TEXT("Owl") : Type == EThing::Rune ? TEXT("Rune") : Type == EThing::Flask ? TEXT("Flask") : Type == EThing::Puddle ? TEXT("Shrooms") : Type == EThing::Grove ? TEXT("Sapling") : nullptr;
	if (N) { Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/Fx/SM_%s.SM_%s"), N, N))); SetActorScale3D(FVector(Type == EThing::Trap || Type == EThing::Flask ? 1.3f : 1.15f)); }
	if (AMobaGame* G = AMobaGame::Of(this))
	{
		const FVector L = GetActorLocation();
		if (Type == EThing::Storm && By) { G->Orbit(By, TEXT("Cloud"), 7, Radius * .8f, 210, .3f, 5, 26); G->Orbit(By, TEXT("Cloud"), 4, Radius * .45f, 290, .2f, 5, -38); }   // a ring, so that the fight under it stays visible
		else if (Type == EThing::Puddle) G->Crown(TEXT("Shrooms"), L, Radius * .7f, 6, .6f, 4);
		else if (Type == EThing::Mire) { G->Crown(TEXT("Vines"), L, Radius * .3f, 3, 1.2f, 4); G->Crown(TEXT("Vines"), L, Radius * .8f, 9, 1.05f, 4); }
		else if (Type == EThing::Grove) { G->Crown(TEXT("Bloom"), L, Radius * .55f, 7, .7f, 6); G->Crown(TEXT("Bloom"), L, Radius * .9f, 11, .8f, 6); }
	}
	SetActorHiddenInGame(Secret());
}
void AMobaThing::EndPlay(const EEndPlayReason::Type R) { if (AMobaGame* G = AMobaGame::Of(this)) G->Things.Remove(this); Super::EndPlay(R); }

void AMobaThing::Tick(float Dt)
{
	Super::Tick(Dt); AMobaGame* G = AMobaGame::Of(this); if (!G) return; Age += Dt;
	if (Type == EThing::Storm) { if (By) SetActorLocation(By->GetActorLocation()); }
	const FVector L = GetActorLocation(); const int32 My = int32(G->MyTeam()); const bool bSee = Secret() ? int32(Team) == My || Shown[My] : G->Near(L);
	SetActorHiddenInGame(!bSee && (Secret() || int32(Team) != My));
	if (Type == EThing::Rune) { static const FLinearColor RuneC[4] = {FLinearColor(.2f, .75f, 1), FLinearColor(1, .15f, .05f), FLinearColor(.1f, 1, .45f), FLinearColor(.6f, .25f, 1)}; if (bSee && (DrawT -= Dt) <= 0) { DrawT = .45f; G->Ring(L, 105, RuneC[Sub & 3], .9f, true); G->Burst(L + FVector(0, 0, 70), RuneC[Sub & 3], 4, 90, 9, .8f, 1.4f); } }
	else if (bSee && (DrawT -= Dt) <= 0)
	{
		DrawT = .5f;
		switch (Type)
		{
			case EThing::Puddle: case EThing::Mire: G->Ring(L, Radius, FLinearColor(.25f, .55f, .05f), .75f, true); G->Burst(L + FMath::VRand() * FVector(Radius * .6f, Radius * .6f, 0), FLinearColor(.35f, .7f, .1f), Type == EThing::Mire ? 9 : 5, 120, 12, .7f, 1.2f); break;
			case EThing::Flask: G->Ring(L, Radius, FLinearColor(.55f, .1f, .8f), .75f, true); G->Burst(L + FMath::VRand() * FVector(Radius * .6f, Radius * .6f, 0), FLinearColor(.6f, .2f, .9f), 7, 110, 13, .8f, 1.3f); break;
			case EThing::Grove: G->Ring(L, Radius, FLinearColor(.2f, .9f, .25f), .8f, true); G->Burst(L + FMath::VRand() * FVector(Radius * .7f, Radius * .7f, 0), FLinearColor(.4f, 1, .3f), 8, 130, 11, .9f, 1.8f); break;
			case EThing::Storm: G->Ring(L, Radius, FLinearColor(.25f, .55f, 1), .6f); break;
			case EThing::Flower: G->Ring(L, 70, FLinearColor(1, .45f, .7f), .6f); break;
			case EThing::Trap: case EThing::Ward: G->Ring(L, 60, int32(Team) == My ? FLinearColor(.2f, .9f, .6f) : FLinearColor(1, .3f, .1f), .5f); break;
			default: break;
		}
	}
	if (!HasAuthority()) return;
	if (Age >= Life) { if (Type == EThing::Puddle && bMaster && By) By->Area(L, Radius, 70 * Power); Destroy(); return; }
	if (Type == EThing::Rune) { for (AMobaUnit* H : G->Heroes) if (H && H->Alive() && FVector::Dist2D(H->GetActorLocation(), L) < 120) { H->TakeRune(Sub); Destroy(); return; } return; }
	if (Type == EThing::Trap)
	{
		if (Age > .8f) for (AMobaUnit* U : G->Heroes) if (U && U->Alive() && U->Team != Team && FVector::Dist2D(U->GetActorLocation(), L) < Radius)
		{
			for (AMobaUnit* V : G->Heroes) if (V && V->Alive() && V->Team != Team && (V == U || (bMaster && FVector::Dist2D(V->GetActorLocation(), L) < 260))) { V->Tie(1.5f); V->MarkT = FMath::Max(V->MarkT, 2.f); if (By) V->TakeHit(60 * Power, By); }
			G->Sfx(TEXT("Lovchiy_1b"), L); G->Tell(EFx::Snap, U); Destroy(); return;
		}
	}
	else if (Type == EThing::Flower)
	{
		if (Age > .6f) for (AMobaUnit* U : G->Heroes) if (U && U->Alive() && U->Team == Team && U->HP < U->MaxHP - 5 && FVector::Dist2D(U->GetActorLocation(), L) < 95)
		{
			for (AMobaUnit* V : G->Heroes) if (V && V->Alive() && V->Team == Team && (V == U || (bMaster && FVector::Dist2D(V->GetActorLocation(), L) < 420))) V->Heal(80 * Power, true, By);
			G->Sfx(TEXT("Travnitsa_2b"), L); G->Tell(EFx::Bloom, U); Destroy(); return;
		}
	}
	// a secret found by an enemy hero standing over it gets broken
	if (Secret()) { bool bOver = false; AMobaUnit* Who = nullptr; for (AMobaUnit* U : G->Heroes) if (U && U->Alive() && U->Team != Team && Shown[int32(U->Team)] && FVector::Dist2D(U->GetActorLocation(), L) < 200) { bOver = true; Who = U; } BreakT = bOver ? BreakT + Dt : 0; if (BreakT > 1.2f) { if (Type == EThing::Ward) G->Pay(Who, 60, L); G->Sfx(TEXT("HitBlade"), L); Destroy(); return; } }
	if ((BeatT -= Dt) <= 0) { BeatT += .5f; if (BeatT < 0) BeatT = 0; Beat(G); }
}
/** twice a second */
void AMobaThing::Beat(AMobaGame* G)
{
	const FVector L = GetActorLocation(); if (!By) return;
	if (Type == EThing::Storm)
	{
		if (!By->Alive()) { Destroy(); return; }
		TArray<AMobaUnit*> In; G->Around(L, Radius, [&](AMobaUnit* U) { if (U->Team != Team && !U->IsBuilding() && G->Sees(Team, U)) In.Add(U); }); TArray<AMobaUnit*> H = In.FilterByPredicate([](const AMobaUnit* U) { return U->IsHero(); });
		const TArray<AMobaUnit*>& From = H.Num() && FMath::FRand() < .7f ? H : In; if (!From.Num()) return; AMobaUnit* U = From[FMath::RandRange(0, From.Num() - 1)]; U->TakeHit(45 * Power, By); if (bMaster) U->Slow(1); G->Tell(EFx::Zap, U); G->Zap(U->GetActorLocation()); return;
	}
	if (Type != EThing::Puddle && Type != EThing::Flask && Type != EThing::Mire && Type != EThing::Grove) return;
	TArray<AMobaUnit*> In; G->Around(L, Radius, [&](AMobaUnit* U) { if (!U->IsBuilding() && (U->Team == Team) == (Type == EThing::Grove)) In.Add(U); });
	for (AMobaUnit* U : In)
	{
		if (!U->Alive()) continue;
		switch (Type)
		{
			case EThing::Puddle: U->TakeHit(15 * Power, By); break;
			case EThing::Flask: U->Slow(.7f); U->WeakT = FMath::Max(U->WeakT, .7f); break;
			case EThing::Mire:
				U->Slow(.7f); U->TakeHit(27.5f * Power, By); if (float& T = Stay.FindOrAdd(U); T >= 0 && (T += .5f) >= 2) { T = -1; U->Tie(1.5f); }
				if (bMaster && U->Alive()) { const FVector2D N = U->Spot() + (FVector2D(L) - U->Spot()).GetClampedToMaxSize(70); if (FMobaMap::Walk(N) && U->Kind != EKind::Boss) U->SetActorLocation(FMobaMap::Ground(N)); }
				break;
			case EThing::Grove: U->Heal(U->MaxHP * .5f * Power, false, By); if (bMaster) { U->GuardT = FMath::Max(U->GuardT, .7f); U->GuardK = .8f; } break;
			default: break;
		}
	}
}
