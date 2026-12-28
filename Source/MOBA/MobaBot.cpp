#include "MobaUnit.h"
#include "MobaGame.h"
#include "MobaThing.h"

/** Plays one hero through the same commands as the player: holds a lane or clears the forest, last hits, fights when the numbers are good, retreats, groups up later. */
void AMobaUnit::ThinkBot(float Dt)
{
	if ((BotT -= Dt) > 0) return;
	AMobaGame* G = Game(); static const float Slowness[] = {2.2f, 1, .55f}; BotT = FMath::FRandRange(.16f, .34f) * Slowness[G->BotLevel % 3]; const FVector L = GetActorLocation(); const FVector2D Me = Spot(); const float S = Side(), Now = G->Clock; const int32 T = int32(Team);

	LearnAll(); BotShop();
	const float Hp = HP / MaxHP; const bool bHome = FVector::Dist2D(L, Home()) < 650; const bool bBusy = bAction && ActSlot >= 0;

	// which lane: own one early, together from minute 14, and home when a throne is in danger
	int32 Ln = Duty; const bool bForest = Part == 3 && Now > ForestOpens - 8 && Now < TeamUp && GankT <= 0;   // until the camps wake the forest bot helps on the top lane
	if (Now > TeamUp) { Ln = (int32(Now / 150) + T) % 3; float Best = -1; for (int32 k = 0; k < 3; ++k) { int32 Down = 0; for (AMobaUnit* U : G->Units) if (U && (U->Kind == EKind::Tower || U->Kind == EKind::Barrack) && U->Team != Team && U->Lane == k && U->Alive()) ++Down; const float V = (5 - Down) * 2 + (k == Ln ? 1.5f : 0); if (V > Best) { Best = V; Ln = k; } } }
	for (AMobaUnit* U : G->Units) if (U && U->IsBuilding() && U->Alive() && U->Team == Team && GetWorld()->GetTimeSeconds() - U->LastHitT < 3 && (U->Lane < 0 || (U->Tier >= 2 && Now > 480) || FVector::Dist2D(U->GetActorLocation(), L) < 3000))
	{
		if (U->HP < U->MaxHP * (U->Lane < 0 ? .75f : .45f) && U->Tier > 0 && Now - U->LastHitGame < 1.5f && G->FortCool[T] <= 0) G->Fort(Team);
		const float Far = FVector::Dist2D(U->GetActorLocation(), L); if (Far > 5200 && Hp > .6f && ChannelT <= 0 && Part != 4 && Teleport(U->GetActorLocation())) return;
		if (U->Lane < 0) { if (Far > 1500 && Hp > .3f && ChannelT <= 0) { OrderMove(U->GetActorLocation()); return; } } else Ln = U->Lane;
	}

	if (GankT > 0 && Now < TeamUp) Ln = GankLane;
	// look around
	AMobaUnit *Kill = nullptr, *Deny = nullptr, *Near = nullptr, *Foe = nullptr, *Tower = nullptr, *Build = nullptr, *Loot = nullptr; float NearD = 1e9f, FoeS = 1e9f, Front = S > 0 ? -1e9f : 1e9f; int32 Friends = 0, Foes = 0, Pals = 0, Rivals = 0, Tank = 0; float MyS = FMobaMap::Along(Ln, Me);
	for (AMobaUnit* U : G->Units)
	{
		if (!U || !U->Alive() || U == this || U->IsMonster()) continue; const float D = Gap(U); if (U->Kind == EKind::Caravan) { if (U->Team != Team && D < 900 && G->Sees(Team, U)) Loot = U; continue; }
		if (U->IsBuilding()) { if (U->Team != Team) { if (U->Kind == EKind::Tower && D < 720) Tower = U; if (D < 1300 && U->Exposed() && (!Build || D < Gap(Build))) Build = U; } continue; }
		if (!G->Sees(Team, U)) continue;
		if (U->IsHero()) { if (U->Team == Team) { if (D < 1100) ++Pals; } else if (D < 1400) { ++Rivals; const float V = D + U->HP * .9f; if (V < FoeS) { FoeS = V; Foe = U; } } continue; }
		if (U->Team == Team) { if (D < 900) ++Friends; if (U->Lane == Ln) { const float P = FMobaMap::Along(Ln, U->Spot()); Front = S > 0 ? FMath::Max(Front, P) : FMath::Min(Front, P); } }
		else { if (D < 900) ++Foes; if (D < NearD) { NearD = D; Near = U; } }
		const float Lead = Damage() * (G->BotLevel == 0 ? 1.8f : 1.05f) + (GetWorld()->GetTimeSeconds() - U->LastHitT < .6f ? 14 : 0);
		if (D < Def(Kind).Range + 260 && U->HP <= Lead) { if (U->Team != Team) { if (!Kill || U->HP < Kill->HP) Kill = U; } else if (CanDeny(U)) Deny = U; }
	}
	if (Tower) for (AMobaUnit* U : G->Units) if (U && U->Alive() && U->Team == Team && U->IsCreep() && Tower->Gap(U) < 560) ++Tank;
	const float FoeD = Foe ? Gap(Foe) : 1e9f;

	// survive
	if (Hp < .24f || (bHome && Hp < .92f) || (Hp < .5f && Rivals >= Pals + 3)) { if (Foe && !bBusy && FoeD < 500 && BotSkills(Foe, FoeD, false, false, 0)) return; if (ChannelT > 0) return; if (Rivals == 0 && FVector::Dist2D(L, Home()) > 4500 && Teleport(Home())) return; OrderMove(Home()); return; }
	if (ChannelT > 0) return;
	// healed at home and the lane is far: straight to its front tower
	if (bHome && Now > 200 && TpCool <= 0 && !bForest) { AMobaUnit* To = nullptr; float Best = 4200; for (AMobaUnit* U : G->Units) if (U && U->Kind == EKind::Tower && U->Alive() && U->Team == Team && U->Lane == Ln) if (const float D = FVector::Dist2D(U->GetActorLocation(), L); D > Best) { Best = D; To = U; } if (To && Teleport(To->GetActorLocation())) return; }
	if (!bBusy && BotItems(Foe, FoeD, Hp, Pals, Rivals)) return;
	if (BotErrands(Hp, Rivals, Pals)) return;
	if (Tower && (Tower->Target == this || (Tank < 2 && !(Foe && Foe->HP < Foe->MaxHP * .15f)))) { const float P = FMobaMap::Along(Ln, Me) - S * 900; OrderMove(FMobaMap::Ground(FMobaMap::LaneAt(Ln, P))); return; }

	// the trophy on the ground, the boss when several are around
	if (G->bTrophyOnGround && Hp > .4f && FVector::Dist2D(G->TrophyAt, L) < 2600 && Rivals <= Pals + 1) { OrderMove(G->TrophyAt); return; }

	const bool bEdge = Pals + 1 >= Rivals, bAll = Foe && (Foe->HP < Foe->MaxHP * .45f || Pals > Rivals); const float Will = FMath::FRand();
	if (Foe && !bBusy)
	{
		const FVector P = Foe->GetActorLocation(), Lead = P + (Foe->Order == EOrder::Move ? (Foe->Dest - P).GetSafeNormal2D() * 130 : FVector::ZeroVector);
		static const float Bold[] = {2.4f, 1, .6f}; if (BotSkills(Foe, FoeD, bEdge, bAll, Will * Bold[G->BotLevel % 3])) return;
	}
	else if (!bBusy && BotSkills(nullptr, 1e9f, bEdge, false, Will)) return;
	if (Foe && bEdge && Foe->HP < Foe->MaxHP * .38f && Hp > .3f && FoeD < 900) { OrderAttack(Foe); return; }

	// forest duty
	if (bForest)
	{
		if (Foe && FoeD < 500 && bEdge) { OrderAttack(Foe); return; }
		if (Hp < .42f) { OrderMove(Home()); return; }
		AMobaUnit* M = nullptr; float Bm = 1e9f; for (AMobaUnit* U : G->Units) if (U && U->Alive() && U->IsMonster() && U->Kind != EKind::Boss && FVector2D::DotProduct(U->Spot() - FVector2D::ZeroVector, FMobaMap::Base(S).GetSafeNormal()) > -500) { const float D = Gap(U); const float V = D + (U->Kind == EKind::Golem && Level < 3 ? 2500 : 0) + (U->Vet > 1.5f && Level < 10 ? 9000 : 0) + (Target == U ? -200 : 0); if (V < Bm) { Bm = V; M = U; } }
		if (M) { if (Gap(M) < 500) { if (!bBusy && Mana > MaxMana * .55f && Kind != EKind::Lekar && (Cast(0, M->GetActorLocation()) || (Kind != EKind::Travnitsa && Cast(1, M->GetActorLocation())))) return; M->Seen[T] = true; OrderAttack(M); } else OrderMove(FMobaMap::Ground(M->Den)); return; }
	}
	// the stone guardian: as a group, when no enemies are in sight
	if (IsValid(G->Boss) && G->Boss->Alive() && Now > 330 && Rivals == 0 && Hp > .5f && Level >= 6) { AMobaUnit* B = G->Boss.Get(); const float D = Gap(B); int32 With = 0; for (AMobaUnit* H : G->Heroes) if (H && H != this && H->Alive() && H->Team == Team && H->Gap(B) < 1500) ++With; if ((D < 3600 && With >= 1) || (D < 2600 && Level >= 8)) { if (D < 700) { B->Seen[T] = true; if (!bBusy && Mana > MaxMana * .5f) for (int32 k : {0, 1}) if (Cast(k, B->GetActorLocation())) return; OrderAttack(B); } else OrderMove(B->GetActorLocation()); return; } }

	if (Loot && Hp > .4f && Rivals <= Pals + 1) { OrderAttack(Loot); return; }
	if (Kill) { OrderAttack(Kill); return; }
	if (Deny) { OrderAttack(Deny); return; }
	if (Foe && bEdge)
	{
		const bool bWin = Hp > Foe->HP / Foe->MaxHP + .1f || Pals > Rivals - 1;
		if (FoeD < Def(Kind).Range + (bWin ? 260 : 40) && Hp > .45f && !(Tower && Tank < 3) && (Foes < 5 || Def(Kind).bRanged)) { OrderAttack(Foe); return; }
	}
	if (Build && Friends >= 2 && (Foes == 0 || Tank >= 2)) { OrderAttack(Build); return; }
	if (Near && NearD < 700 && (Friends > Foes + 1 || Pals >= 2)) { OrderAttack(Near); return; }

	// take a place behind the front of the lane
	const float Len = FMobaMap::LaneLen(Ln), Safe = S > 0 ? Len * .36f : Len * .64f; float P = FMath::Abs(Front) < 1e8f ? Front - S * (Foes == 0 && Friends > 0 ? 60 : Def(Kind).bRanged ? 330 : 130) : Safe;
	P = FMath::Clamp(P, 700.f, Len - 700); FVector2D Q = FMobaMap::LaneAt(Ln, P); const FVector2D D = (FMobaMap::LaneAt(Ln, P + 60) - FMobaMap::LaneAt(Ln, P - 60)).GetSafeNormal(); Q += FVector2D(-D.Y, D.X) * (float(GetUniqueID() % 5) - 2) * 95;
	if (FVector2D::Distance(Q, Me) > 110) { if (Order != EOrder::Move || FVector2D::Distance(FVector2D(Dest), Q) > 90) OrderMove(FVector(Q, 0)); } else if (Order == EOrder::Attack) OrderStop();
}

/** one line per skill: how a bot uses it. Mode: 1 at an enemy, 2 heal an ally, 3 when enemies are close, 4 get away, 5 save a dying ally, 6 useful at any time, 7 jump at an enemy, 8 ally in a fight. bBig: only for a real fight */
struct FBotUse { uint8 Mode; float Range; bool bBig; };
bool AMobaUnit::BotSkills(AMobaUnit* Foe, float FoeD, bool bEdge, bool bAll, float Will)
{
	static const FBotUse T[HeroNum][4] = {
		{{1, 200}, {7, 470}, {3, 350}, {3, 230, true}}, {{1, 1050}, {1, 760}, {4, 170}, {1, 1000, true}}, {{1, 900}, {1, 760}, {4, 260}, {3, 480, true}}, {{1, 780}, {6, 450}, {3, 700}, {1, 1100, true}}, {{2, 700}, {1, 760}, {8, 700}, {5, 800}},
		{{7, 420}, {3, 220}, {3, 260}, {3, 260, true}}, {{1, 740}, {1, 620}, {4, 240}, {1, 880, true}}, {{1, 760}, {3, 300}, {1, 130}, {3, 330, true}}, {{7, 600}, {3, 300}, {6, 1500}, {3, 900, true}}, {{1, 760}, {8, 700}, {6, 450}, {8, 500, true}}};
	if (!IsHero()) return false; AMobaGame* G = Game(); const FVector L = GetActorLocation(), P = Foe ? Foe->GetActorLocation() : L, Lead = Foe && Foe->Order == EOrder::Move ? P + (Foe->Dest - P).GetSafeNormal2D() * 130 : P;
	AMobaUnit* Weak = nullptr; for (AMobaUnit* U : G->Heroes) if (U && U->Alive() && U->Team == Team && FVector::Dist2D(U->GetActorLocation(), L) < 900 && (!Weak || U->HP / U->MaxHP < Weak->HP / Weak->MaxHP)) Weak = U; const float Low = Weak ? Weak->HP / Weak->MaxHP : 1; const FVector W = Weak ? Weak->GetActorLocation() : L;
	for (int32 S : {3, 1, 0, 2})
	{
		if (!Rank(S) || Cool[S] > 0) continue; const FBotUse& B = T[int32(Kind)][S]; const bool bNear = Foe && FoeD < B.Range; if (B.bBig && !bAll && Low > .4f) continue; const float Odds = bAll ? .75f : .25f;
		switch (B.Mode)
		{
			case 1: if (bNear && Will < Odds && Cast(S, Lead)) return true; break;
			case 2: if (Low < .62f && Cast(S, W)) return true; break;
			case 3: if (bNear && Will < Odds + .15f && Cast(S, P)) return true; break;
			case 4: if (Foe && ((HP < MaxHP * .35f && FoeD < 520) || (FoeD < B.Range && Will < .6f)) && Cast(S, L * 2 - P)) return true; break;
			case 5: if (Low < .22f && Foe && Cast(S, W)) return true; break;
			case 6: if (Mana > MaxMana * .6f && FMath::FRand() < .02f && Cast(S, L + (Foe ? (P - L).GetSafeNormal2D() : FVector(Side(), -Side(), 0).GetSafeNormal()) * FMath::Min(B.Range * .8f, 900.f))) return true; break;
			case 7: if (bNear && bEdge && (bAll || HP > MaxHP * .5f) && Will < Odds && Cast(S, Lead)) return true; break;
			case 8: if (Foe && Weak && (Low < .7f || Weak->StunT > 0 || Weak->RootT > 0) && Cast(S, W)) return true; break;
		}
	}
	return false;
}
/** buys towards the advised set, keeps a flask and a scroll, supports keep wards; late gold feeds the waves */
void AMobaUnit::BotShop()
{
	AMobaGame* G = Game(); if (!Alive() && G->Clock > 1200 && RespawnT > 22 && Gold > BuyoutCost() + 900) { Buyout(); return; }
	if (Alive() && !AtHome()) { if (!IsValid(G->Carts[int32(Team)]) || G->Clock < 90) return; int32 N = 0; for (uint8 K : Crate) N += K > 0; if (N > 1) return; }   // far from home the caravan brings it
	if (Part > 2 && Find(2) < 0 && G->Stock[int32(Team)] > 0) Buy(2); if (G->Clock < 900 && Find(0) < 0 && Gold > 60) Buy(0);
	if (Part > 1) { const int32* X = G->WaveExtra[int32(Team)]; const int32 Sum = X[0] + X[1] + X[2]; if (Sum < 5 && G->Clock > 300 + Sum * 150 && Gold > 700) BuyWave(X[2] == 0 && Sum >= 2 ? 2 : X[0] <= X[1] ? 0 : 1); }
	auto Has = [this](int32 I) { if (Find(I) >= 0) return true; for (uint8 K : Crate) if (K == I + 1) return true; return false; };
	for (int32 I : Build(Part, Style))
	{
		if (Has(I) || (I == Boots && Has(WatchBoots))) continue; if (Buy(I)) continue;
		if (I == Boots) return; bool bGot = false; for (int32 Q : {Item(I).A, Item(I).B}) if (Q >= 0 && !Has(Q) && Buy(Q)) bGot = true; if (!bGot) return;
	}
}
/** things worth leaving the lane for: dodging, items, wards, runes, a gank, shopping */
bool AMobaUnit::BotErrands(float Hp, int32 Rivals, int32 Pals)
{
	AMobaGame* G = Game(); const float Now = G->Clock; const FVector L = GetActorLocation();
	// step aside from a bolt that is about to hit
	static const float Reflex[] = {0, .35f, .8f}; if (G->BotLevel > 0 && StunT <= 0) for (const auto& W : G->Bolts) if (const AMobaFx* F = W.Get(); F && F->From.IsValid() && F->From->Team != Team)
	{
		const FVector D = (L - F->GetActorLocation()) * FVector(1, 1, 0); const float Al = FVector::DotProduct(D, F->Dir), Off = (D - F->Dir * Al).Size(); if (Al < 0 || Al > 700 || Off > F->Width + 70) continue;
		if (FMath::FRand() < Reflex[G->BotLevel % 3]) { const FVector Sd = F->Dir.RotateAngleAxis(FVector::CrossProduct(F->Dir, D).Z >= 0 ? 90 : -90, FVector::UpVector); OrderMove(L + Sd * 220); return true; }
	}
	if (Hp < .55f && Find(0) >= 0 && RegenT <= 0 && Now - LastHitGame > 1) Use(Find(0), L); if (Mana < MaxMana * .3f && Find(1) >= 0 && BrewT <= 0) Use(Find(1), L);
	// a ward where it matters: rune banks, the pits, the middle of the outer lanes
	if (const int32 S = Find(2); S >= 0 && Rivals == 0 && G->BotLevel > 0 && Now > 30)
	{
		const FVector2D Spots[] = {AMobaGame::RuneAt(0), AMobaGame::RuneAt(1), FMobaMap::Snap(FMobaMap::Pit(0)), FMobaMap::Snap(FMobaMap::Pit(1)), FMobaMap::LaneAt(0, FMobaMap::LaneLen(0) * .5f), FMobaMap::LaneAt(2, FMobaMap::LaneLen(2) * .5f)}; float Best = Part == 4 ? 2600 : 3600; const FVector2D* To = nullptr;
		for (const FVector2D& Q : Spots) { bool bLit = false; for (const AMobaThing* H : G->Things) bLit |= H && H->Type == EThing::Ward && H->Team == Team && FVector2D::Distance(FVector2D(H->GetActorLocation()), Q) < 1000; if (const float D = FVector2D::Distance(Q, Spot()); !bLit && D < Best) { Best = D; To = &Q; } }
		if (To) { if (Best < 520) { Use(S, FVector(*To, 0)); return false; } if (Hp > .6f) { OrderMove(FMobaMap::Ground(*To)); return true; } }
	}
	// the middle hero and the roaming support pick up runes
	if ((Part == 1 || Part == 3) && Hp > .45f && Rivals <= Pals + 1) for (const AMobaThing* H : G->Things) if (H && H->Type == EThing::Rune && FVector::Dist2D(H->GetActorLocation(), L) < 2600) { OrderMove(H->GetActorLocation()); return true; }
	// gank: count what speaks for every other lane, go for 25 seconds
	if (GankT > 0) { GankT -= BotT; }
	else if (Now < TeamUp && Hp > .7f && Level >= 4 && ((Part == 1 && Now > 200) || (Part == 3 && Now > ForestOpens)) && Now > GankWait && G->BotLevel > 0)
	{
		GankWait = Now + 22; int32 Best = 3, To = -1;
		for (int32 k = 0; k < 3; ++k)
		{
			if (k == Duty && Part == 1) continue; int32 Q = 0, Foes = 0, Ours = 0; const float Half = FMobaMap::LaneLen(k) / 2;
			for (AMobaUnit* U : G->Heroes) if (U && U->Alive() && U != this) { float Off = 0; const float A = FMobaMap::Along(k, U->Spot(), &Off); if (FMath::Abs(Off) > 700) continue; if (U->Team != Team) { if (!G->Sees(Team, U)) continue; ++Foes; if ((A - Half) * Side() < 0) Q += 3; if (U->HP < U->MaxHP * .5f) Q += 2; } else { ++Ours; for (int32 z : {0, 3}) if (U->Rank(z) && U->Cool[z] <= 0) { Q += 1; } } }
			Q -= int32(FVector2D::Distance(Spot(), FMobaMap::LaneAt(k, Half)) / 2000); if (Foes == 0 || Foes > Ours + 1) continue; if (Q > Best) { Best = Q; To = k; }
		}
		if (To >= 0) { GankLane = To; GankT = 25; ++G->Ganks; }
	}
	return false;
}
/** active items: what a sensible player would press right now */
bool AMobaUnit::BotItems(AMobaUnit* Foe, float FoeD, float Hp, int32 Pals, int32 Rivals)
{
	AMobaGame* G = Game(); if (G->BotLevel == 0 || StunT > 0) return false; const FVector L = GetActorLocation(), P = Foe ? Foe->GetActorLocation() : L, Off = L + (L - P).GetSafeNormal2D() * 900;
	auto Press = [&](int32 I, const FVector& At) { const int32 S = Find(I); return S >= 0 && BagCool[S] <= 0 && Use(S, At); };
	AMobaUnit* Weak = nullptr; for (AMobaUnit* U : G->Heroes) if (U && U->Alive() && U->Team == Team && FVector::Dist2D(U->GetActorLocation(), L) < 760 && (!Weak || U->HP / U->MaxHP < Weak->HP / Weak->MaxHP)) Weak = U;
	const float Low = Weak ? Weak->HP / Weak->MaxHP : 1; const FVector W = Weak ? Weak->GetActorLocation() : L;
	if (!Foe) return Press(Greed, L);
	// in trouble
	if (Hp < .32f && FoeD < 700 && (Press(Fang, Off) || Press(MistCloak, L) || Press(WatchBoots, Off) || Press(WindStaff, P))) return true;
	if (Low < .45f && Weak && (Press(Shroud, W) || Press(Cross, L) || Press(UnionFlag, L))) return true;
	if (Weak && (Weak->StunT > 0 || Weak->RootT > 0) && Low < .7f && Press(Shroud, W)) return true;
	if (Pals + 1 < Rivals && Hp < .6f) return false;
	// in a fight
	if (FoeD < 650) for (int32 I : {Drum, Claw, SilentEye, SunStaff}) if (FMath::FRand() < .35f && Press(I, P)) return true;
	if (FoeD < 300 && Rivals >= 2 && (Press(Will, L) || Press(Spikes_, L))) return true;
	if (FoeD < 650 && Rivals >= 2 && Pals >= 1 && FMath::FRand() < .2f && Press(Cradle, P)) return true;
	if (Foe->HP < Foe->MaxHP * .3f && FoeD > 350 && FoeD < 900 && Hp > .45f && Press(Fang, P)) return true;
	int32 Spent = 0; for (int32 k = 0; k < 4; ++k) Spent += Rank(k) > 0 && Cool[k] > 6; if (Spent >= 3 && FoeD < 800 && Press(Sands, L)) return true;
	return false;
}
