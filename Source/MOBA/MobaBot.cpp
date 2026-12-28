#include "MobaUnit.h"
#include "MobaGame.h"

/** Plays one hero through the same commands as the player: holds a lane or clears the forest, last hits, fights when the numbers are good, retreats, groups up later. */
void AMobaUnit::ThinkBot(float Dt)
{
	if ((BotT -= Dt) > 0) return;
	BotT = FMath::FRandRange(.16f, .34f);
	AMobaGame* G = Game(); const FVector L = GetActorLocation(); const FVector2D Me = Spot(); const float S = Side(), Now = G->Clock; const int32 T = int32(Team);

	LearnAll();
	// spend: the hero first; the last bot of each side also feeds the waves
	const int32 Bought = Items[0] + Items[1] + Items[2]; int32* X = G->WaveExtra[T];
	if ((Duty == 2 && Kind == EKind::Hunter && X[0] + X[1] + X[2] < 5 && Bought >= 2 + 2 * (X[0] + X[1] + X[2])) || Bought >= 15) BuyWave(X[2] == 0 && X[0] + X[1] >= 2 ? 2 : X[0] <= X[1] ? 0 : 1);
	else { const int32 K = Bought % 3 == 0 ? 0 : Bought % 3 == 1 ? 1 : 2; if (!BuyItem(K) && Items[K] >= 5) BuyItem((K + 1) % 3); }

	const float Hp = HP / MaxHP; const bool bHome = FVector::Dist2D(L, Home()) < 650; const bool bBusy = bAction && ActSlot >= 0;

	// which lane: own one early, together from minute 11, and home when a throne is in danger
	int32 Ln = Duty < 3 ? Duty : Now < 660 ? 0 : 1; const bool bForest = Duty == 3 && Now > ForestOpens - 8 && Now < 660;   // until the camps wake the forest bot helps on the top lane
	if (Now > 660) { Ln = (int32(Now / 150) + T) % 3; float Best = -1; for (int32 k = 0; k < 3; ++k) { int32 Down = 0; for (AMobaUnit* U : G->Units) if (U && U->Kind == EKind::Tower && U->Team != Team && U->Lane == k && U->Alive()) ++Down; const float V = (3 - Down) * 2 + (k == Ln ? 1.5f : 0); if (V > Best) { Best = V; Ln = k; } } }
	for (AMobaUnit* U : G->Units) if (U && U->IsBuilding() && U->Alive() && U->Team == Team && GetWorld()->GetTimeSeconds() - U->LastHitT < 3 && (U->Kind == EKind::Throne || (U->Tier == 2 && Now > 480) || FVector::Dist2D(U->GetActorLocation(), L) < 3000)) { if (U->Kind == EKind::Throne) { if (FVector::Dist2D(U->GetActorLocation(), L) > 1500 && Hp > .3f) { OrderMove(U->GetActorLocation()); return; } } else Ln = U->Lane; }

	// look around
	AMobaUnit *Kill = nullptr, *Deny = nullptr, *Near = nullptr, *Foe = nullptr, *Tower = nullptr, *Build = nullptr; float NearD = 1e9f, FoeS = 1e9f, Front = S > 0 ? -1e9f : 1e9f; int32 Friends = 0, Foes = 0, Pals = 0, Rivals = 0, Tank = 0; float MyS = FMobaMap::Along(Ln, Me);
	for (AMobaUnit* U : G->Units)
	{
		if (!U || !U->Alive() || U == this || U->IsMonster()) continue; const float D = Gap(U);
		if (U->IsBuilding()) { if (U->Team != Team) { if (U->Kind == EKind::Tower && D < 720) Tower = U; if (D < 1300 && U->Vulnerable() && (!Build || D < Gap(Build))) Build = U; } continue; }
		if (!G->Sees(Team, U)) continue;
		if (U->IsHero()) { if (U->Team == Team) { if (D < 1100) ++Pals; } else if (D < 1400) { ++Rivals; const float V = D + U->HP * .9f; if (V < FoeS) { FoeS = V; Foe = U; } } continue; }
		if (U->Team == Team) { if (D < 900) ++Friends; if (U->Lane == Ln) { const float P = FMobaMap::Along(Ln, U->Spot()); Front = S > 0 ? FMath::Max(Front, P) : FMath::Min(Front, P); } }
		else { if (D < 900) ++Foes; if (D < NearD) { NearD = D; Near = U; } }
		const float Lead = Damage() * 1.05f + (GetWorld()->GetTimeSeconds() - U->LastHitT < .6f ? 14 : 0);
		if (D < Def(Kind).Range + 260 && U->HP <= Lead) { if (U->Team != Team) { if (!Kill || U->HP < Kill->HP) Kill = U; } else if (CanDeny(U)) Deny = U; }
	}
	if (Tower) for (AMobaUnit* U : G->Units) if (U && U->Alive() && U->Team == Team && U->IsCreep() && Tower->Gap(U) < 560) ++Tank;
	const float FoeD = Foe ? Gap(Foe) : 1e9f;

	// survive
	if (Hp < .24f || (bHome && Hp < .92f) || (Hp < .5f && Rivals >= Pals + 3)) { if (Kind == EKind::Hunter && FoeD < 500 && !bBusy) Cast(2, Home()); OrderMove(Home()); return; }
	if (Tower && (Tower->Target == this || (Tank < 2 && !(Foe && Foe->HP < Foe->MaxHP * .15f)))) { const float P = FMobaMap::Along(Ln, Me) - S * 900; OrderMove(FMobaMap::Ground(FMobaMap::LaneAt(Ln, P))); return; }

	// the trophy on the ground, the boss when several are around
	if (G->bTrophyOnGround && Hp > .4f && FVector::Dist2D(G->TrophyAt, L) < 2600 && Rivals <= Pals + 1) { OrderMove(G->TrophyAt); return; }

	const bool bEdge = Pals + 1 >= Rivals, bAll = Foe && (Foe->HP < Foe->MaxHP * .45f || Pals > Rivals); const float Will = FMath::FRand();
	if (Foe && !bBusy)
	{
		const FVector P = Foe->GetActorLocation(), Lead = P + (Foe->Order == EOrder::Move ? (Foe->Dest - P).GetSafeNormal2D() * 130 : FVector::ZeroVector);
		if (Kind == EKind::Captain)
		{
			if (FoeD < 220 && (bAll || Foes < 4) && Cast(3, P)) return;
			if (FoeD < 200 && Will < .5f && Cast(0, P)) return;
			if (FoeD < 470 && bEdge && (bAll || Hp > .5f) && Will < (bAll ? .8f : .3f) && Cast(1, Lead)) return;
			if (FoeD < 350 && Will < .3f && Cast(2, P)) return;
		}
		else
		{
			if (FoeD < 1000 && bAll && Cast(3, Lead)) return;
			if (FoeD < 170 && Will < .6f && Cast(2, L * 2 - P)) return;
			if (FoeD < 1050 && Will < (bAll ? .7f : .15f) && Cast(0, Lead)) return;
			if (FoeD < 760 && Will < (bAll ? .4f : .08f) && Cast(1, Lead)) return;
		}
	}
	if (Foe && bEdge && Foe->HP < Foe->MaxHP * .38f && Hp > .3f && FoeD < 900) { if (Kind == EKind::Hunter && FoeD > 560 && Cast(2, Foe->GetActorLocation())) return; OrderAttack(Foe); return; }

	// forest duty
	if (bForest)
	{
		if (Foe && FoeD < 500 && bEdge) { OrderAttack(Foe); return; }
		if (Hp < .42f) { OrderMove(Home()); return; }
		AMobaUnit* M = nullptr; float Bm = 1e9f; for (AMobaUnit* U : G->Units) if (U && U->Alive() && U->IsMonster() && U->Kind != EKind::Boss && FVector2D::DotProduct(U->Spot() - FVector2D::ZeroVector, FMobaMap::Base(S).GetSafeNormal()) > -500) { const float D = Gap(U); const float V = D + (U->Kind == EKind::Golem && Level < 3 ? 2500 : 0) + (Target == U ? -200 : 0); if (V < Bm) { Bm = V; M = U; } }
		if (M) { if (Gap(M) < 500) { if (Kind == EKind::Captain && !bBusy && Mana > MaxMana * .55f && Gap(M) < 120) { if (Cast(1, M->GetActorLocation()) || Cast(3, M->GetActorLocation())) return; } M->Seen[T] = true; OrderAttack(M); } else OrderMove(FMobaMap::Ground(M->Den)); return; }
	}
	// the stone guardian: as a group, when no enemies are in sight
	if (IsValid(G->Boss) && G->Boss->Alive() && Now > 330 && Rivals == 0 && Hp > .5f && Level >= 6) { AMobaUnit* B = G->Boss.Get(); const float D = Gap(B); int32 With = 0; for (AMobaUnit* H : G->Heroes) if (H && H != this && H->Alive() && H->Team == Team && H->Gap(B) < 1500) ++With; if ((D < 3600 && With >= 1) || (D < 2600 && Level >= 8)) { if (D < 700) { B->Seen[T] = true; if (!bBusy && Mana > MaxMana * .5f) Cast(Kind == EKind::Captain ? 2 : 0, B->GetActorLocation()); OrderAttack(B); } else OrderMove(B->GetActorLocation()); return; } }

	if (Kill) { OrderAttack(Kill); return; }
	if (Deny) { OrderAttack(Deny); return; }
	if (Foe && bEdge)
	{
		const bool bWin = Hp > Foe->HP / Foe->MaxHP + .1f || Pals > Rivals - 1;
		if (FoeD < Def(Kind).Range + (bWin ? 260 : 40) && Hp > .45f && !(Tower && Tank < 3) && (Foes < 5 || Kind == EKind::Hunter)) { OrderAttack(Foe); return; }
	}
	if (Build && Friends >= 2 && (Foes == 0 || Tank >= 2)) { OrderAttack(Build); return; }
	if (Near && NearD < 700 && (Friends > Foes + 1 || Pals >= 2)) { OrderAttack(Near); return; }

	// take a place behind the front of the lane
	const float Len = FMobaMap::LaneLen(Ln), Safe = S > 0 ? Len * .36f : Len * .64f; float P = FMath::Abs(Front) < 1e8f ? Front - S * (Foes == 0 && Friends > 0 ? 60 : Def(Kind).bRanged ? 330 : 130) : Safe;
	P = FMath::Clamp(P, 900.f, Len - 900); FVector2D Q = FMobaMap::LaneAt(Ln, P); const FVector2D D = (FMobaMap::LaneAt(Ln, P + 60) - FMobaMap::LaneAt(Ln, P - 60)).GetSafeNormal(); Q += FVector2D(-D.Y, D.X) * (float(GetUniqueID() % 5) - 2) * 95;
	if (FVector2D::Distance(Q, Me) > 110) { if (Order != EOrder::Move || FVector2D::Distance(FVector2D(Dest), Q) > 90) OrderMove(FVector(Q, 0)); } else if (Order == EOrder::Attack) OrderStop();
}
