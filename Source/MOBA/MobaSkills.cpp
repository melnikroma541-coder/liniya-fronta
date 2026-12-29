// Skills of the eight heroes who came after the Captain and the Hunter. Runs on every machine for the picture; everything that changes the match is behind HasAuthority()
#include "MobaUnit.h"
#include "MobaGame.h"
#include "MobaThing.h"

static const FLinearColor Earth(.4f, .26f, .14f), Volt(.3f, .65f, 1), Venom(.4f, .75f, .1f), Gold_(1, .75f, .25f), Leafy(.35f, .95f, .25f), Night(.5f, .3f, 1), Blood(.9f, .06f, .05f), Amber(1, .5f, .08f);

int32 RoleOf(EKind K) { static const int32 R[] = {2, 0, 1, 3, 4, 0, 1, 2, 3, 4}; return int32(K) < HeroNum ? R[int32(K)] : 0; }
const TCHAR* RoleName(int32 R) { static const TCHAR* N[] = {TEXT("Керри"), TEXT("Мидер"), TEXT("Танк"), TEXT("Поддержка"), TEXT("Полная поддержка")}; return N[FMath::Clamp(R, 0, 4)]; }

/** nearest unit of a side to a point, heroes only */
AMobaUnit* AMobaUnit::HeroNear(const FVector& P, float R, bool bAlly) const
{
	AMobaUnit* Best = nullptr; float D = R; for (AMobaUnit* U : Game()->Heroes) if (U && U->Alive() && (U->Team == Team) == bAlly && (bAlly || Game()->Sees(Team, U))) if (const float Q = FVector::Dist2D(P, U->GetActorLocation()); Q < D) { D = Q; Best = U; }
	return Best;
}
void AMobaUnit::Heal(float X, bool bShow, AMobaUnit* By)
{
	if (!HasAuthority() || !Alive()) return; if (By && By != this) By->Healed += FMath::Min(X, MaxHP - HP); HP = FMath::Min(MaxHP, HP + X); if (bShow) { Game()->Tell(EFx::Heal, this); Game()->Burst(GetActorLocation() + FVector(0, 0, 90), FLinearColor(.2f, 1, .3f), 9, 170, 10, .8f, 1.6f); }
}
bool AMobaUnit::Free() const { return ImmuneT <= 0 && StasisT <= 0 && WillT <= 0 && !IsBuilding() && Kind != EKind::Caravan; }
void AMobaUnit::Slow(float T) { if (Free()) SlowT = FMath::Max(SlowT, T); }
void AMobaUnit::Tie(float T) { if (Free()) RootT = FMath::Max(RootT, T); }
void AMobaUnit::Mute(float T) { if (Free()) { SilenceT = FMath::Max(SilenceT, T); ChannelT = 0; } }
void AMobaUnit::Haste(float T, float K) { if (HasteT <= 0 || K > HasteK) HasteK = K; HasteT = FMath::Max(HasteT, T); }
/** drags the unit in a straight line whatever it wants */
void AMobaUnit::Pull(const FVector& To, float T)
{
	if (!HasAuthority() || !Free() || Kind == EKind::Boss) return; EndAction(); FVector2D D(To - GetActorLocation()); PullV = FVector(D / T, 0); PullT = T; StunT = FMath::Max(StunT, T);
}
void AMobaUnit::TakeRune(uint8 S)
{
	static const TCHAR* N[] = {TEXT("руну Скорости"), TEXT("руну Ярости"), TEXT("руну Источника"), TEXT("руну Тени")};
	if (S == 0) Haste(20, .4f); else if (S == 1) FuryT = FMath::Max(FuryT, 30.f); else if (S == 2) { Heal(MaxHP * .4f); Mana = FMath::Min(MaxMana, Mana + MaxMana * .4f); } else HideT = FMath::Max(HideT, 20.f);
	Game()->Say(FString::Printf(TEXT("%s забирает %s"), Def(Kind).Title, N[S & 3])); Game()->Sfx(TEXT("LevelUp"), GetActorLocation(), .6f);
}
/** something thrown by this hero has reached a target */
void AMobaUnit::BoltHit(AMobaUnit* U, uint8 Tag, float Dmg)
{
	if (!HasAuthority() || !U) return; const FVector L = U->GetActorLocation();
	switch (Tag)
	{
		case TagHook: if (U->Alive()) { const FVector To = GetActorLocation() + (L - GetActorLocation()).GetSafeNormal2D() * 140; U->Pull(To, .38f); } if (Master(0)) Cool[0] *= .5f; break;
		case TagSpark: if (Master(0)) { int32 N = 0; Game()->Around(L, 420, [&](AMobaUnit* V) { if (V != U && V->Team != Team && !V->IsBuilding() && N < 2) { ++N; V->TakeHit(Dmg * .7f, this); Game()->Zap(V->GetActorLocation()); Game()->Tell(EFx::Zap, V); } }); } break;
		case TagStone: U->Slow(1.5f); if (Master(0)) { const FVector Q = L + CastDir * 160; Game()->Around(Q, 210, [&](AMobaUnit* V) { if (V != U && V->Team != Team && !V->IsBuilding()) V->TakeHit(Dmg * .75f, this); }); Game()->Burst(Q, Earth, 24, 460, 16, .7f); } break;
		case TagRoot: U->Tie(1.5f); break;
		default: break;
	}
}
void AMobaUnit::Skill(int32 S, int32 Hit, float P, bool M)
{
	const FAbilityDef& A = Ability(Kind, S); const FVector L = GetActorLocation(), F = CastDir, Up(0, 0, 100); AMobaGame* W = Game(); const bool bHost = HasAuthority(); const int32 Rk = Rank(S);
	auto Bolt = [&](float Range, float Width, float Dmg, FLinearColor C, uint8 Tag, bool bFirst, const FVector& Dir) { if (AMobaFx* X = W->Bolt(this, L + Dir * 60 + Up, Dir, Range, Width, Dmg, C)) { X->Tag = Tag; X->bFirst = bFirst; } };
	auto Later = [&](float T, TFunction<void(AMobaUnit*)> Do) { FTimerHandle H; TWeakObjectPtr<AMobaUnit> Me = this; GetWorldTimerManager().SetTimer(H, [Me, Do] { if (Me.IsValid() && Me->Game()) Do(Me.Get()); }, T, false); };
	switch (Kind)
	{
		case EKind::Gromnitsa:
			if (S == 0) { W->Sfx(TEXT("Gromnitsa_0"), L); W->Burst(L + F * 80 + Up, Volt, 12, 260, 9, .35f); Bolt(A.Range, A.Radius, 95 * P, Volt, TagSpark, true, F); }
			else if (S == 1)
			{
				W->Sfx(TEXT("Gromnitsa_1"), Aim); const FVector Side = F.RotateAngleAxis(90, FVector::UpVector) * 270;
				for (int32 i = 0; i < (M ? 2 : 1); ++i) { const FVector Q = FMobaMap::Ground(FVector2D(Aim + Side * i)); W->Ring(Q, A.Radius, Volt, .9f + .4f * i, true); Later(.9f + .4f * i, [Q, P, R = A.Radius](AMobaUnit* U) { AMobaGame* G = U->Game(); G->Zap(Q, 2.6f); G->Sfx(TEXT("Gromnitsa_1b"), Q); G->Shake(Q, .5f); G->Ring(Q, R, Volt, .5f, true); G->Crown(TEXT("Crystal"), Q, R * .55f, 7, .8f, 1.3f, TEXT("M_Shot"), FLinearColor(.08f, .3f, .8f)); U->Area(Q, R, 120 * P, 1); }); }
			}
			else if (S == 2) { W->Zap(L, 1.6f); W->Zap(Aim, 1.6f); W->Burst(L + Up, Volt, 30, 420, 11, .5f); W->Ring(L, 140, Volt, .4f, true); W->Sfx(TEXT("Gromnitsa_2"), L); if (M) Area(L, 230, 90 * P); if (bHost) { SetActorLocation(FMobaMap::Ground(FMobaMap::Snap(FVector2D(Aim)))); Dest = GetActorLocation(); } W->Burst(Aim + Up, Volt, 24, 380, 10, .5f); }
			else { W->Sfx(TEXT("Gromnitsa_3"), L); W->Shake(L, .3f); W->Ring(L, A.Radius, Volt, .8f, true); AMobaThing::Put(this, EThing::Storm, L, A.Radius, 5, P, M); }
			break;
		case EKind::Lovchiy:
			if (S == 0) { W->Sfx(TEXT("Lovchiy_0"), L); Bolt(A.Range, A.Radius, 80 * P, FLinearColor(.8f, .7f, .45f), TagHook, true, F); }
			else if (S == 1) { W->Sfx(TEXT("Lovchiy_1"), L); if (bHost) { W->Trim(EThing::Trap, this, 3); AMobaThing::Put(this, EThing::Trap, FVector(FMobaMap::Snap(FVector2D(Aim)), 0), 95, 60, P, M); } }
			else if (S == 2) { W->Sfx(TEXT("Lovchiy_2"), L); for (int32 i = -1; i < 2; ++i) W->Push(TEXT("Wolf"), L + Up * .8f, F.RotateAngleAxis(38.f * i, FVector::UpVector), 420, 1.5f, .9f, TEXT("M_Soft"), Gold_); W->Ring(L, A.Radius, Gold_, .7f); if (bHost) for (AMobaUnit* U : W->Heroes) if (U && U->Alive() && U->Team == Team && FVector::Dist2D(L, U->GetActorLocation()) < A.Radius) { U->Haste(4, .25f + .03f * Rk); if (M) U->SlowT = 0; } }
			else { AMobaUnit* U = HeroNear(Aim, 500, false); W->Sfx(TEXT("Lovchiy_3"), L); if (U) { W->Above(U, TEXT("Wolf"), 330, 1.1f, 8, TEXT("M_Soft"), Blood); W->Ring(U->GetActorLocation(), 130, Blood, .9f); if (bHost) { U->MarkT = 8; U->VulnT = 8; U->VulnK = .05f + .05f * Rk; U->Marker = this; } } else if (bHost) { Cool[3] = 3; Mana += A.Mana; } }
			break;
		case EKind::Lekar:
			if (S == 0) { AMobaUnit* U = HeroNear(Aim, 380, true); if (!U) U = this; W->Sfx(TEXT("Lekar_0"), U->GetActorLocation()); W->Above(U, TEXT("Lantern"), 250, 1, 1.1f); W->Burst(U->GetActorLocation() + Up * 2.2f, Gold_, 14, 160, 9, .8f, .4f); W->Ring(U->GetActorLocation(), 110, Gold_, .6f); if (bHost) { U->Heal(100 * P, true, this); if (M) { AMobaUnit* V = nullptr; for (AMobaUnit* H : W->Heroes) if (H && H != U && H->Alive() && H->Team == Team && FVector::Dist2D(H->GetActorLocation(), U->GetActorLocation()) < 600 && (!V || H->HP / H->MaxHP < V->HP / V->MaxHP)) V = H; if (V) V->Heal(100 * P, true, this); } } }
			else if (S == 1) { W->Sfx(TEXT("Lekar_1"), Aim); W->Burst(Aim, FLinearColor(.6f, .2f, .9f), 26, 420, 13, .7f); Area(Aim, A.Radius, 80 * P); AMobaThing::Put(this, EThing::Flask, Aim, A.Radius, M ? 5 : 3); }
			else if (S == 2) { AMobaUnit* U = HeroNear(Aim, 380, true); if (!U) U = this; W->Sfx(TEXT("Lekar_2"), U->GetActorLocation()); W->Orbit(U, TEXT("Leaf"), 8, 85, 90, .5f, 1.1f, 620, TEXT("M_Shot"), Leafy, 40); W->Ring(U->GetActorLocation(), 110, Leafy, .5f); W->Burst(U->GetActorLocation() + Up, Leafy, 12, 220, 9, .6f, 1.5f); if (bHost) { U->StunT = U->RootT = U->SilenceT = U->SlowT = U->WeakT = 0; U->Haste(3, .3f); if (M) U->ImmuneT = 2; } }
			else { AMobaUnit* U = HeroNear(Aim, 420, true); if (!U) U = this; const float T = 2.5f + .5f * Rk; W->Sfx(TEXT("Lekar_3"), U->GetActorLocation()); W->Orbit(U, TEXT("Lantern"), 4, 120, 85, .7f, T, 110); W->Ring(U->GetActorLocation(), 150, Gold_, .9f, true); if (bHost) { U->DeathlessT = T; if (M) { TWeakObjectPtr<AMobaUnit> V = U; Later(T, [V](AMobaUnit*) { if (V.IsValid()) V->Heal(V->MaxHP * .3f); }); } } }
			break;
		case EKind::Rubaka:
			if (S == 0) { W->Sfx(TEXT("Rubaka_0"), L); W->Slash(this, 190, FLinearColor(.4f, .6f, 1), .5f, 0, .3f); { const FVector Sd = F.RotateAngleAxis(90, FVector::UpVector) * 55; for (int32 i = -1; i < 2; i += 2) W->Push(TEXT("Sabre"), L + Up + Sd * i, F, A.Range, 1.7f, .4f, TEXT("M_Soft"), FLinearColor(.4f, .6f, 1)); } if (bHost) { const FVector E = L + F * A.Range; TArray<AMobaUnit*> In; W->Around((L + E) * .5f, A.Range, [&](AMobaUnit* U) { if (U->Team != Team && !U->IsBuilding() && FMath::PointDistToSegment(U->GetActorLocation() * FVector(1, 1, 0), L * FVector(1, 1, 0), E * FVector(1, 1, 0)) < A.Radius + Def(U->Kind).Radius) In.Add(U); }); for (AMobaUnit* U : In) U->TakeHit(70 * P, this); } }
			else if (S == 1) { W->Sfx(TEXT("Rubaka_1"), L); W->Orbit(this, TEXT("Sabre"), 3, 85, 110, 1.5f, 1, 900, TEXT("M_Soft"), Blood); W->Burst(L + Up, Blood, 12, 240, 9, .5f); BleedHits = 3; }
			else if (S == 2) { W->Slash(this, 150, FLinearColor(.8f, .9f, 1), .9f, 1400, .5f); W->Orbit(this, TEXT("Sabre"), 5, 115, 100, 1.5f, 1.1f + .1f * Rk, 1300); W->Sfx(TEXT("Rubaka_2"), L); if (bHost) { EvadeT = 1.1f + .1f * Rk; if (M) Haste(EvadeT + 2, .3f); } }
			else { W->Sfx(TEXT("Rubaka_3"), L); W->Shake(L, .3f); W->Slash(this, 230, Blood, .9f, 1500, .5f); W->Orbit(this, TEXT("Sabre"), 6, 135, 105, 1.6f, 5.f + Rk, 420, TEXT("M_Soft"), Blood); if (bHost) RageT = 5 + Rk; }
			break;
		case EKind::Top:
			if (S == 0) { W->Sfx(TEXT("Top_0"), Aim); W->Burst(Aim, Venom, 24, 340, 13, .7f); AMobaThing::Put(this, EThing::Puddle, Aim, A.Radius, 4, P, M); }
			else if (S == 1) { AMobaUnit* U = HeroNear(Aim, 380, false); W->Sfx(TEXT("Top_1"), U ? U->GetActorLocation() : L); if (U) { W->Above(U, TEXT("Skull"), 270, .9f, 4); W->Ring(U->GetActorLocation(), 120, Venom, .8f, true); W->Burst(U->GetActorLocation() + Up, Venom, 16, 200, 10, .7f); if (bHost) U->Curse(this, 4, .15f + .05f * Rk); } else if (bHost) { Cool[1] = 2; Mana += A.Mana; } }
			else if (S == 2) { W->Sfx(TEXT("Top_2"), L); W->Burst(L + Up, FLinearColor(.6f, .7f, .6f), 34, 260, 18, .9f, .7f, true); if (bHost) { HideT = 2 + .5f * Rk; Haste(HideT, .25f); if (M) Boost = 1.3f; } }
			else { W->Sfx(TEXT("Top_3"), Aim); W->Shake(Aim, .5f); W->Burst(Aim, Venom, 44, 420, 16, .9f); AMobaThing::Put(this, EThing::Mire, Aim, A.Radius, 4, P, M); }
			break;
		case EKind::Valun:
			if (S == 0) { W->Sfx(TEXT("Valun_0"), L); Bolt(A.Range, A.Radius, 80 * P, FLinearColor(.55f, .4f, .25f), TagStone, true, F); }
			else if (S == 1)
			{
				const float T = 4 + Rk; W->Sfx(TEXT("Valun_1"), L); W->Burst(L + Up, Earth, 26, 300, 16, .7f); W->Orbit(this, TEXT("Boulder"), 6, 145, 105, .42f, T, 95); W->Ring(L, 170, Amber, .7f, true);
				if (bHost) { GuardT = T; GuardK = .6f; } if (M) Later(T, [P](AMobaUnit* U) { AMobaGame* G = U->Game(); const FVector Q = U->GetActorLocation(); G->Burst(Q + FVector(0, 0, 100), Earth, 34, 620, 16, .7f); G->Ring(Q, 300, Amber, .5f, true); G->Crown(TEXT("Spikes"), Q, 200, 7, .7f, 1.1f); U->Area(Q, 300, 90 * P); });
			}
			else if (S == 2)
			{
				if (Hit == 0) { W->Sfx(TEXT("Valun_2"), L); if (bHost) { Grabbed = HeroNear(L + F * 90, 260, false); if (AMobaUnit* U = Grabbed.Get()) { U->Pull(L + F * 100, .3f); U->Stun(.5f); } } }
				else { W->Sfx(TEXT("Valun_2b"), L); W->Shake(L, .3f); if (AMobaUnit* U = Grabbed.Get(); bHost && U && U->Alive()) { const FVector To(FMobaMap::Snap(FVector2D(L + F * 480)), 0); U->Pull(To, .4f); U->TakeHit(70 * P, this); TWeakObjectPtr<AMobaUnit> V = U; if (M) Later(.42f, [V](AMobaUnit* Me) { if (!V.IsValid()) return; const FVector Q = V->GetActorLocation(); Me->Game()->Burst(Q, Earth, 26, 420, 15, .6f); Me->Game()->Crown(TEXT("Spikes"), Q, 130, 6, .6f, 1); Me->Game()->Around(Q, 230, [&](AMobaUnit* X) { if (X != V.Get() && X->Team != Me->Team && !X->IsBuilding()) X->Stun(1); }); }); Grabbed.Reset(); } }
			}
			else { const float R = A.Radius * (M ? 1.33f : 1); W->Sfx(TEXT("Valun_3"), L); W->Shake(L, .8f); W->Burst(L, Earth, 40, 640, 19, .8f, 1.2f); W->Ring(L, R, Amber, .6f, true); W->Effect(3, L + FVector(0, 0, 4), TEXT("/Engine/BasicShapes/Plane.Plane"), TEXT("M_Crack"), Amber, FVector(R / 46, R / 46, 1), 1.6f, FRotator(0, FMath::FRand() * 360, 0)); W->Crown(TEXT("Spikes"), L, R * .45f, 6, .8f, 1.2f); W->Crown(TEXT("Spikes"), L, R * .85f, 11, 1.15f, 1.4f); Area(L, R, 70 * P, Hit == 2 ? .8f : 0, 1); }
			break;
		case EKind::Nochnitsa:
			if (S == 0) { W->Sfx(TEXT("Nochnitsa_0"), L); W->Shake(L, .35f); W->Burst(L, Night, 26, 420, 13, .6f); W->Ring(L, A.Radius, Night, .5f, true); W->Crown(TEXT("Feather"), L, A.Radius * .6f, 9, 1.1f, 1); Area(L, A.Radius, 85 * P, M ? .6f : 0, 1.5f); }
			else if (S == 1) { const float R = A.Radius * (M ? 1.33f : 1); W->Sfx(TEXT("Nochnitsa_1"), L); W->Ring(L, R, Night, .7f); W->Ring(L, R * .6f, Night, .5f); for (int32 i = 0; i < 6; ++i) W->Push(TEXT("Owl"), L + Up * .4f, F.RotateAngleAxis(60.f * i, FVector::UpVector), R, 2.f, .8f, TEXT("M_Soft"), Night); Area(L, R, 60 * P); if (bHost) W->Around(L, R, [&](AMobaUnit* U) { if (U->Team != Team) U->Mute(2); }); }
			else if (S == 2) { W->Sfx(TEXT("Nochnitsa_2"), L); if (bHost) { const FVector Side = F.RotateAngleAxis(90, FVector::UpVector) * 420; for (int32 i = 0; i < (M ? 2 : 1); ++i) AMobaThing::Put(this, EThing::Owl, M ? Aim + Side * (i ? 1 : -1) : Aim, 900, 8); } }
			else { W->Sfx(TEXT("Nochnitsa_3"), L); W->Ring(L, 900, Night, 1.1f, true); W->Above(this, TEXT("Moon"), 330, 1.f, 6.f + 2 * Rk); if (bHost) { const float T = 6 + 2 * Rk; W->NightT[1 - int32(Team)] = T; for (AMobaUnit* U : W->Heroes) if (U && U->Alive() && U->Team == Team) { U->Haste(T, .15f); U->bNightHit = M; } W->Say(TEXT("Полночь накрывает поле боя")); } }
			break;
		case EKind::Travnitsa:
			if (S == 0) { W->Sfx(TEXT("Travnitsa_0"), L); W->Burst(L + F * 90, Earth, 16, 260, 12, .5f); Bolt(A.Range, A.Radius, 70 * P, Leafy, TagRoot, !M, F); }
			else if (S == 1) { AMobaUnit* U = HeroNear(Aim, 380, true); if (!U) U = this; W->Sfx(TEXT("Travnitsa_1"), U->GetActorLocation()); W->Orbit(U, TEXT("Bark"), 5, 95, 75, .8f, 5, 70); W->Burst(U->GetActorLocation() + Up, Leafy, 12, 200, 10, .7f, 1.2f); if (bHost) { U->Shield = 120 * P; U->ShieldT = 5; U->bBarkBurst = M; } }
			else if (S == 2) { W->Sfx(TEXT("Travnitsa_2"), Aim); W->Burst(Aim, FLinearColor(1, .5f, .75f), 14, 200, 9, .7f, 1.4f); if (bHost) { W->Trim(EThing::Flower, this, 3); AMobaThing::Put(this, EThing::Flower, FVector(FMobaMap::Snap(FVector2D(Aim)), 0), 95, 30, P, M); } }
			else { W->Sfx(TEXT("Travnitsa_3"), L); W->Ring(L, A.Radius, Leafy, 1, true); AMobaThing::Put(this, EThing::Grove, L, A.Radius, 6, .02f + .01f * Rk, M); }
			break;
		default: break;
	}
}
void AMobaUnit::Curse(AMobaUnit* From, float T, float K) { VulnT = T; VulnK = K; CurseT = T; Curser = From; Slow(T); }
