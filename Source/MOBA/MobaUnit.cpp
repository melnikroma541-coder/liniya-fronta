#include "MobaUnit.h"
#include "MobaGame.h"
#include "MobaAnim.h"
#include "MobaPlayer.h"
#include "Net/UnrealNetwork.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

// Ranges are measured edge to edge.
const FUnitDef& Def(EKind K)
{
	static const FUnitDef D[] = {
		//  title            asset           HP   +lvl Dmg  +lvl  int   range speed rad  h    gold xp  hit    anim  ranged
		{TEXT("Капитан"),    TEXT("Captain"),      800, 95, 58, 4.4f, 1.25f, 95, 370, 48, 220, 0, 180, 12 / 30.f, 2.58f, false},
		{TEXT("Охотник"),    TEXT("Hunter"),       550, 60, 43, 3.6f, 1.30f, 460, 355, 42, 200, 0, 180, 15 / 30.f, 3.09f, true},
		{TEXT("Мечник"),     TEXT("Creep_Sword"),  420, 0, 17, 0, 1.10f, 40, 310, 34, 117, 38, 55, 11 / 30.f, 2.0f, false},
		{TEXT("Маг"),        TEXT("Creep_Mage"),   260, 0, 24, 0, 1.40f, 420, 310, 32, 117, 46, 65, 12 / 30.f, 2.0f, true},
		{TEXT("Щитовик"),    TEXT("Creep_Shield"), 780, 0, 14, 0, 1.20f, 40, 310, 38, 117, 70, 75, 9 / 30.f, 2.0f, false},
		{TEXT("Лучник"),     TEXT("Creep_Archer"), 300, 0, 32, 0, 1.40f, 480, 310, 32, 117, 68, 75, 13 / 30.f, 2.0f, true},
		{TEXT("Знаменосец"), TEXT("Creep_Banner"), 460, 0, 14, 0, 1.30f, 60, 310, 34, 117, 80, 80, 11 / 30.f, 2.0f, false},
		{TEXT("Древень"),    TEXT("Sprout"),       360, 0, 22, 0, 1.20f, 40, 300, 38, 135, 34, 48, 11 / 30.f, 2.2f, false},
		{TEXT("Голем"),      TEXT("Golem"),       1050, 0, 46, 0, 1.70f, 60, 270, 62, 235, 95, 130, 20 / 30.f, 1.4f, false},
		{TEXT("Каменный страж"), TEXT("Boss"),    3800, 0, 95, 0, 1.90f, 90, 300, 115, 430, 150, 500, 20 / 30.f, 2.4f, false},
		{TEXT("Башня"),      TEXT("SM_Tower"),    2900, 0, 92, 0, 1.10f, 560, 0, 185, 600, 0, 120, 0, 1, true},
		{TEXT("Трон"),       TEXT("SM_Throne"),   4200, 0, 0, 0, 1.00f, 0, 0, 300, 450, 0, 0, 0, 1, false}};
	return D[int32(K)];
}
const FAbilityDef& Ability(EKind Hero, int32 S)
{
	static const FAbilityDef A[2][4] = {
		{{TEXT("Удар щитом"), TEXT("Рывок вперёд, урон и оглушение"), TEXT("Ability1_ShieldBash"), TEXT("ударная волна бьёт вдвое дальше"), 9, 70, 260, 195, {10 / 30.f}, false},
		 {TEXT("Обвал"), TEXT("Прыжок с молотом: урон по площади и замедление"), TEXT("Ability2_HammerSlam"), TEXT("через мгновение земля содрогается ещё раз"), 13, 90, 520, 295, {19 / 30.f}, false},
		 {TEXT("Боевой клич"), TEXT("Меньше урона по тебе, больше урона у крипов рядом"), TEXT("Ability3_WarCry"), TEXT("клич лечит тебя и союзников рядом"), 18, 60, 0, 650, {13 / 30.f}, false},
		 {TEXT("Вихрь"), TEXT("Вращение с молотом, можно двигаться"), TEXT("Ultimate_Whirlwind"), TEXT("вихрь затягивает врагов к тебе"), 60, 140, 0, 335, {.43f, .68f, .93f, 1.18f}, true}},
		{{TEXT("Мощный выстрел"), TEXT("Стрела пробивает всех на линии"), TEXT("Ability1_PowerShot"), TEXT("летят сразу три стрелы веером"), 9, 75, 1250, 80, {1.0f}, false},
		 {TEXT("Дождь стрел"), TEXT("Стрелы накрывают область и замедляют"), TEXT("Ability2_ArrowRain"), TEXT("дождь идёт почти вдвое дольше"), 14, 90, 900, 305, {.8f}, false},
		 {TEXT("Перекат"), TEXT("Рывок; следующая атака сильнее на 60%"), TEXT("Ability3_DodgeRoll"), TEXT("усиливает три атаки вместо одной"), 11, 45, 430, 0, {.05f}, false},
		 {TEXT("Тройной выстрел"), TEXT("Три пробивающие стрелы подряд"), TEXT("Ultimate_TripleShot"), TEXT("пять стрел вместо трёх"), 60, 140, 1400, 90, {16 / 30.f, 26 / 30.f, 36 / 30.f}, false}}};
	return A[int32(Hero)][S];
}
static const FLinearColor TeamGlow(ETeam T) { return T == ETeam::Blue ? FLinearColor(.1f, .8f, 1) : FLinearColor(1, .25f, .08f); }

AMobaUnit::AMobaUnit()
{
	PrimaryActorTick.bCanEverTick = true; bReplicates = true; bAlwaysRelevant = true; SetReplicateMovement(false); SetNetUpdateFrequency(15); SetMinNetUpdateFrequency(4);
	Root = CreateDefaultSubobject<USceneComponent>("Root"); RootComponent = Root;
	Body = CreateDefaultSubobject<USkeletalMeshComponent>("Body"); Body->SetupAttachment(Root);
	Shell = CreateDefaultSubobject<UStaticMeshComponent>("Shell"); Shell->SetupAttachment(Root);
	for (UPrimitiveComponent* C : {(UPrimitiveComponent*)Body, (UPrimitiveComponent*)Shell}) { C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetRelativeRotation(FRotator(0, -90, 0)); }
}
AMobaGame* AMobaUnit::Game() const { return AMobaGame::Of(this); }

void AMobaUnit::SetupLook()
{
	const FString N = Def(Kind).Asset; UMeshComponent* C = Body; Mats.Reset();
	if (IsBuilding()) { Shell->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/Static/%s.%s"), *N, *N))); C = Shell; }
	else Body->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/%s/SK_%s.SK_%s"), *N, *N, *N)));
	C->EmptyOverrideMaterials();   // a guest builds the unit before its kind arrives: drop the look of the default kind
	for (int32 i = 0; i < C->GetNumMaterials(); ++i)
		if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(i))
		{
			M->SetScalarParameterValue("TeamAmt", Team == ETeam::Red && Kind != EKind::Hunter ? 1 : 0); M->SetScalarParameterValue("TeamLeaf", Team == ETeam::Red && Kind == EKind::Hunter ? 1 : 0); Mats.Add(M);
		}
}
bool AMobaUnit::Wears() const { FString N = Def(Kind).Asset; N.RemoveFromStart(TEXT("SM_")); for (const auto& M : Mats) if (!M || !M->Parent || !M->Parent->GetName().StartsWith(TEXT("MI_") + N)) return false; return Mats.Num() > 0; }
void AMobaUnit::OnConstruction(const FTransform& X) { Super::OnConstruction(X); SetupLook(); }
void AMobaUnit::BeginPlay()
{
	Super::BeginPlay(); SetupLook();
	const FUnitDef& D = Def(Kind); if (IsHero()) NetPriority = 3; if (HasAuthority()) HP = MaxHP = D.HP * (IsCreep() && Game() ? Game()->Might[int32(Team)] : 1); Den = LastSpot = Spot(); ThinkT = FMath::FRand() * .3f; Dest = GetActorLocation();
	if (IsHero() && HasAuthority()) Mana = MaxMana = 260;
	if (AMobaGame* G = Game()) G->Units.Add(this);
	if (!HasAuthority() && !IsBuilding()) { SetActorLocation(FMobaMap::Ground(FVector2D(Pose.X, Pose.Y))); if (!Alive()) DeadT = 9; }
	if (!IsBuilding()) { Body->SetAnimationMode(EAnimationMode::AnimationBlueprint); Body->SetAnimInstanceClass(UMobaAnim::StaticClass()); Anim(TEXT("Idle"), true); }
}
void AMobaUnit::EndPlay(const EEndPlayReason::Type R) { if (AMobaGame* G = Game()) G->Units.Remove(this); Super::EndPlay(R); }

static const TCHAR* Clips[] = {TEXT("Idle"), TEXT("Run"), TEXT("RunLeft"), TEXT("RunRight"), TEXT("TurnLeft"), TEXT("TurnRight"), TEXT("Stun"), TEXT("Attack"), TEXT("Death"), TEXT("Ability1_ShieldBash"), TEXT("Ability2_HammerSlam"), TEXT("Ability3_WarCry"), TEXT("Ultimate_Whirlwind"), TEXT("Ability1_PowerShot"), TEXT("Ability2_ArrowRain"), TEXT("Ability3_DodgeRoll"), TEXT("Ultimate_TripleShot")};
void AMobaUnit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AMobaUnit, Kind, COND_InitialOnly); DOREPLIFETIME_CONDITION(AMobaUnit, Team, COND_InitialOnly); DOREPLIFETIME_CONDITION(AMobaUnit, Lane, COND_InitialOnly); DOREPLIFETIME_CONDITION(AMobaUnit, Tier, COND_InitialOnly);
	DOREPLIFETIME(AMobaUnit, HP); DOREPLIFETIME(AMobaUnit, MaxHP); DOREPLIFETIME(AMobaUnit, Mana); DOREPLIFETIME(AMobaUnit, MaxMana); DOREPLIFETIME(AMobaUnit, Gold); DOREPLIFETIME(AMobaUnit, XP); DOREPLIFETIME(AMobaUnit, Level); DOREPLIFETIME(AMobaUnit, Kills); DOREPLIFETIME(AMobaUnit, Deaths); DOREPLIFETIME(AMobaUnit, LastHits); DOREPLIFETIME(AMobaUnit, Denies);
	DOREPLIFETIME(AMobaUnit, Ranks); DOREPLIFETIME(AMobaUnit, Points); DOREPLIFETIME(AMobaUnit, Items); DOREPLIFETIME(AMobaUnit, Cool); DOREPLIFETIME(AMobaUnit, RespawnT); DOREPLIFETIME(AMobaUnit, Who); DOREPLIFETIME(AMobaUnit, Flags); DOREPLIFETIME(AMobaUnit, Pose); DOREPLIFETIME(AMobaUnit, bBot);
}
void AMobaUnit::OnRep_HP(float Old) { if (HP < Old - .5f) { FlashT = .12f; PunchT = .16f; LastHitT = GetWorld()->GetTimeSeconds(); } if (HP > 0 && Old <= 0) { DeadT = 0; Ghost = 1; Past.Reset(); } if (HP <= 0 && Old > 0 && IsBuilding()) if (AMobaGame* G = Game()) G->ShowDeath(this); }
void AMobaUnit::OnRep_Level(int32 Old) { if (Level > Old && IsHero() && HasActorBegunPlay()) Grown(Old); }
void AMobaUnit::OnRep_Pose(const FPose& Old)
{
	Past.Add({GetWorld()->GetTimeSeconds(), FVector2D(Pose.X, Pose.Y), Pose.Yaw * 360.f / 65536}); if (Past.Num() > 8) Past.RemoveAt(0);
	if (!HasActorBegunPlay() || IsBuilding()) return; const uint8 C = FMath::Min<uint8>(Pose.Clip, UE_ARRAY_COUNT(Clips) - 1); if (C != Old.Clip || Pose.Seq != Old.Seq || Pose.Rate != Old.Rate) Anim(Clips[C], C < 7, Pose.Rate / 32.f);
}
/** a guest's copy: glides between received positions a moment in the past, so it moves evenly whatever the connection does */
void AMobaUnit::Guest(float Dt)
{
	if (IsBuilding()) return;
	StunT = Flags & 1 ? .3f : 0; SlowT = Flags & 2 ? .3f : 0; GuardT = Flags & 4 ? .3f : 0; FuryT = Flags & 8 ? .3f : 0;
	if (Past.Num())
	{
		const double T = GetWorld()->GetTimeSeconds() - .13; int32 I = 0; while (I < Past.Num() - 1 && Past[I + 1].T <= T) ++I; FVector2D P = Past[I].P; float Yaw = Past[I].Yaw;
		if (I < Past.Num() - 1) { const float A = FMath::Clamp((T - Past[I].T) / FMath::Max(.001, Past[I + 1].T - Past[I].T), 0., 1.); if (FVector2D::Distance(P, Past[I + 1].P) < 900) P = FMath::Lerp(P, Past[I + 1].P, A); else P = Past[I + 1].P; Yaw += FMath::FindDeltaAngleDegrees(Yaw, Past[I + 1].Yaw) * A; }
		SetActorLocationAndRotation(FMobaMap::Ground(P), FRotator(0, Yaw, 0));
	}
	if (Alive() && Pose.Clip >= 1 && Pose.Clip <= 3) Steps(Dt);
}
void AMobaUnit::Replay(const FFxEvent& E)
{
	switch (EFx(E.T))
	{
		case EFx::Land: Empowered = E.P; LandAttack(E.B); break;
		case EFx::Exec: CastDir = E.D; Aim = E.V; Execute(E.P >> 4, E.P & 15); break;
		case EFx::Swing: Game()->Sfx(TEXT("Swing"), GetActorLocation(), .7f); break;
		case EFx::Start: { static const TCHAR* Start[2][4] = {{TEXT("Swing"), TEXT("SwingHeavy"), nullptr, nullptr}, {nullptr, nullptr, TEXT("Roll"), nullptr}}; if (IsHero()) if (const TCHAR* N = Start[int32(Kind)][E.P & 3]) Game()->Sfx(N, GetActorLocation()); break; }
		case EFx::Death: Game()->ShowDeath(this); break;
		case EFx::Stun: Game()->Sfx(TEXT("Stun"), GetActorLocation(), .5f); break;
		default: break;
	}
}
void AMobaUnit::Grown(int32 Old)
{
	AMobaGame* G = Game(); if (!G) return;
	if (this == G->Me() && !bBot) G->Hear(FString::Printf(TEXT("Уровень %d: выбери, что прокачать"), Level));
	G->Ring(GetActorLocation(), 150, FLinearColor(1, .9f, .3f), .7f); G->Sfx(TEXT("LevelUp"), GetActorLocation(), .7f, 0);
	if (AMobaFx* B = G->Effect(5, GetActorLocation() + FVector(0, 0, 210), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("M_Soft"), FLinearColor(1, .8f, .25f), FVector(1.3f, 1.3f, 4.2f), .9f)) B->From = this;
}
void AMobaUnit::OnRep_Ranks()
{
	AMobaGame* G = Game(); if (!G) return;
	for (int32 S = 0; S < 5; ++S)
	{
		if (Told[S] == Ranks[S]) continue; Told[S] = Ranks[S]; GrownSlot = S; GrownT = GetWorld()->GetTimeSeconds(); if (this != G->Me()) continue;
		if (S == 4) { G->Hear(FString::Printf(TEXT("Закалка %d: больше здоровья и урона"), Ranks[S])); continue; }
		const TCHAR* N = Ability(Kind, S).Title; G->Hear(Ranks[S] == 1 ? FString::Printf(TEXT("Новый навык: %s"), N) : Master(S) ? FString::Printf(TEXT("Мастерство! %s: %s"), N, Ability(Kind, S).Master) : FString::Printf(TEXT("%s: ранг %d"), N, Ranks[S]));
	}
}
bool AMobaUnit::Learn(int32 S)
{
	if (!HasAuthority() || !IsHero() || !CanLearn(S)) return false;
	--Points; ++Ranks[S]; if (S == 4) { MaxHP += 80; if (Alive()) HP += 80; } OnRep_Ranks(); return true;
}
void AMobaUnit::LearnAll()
{
	while (Points > 0)
	{
		int32 Seen_[5] = {0, 0, 0, 0, 0}, Next = -1;
		for (int32 S : Growth) if (++Seen_[S] > Ranks[S] && CanLearn(S)) { Next = S; break; }
		for (int32 S = 4; Next < 0 && S >= 0; --S) if (CanLearn(S)) Next = S;
		if (!Learn(Next)) return;
	}
}
void AMobaUnit::Steps(float Dt)
{
	if (!IsHero() || (StepT -= Dt) > 0) return; StepT = .3f * 320 / MoveSpeed(); const FVector L = GetActorLocation(); Game()->Burst(L + FVector(0, 0, 6), FLinearColor(.42f, .3f, .18f), 3, 70, 9, .4f, .5f); if (this == Game()->Me()) Game()->Sfx(TEXT("Step"), L, .22f, .15f);
}
void AMobaUnit::Anim(const TCHAR* Name, bool bLoop, float Rate)
{
	if (HasAuthority()) for (uint8 i = 0; i < UE_ARRAY_COUNT(Clips); ++i) if (!FCString::Strcmp(Clips[i], Name)) { if (i != Pose.Clip || !bLoop) ++Pose.Seq; Pose.Clip = i; Pose.Rate = uint8(FMath::Clamp(Rate * 32, 1.f, 255.f)); break; }
	const FString A = Def(Kind).Asset; TObjectPtr<UAnimSequence>& S = Anims.FindOrAdd(Name);
	if (!S) { const FString F = FString::Printf(TEXT("A_%s_%s"), *A, Name); S = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Models/%s/%s.%s"), *A, *F, *F)); }
	if (UMobaAnim* Inst = ::Cast<UMobaAnim>(Body->GetAnimInstance())) Inst->Play(S, bLoop, Rate);
}
float AMobaUnit::Gap(const AMobaUnit* U) const { return FVector::Dist2D(GetActorLocation(), U->GetActorLocation()) - Def(Kind).Radius - Def(U->Kind).Radius; }
float AMobaUnit::Damage() const { const FUnitDef& D = Def(Kind); return (D.Dmg + D.DmgLvl * (Level - 1) + Items[0] * 14 + Ranks[4] * 12) * (FuryT > 0 ? 1.35f : 1) * (HasTrophy() ? 1.25f : 1) * (AuraT > 0 ? 1.3f : 1) * (IsCreep() && Game() ? Game()->Might[int32(Team)] : 1); }
float AMobaUnit::CoolTime(int32 S) const { return Ability(Kind, S).Cooldown * (1 - .08f * FMath::Max(0, Rank(S) - 1)); }
bool AMobaUnit::HasTrophy() const { const AMobaGame* G = IsHero() ? Game() : nullptr; return G && G->TrophyOwner == this; }
FVector AMobaUnit::Home() const { return FMobaMap::Ground(FMobaMap::Home(Side())); }
float AMobaUnit::MoveSpeed() const { return (Def(Kind).Speed + Items[2] * 25) * (SlowT > 0 ? .55f : 1); }
float AMobaUnit::ItemCost(int32 S) const { return (S == 2 ? 250 : 300) + Items[S] * (S == 2 ? 200 : 180); }
float AMobaUnit::WaveCost(int32 S) const { const AMobaGame* G = Game(); return (S == 0 ? 220 : S == 1 ? 260 : 320) + (G ? G->WaveExtra[int32(Team)][S] * 240 : 0); }
bool AMobaUnit::Vulnerable() const
{
	if (!IsBuilding()) return true;
	const AMobaGame* G = Game(); if (!G) return true;
	int32 Left[3] = {0, 0, 0}; for (const AMobaUnit* U : G->Units) if (U && U != this && U->Kind == EKind::Tower && U->Alive() && U->Team == Team) { if (Kind == EKind::Tower && U->Lane == Lane && U->Tier < Tier) return false; ++Left[FMath::Clamp(U->Lane, 0, 2)]; }
	return Kind == EKind::Tower || !Left[0] || !Left[1] || !Left[2];
}

// ---------------------------------------------------------------- commands
void AMobaUnit::OrderMove(const FVector& P)
{
	if (!Alive()) return;
	Order = EOrder::Move; Target = nullptr; StuckT = StuckN = 0;
	// a click inside a building or a tree means "next to it": otherwise the hero would push against it forever
	FVector2D Q(P); for (const AMobaUnit* U : Game()->Units) if (U && U->Alive() && U->IsBuilding()) { const FVector2D C = U->Spot(); const float R = Def(U->Kind).Radius + Def(Kind).Radius + 18; if (FVector2D::Distance(Q, C) < R) { FVector2D D = Q - C; if (D.Size() < 30) D = Spot() - C; Q = C + D.GetSafeNormal() * R; } }
	Dest = FMobaMap::Ground(FMobaMap::Snap(Q));
	if (bAction && ActSlot < 0) EndAction();   // moving cancels a swing
}
void AMobaUnit::OrderAttack(AMobaUnit* U)
{
	if (!Alive() || !U || U == this || (Order == EOrder::Attack && Target == U)) return;
	if (U->Team == Team && !CanDeny(U)) return;
	if (!Game()->Sees(Team, U)) return;
	if (bAction && ActSlot < 0 && ActHits == 0) EndAction();
	Order = EOrder::Attack; Target = U;
}
void AMobaUnit::OrderStop() { Order = EOrder::None; Target = nullptr; if (bAction && ActSlot < 0) EndAction(); }
bool AMobaUnit::BuyItem(int32 S)
{
	if (Items[S] >= 5 || Gold < ItemCost(S)) return false;
	Gold -= ItemCost(S); ++Items[S];
	if (S == 1) { MaxHP += 130; if (Alive()) HP += 130; }
	return true;
}
bool AMobaUnit::BuyWave(int32 S)
{
	int32& N = Game()->WaveExtra[int32(Team)][S];
	if (N >= WaveMax(S) || Gold < WaveCost(S)) return false;
	Gold -= WaveCost(S); ++N;
	static const TCHAR* W[] = {TEXT("щитовик"), TEXT("лучник"), TEXT("знаменосец")};
	Game()->Say(FString::Printf(TEXT("%s: в каждой волне ещё %s"), Team == ETeam::Blue ? TEXT("Застава") : TEXT("Дикий Корень"), W[S]));
	return true;
}
bool AMobaUnit::Cast(int32 S, FVector P)
{
	if (!IsHero() || !Alive() || StunT > 0) return false;
	const FAbilityDef& A = Ability(Kind, S);
	if (!Rank(S) || Cool[S] > 0 || Mana < A.Mana || (bAction && ActSlot >= 0)) return false;
	Mana -= A.Mana; Cool[S] = CoolTime(S);
	FVector D = (P - GetActorLocation()) * FVector(1, 1, 0); if (D.IsNearlyZero()) D = GetActorForwardVector();
	Aim = GetActorLocation() + (A.Range > 0 && D.Size() > A.Range ? D.GetSafeNormal() * A.Range : D); Aim = FMobaMap::Ground(FVector2D(Aim));
	CastDir = D.GetSafeNormal();
	bAction = true; ActSlot = S; ActHits = 0; ActT = 0; ActRate = 1; ActTarget = nullptr; DashT = 0;
	Anim(A.Anim, false, 1); ActLen = Anims.FindRef(A.Anim) ? Anims[A.Anim]->GetPlayLength() : 1;
	{ FFxEvent E; E.T = uint8(EFx::Start); E.P = S; Replay(E); Game()->Tell(EFx::Start, this, nullptr, S); }
	auto SetDash = [&](FVector To, float T) { To.Z = GetActorLocation().Z; Dash = (To - GetActorLocation()) / T; DashT = T; };
	if (Kind == EKind::Captain && S == 0) SetDash(GetActorLocation() + D.GetSafeNormal() * 220, A.Hits[0]);
	if (Kind == EKind::Captain && S == 1) SetDash(Aim, A.Hits[0]);
	if (Kind == EKind::Hunter && S == 2) SetDash(GetActorLocation() + D.GetSafeNormal() * A.Range, .62f);
	return true;
}

// ---------------------------------------------------------------- combat
void AMobaUnit::Area(const FVector& P, float R, float Dmg, float StunTime, float SlowTime)
{
	if (!HasAuthority()) return;
	const TArray<AMobaUnit*> L = ObjectPtrDecay(Game()->Units);
	for (AMobaUnit* U : L)
		if (U && U->Alive() && U->Team != Team && !U->IsBuilding() && FVector::Dist2D(P, U->GetActorLocation()) < R + Def(U->Kind).Radius)
		{
			if (StunTime > 0) U->Stun(StunTime);
			U->SlowT = FMath::Max(U->SlowT, SlowTime); U->TakeHit(Dmg, this);
		}
}
void AMobaUnit::Execute(int32 S, int32 Hit)
{
	const FAbilityDef& A = Ability(Kind, S); const FVector L = GetActorLocation(), F = CastDir; const FLinearColor C(1, .42f, .05f), G(.28f, .95f, .1f); AMobaGame* W = Game();
	static const float Power[] = {1, 1, 1.4f, 1.85f, 2.35f}; const float P = Power[FMath::Clamp(Rank(S) + (S == 3 ? 1 : 0), 0, 4)] * (1 + Level * .015f); const bool M = Master(S);
	auto Side = [](const FVector& D, float Deg) { return D.RotateAngleAxis(Deg, FVector::UpVector); };
	W->Tell(EFx::Exec, this, nullptr, uint8(S << 4 | Hit), Aim, CastDir);
	if (this == W->Me()) W->Snap(FString::Printf(TEXT("%s_%d"), Def(Kind).Asset, S), Kind == EKind::Hunter && S == 1 ? .6f : .1f);
	if (Kind == EKind::Captain) switch (S)
	{
		case 0: W->Sfx(TEXT("Bash"), L); W->Shake(L, .35f); W->Burst(L + F * 110 + FVector(0, 0, 90), C, 18, 420, 11, .45f); Area(L + F * 110, A.Radius, 85 * P, 1.2f); W->Ring(L + F * 110, A.Radius, C);
			if (M) { Area(L + F * 380, A.Radius, 60 * P, .8f); W->Ring(L + F * 380, A.Radius, C, .55f, true); W->Burst(L + F * 380, FLinearColor(.4f, .26f, .14f), 22, 480, 15, .6f); } break;
		case 1: W->Sfx(TEXT("Slam"), L, 1.2f); W->Shake(L, .75f); W->Burst(L + F * 90, FLinearColor(.4f, .26f, .14f), 34, 560, 20, .8f, 1.2f); W->Effect(3, L + F * 90 + FVector(0, 0, 4), TEXT("/Engine/BasicShapes/Plane.Plane"), TEXT("M_Crack"), C, FVector(A.Radius / 46, A.Radius / 46, 1), 1.9f, FRotator(0, FMath::FRand() * 360, 0)); Area(L + F * 60, A.Radius, 105 * P, 0, 2); W->Ring(L + F * 60, A.Radius, C, .6f, true);
			if (M) { FTimerHandle H; TWeakObjectPtr<AMobaUnit> Me = this; const FVector Q = L + F * 60; const float R = A.Radius * 1.2f; GetWorldTimerManager().SetTimer(H, [Me, Q, R, P, C] { if (!Me.IsValid() || !Me->Game()) return; AMobaGame* G2 = Me->Game(); G2->Sfx(TEXT("Slam"), Q, .8f); G2->Shake(Q, .5f); G2->Ring(Q, R, C, .6f, true); G2->Burst(Q, FLinearColor(.4f, .26f, .14f), 26, 620, 17, .8f, 1.3f); Me->Area(Q, R, 60 * P, 0, 1.5f); }, .7f, false); } break;
		case 2: GuardT = 5; W->Sfx(TEXT("WarCry"), L); W->Shake(L, .25f); if (AMobaFx* B = W->Effect(3, L + FVector(0, 0, 105), TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("M_Soft"), C, FVector(2.5f), 5)) B->From = this; W->Ring(L, A.Radius, C, .7f); for (AMobaUnit* U : W->Units) if (U && U->Alive() && U->Team == Team && !U->IsBuilding() && FVector::Dist2D(L, U->GetActorLocation()) < A.Radius) { U->FuryT = 4 + Rank(S); if (M) { if (HasAuthority()) U->HP = FMath::Min(U->MaxHP, U->HP + U->MaxHP * .16f); W->Burst(U->GetActorLocation() + FVector(0, 0, 90), FLinearColor(.2f, 1, .3f), 6, 160, 9, .7f, 1.5f); } } GuardT = 4 + Rank(S); break;
		case 3: W->Sfx(TEXT("Whirl"), L); W->Shake(L, .2f); W->Slash(this, A.Radius, C, .8f, 1500, .3f); W->Burst(L, FLinearColor(.4f, .26f, .14f), 10, 420, 11, .45f, .4f); Area(L, A.Radius, 62 * P); W->Ring(L, A.Radius, C, .3f);
			if (M && HasAuthority()) for (AMobaUnit* U : W->Units) if (U && U->Alive() && U->Team != Team && !U->IsBuilding() && U->Kind != EKind::Boss && FVector::Dist2D(L, U->GetActorLocation()) < A.Radius * 1.6f) { const FVector2D N = U->Spot() + (Spot() - U->Spot()).GetClampedToMaxSize(95); if (FMobaMap::Walk(N)) U->SetActorLocation(FMobaMap::Ground(N)); } break;
	}
	else switch (S)
	{
		case 0: W->Sfx(TEXT("PowerShot"), L); W->Shake(L, .3f); W->Burst(L + F * 90 + FVector(0, 0, 120), G, 14, 330, 9, .35f); W->Bolt(this, L + F * 60 + FVector(0, 0, 120), F, A.Range, A.Radius, 105 * P, G); if (M) for (float D : {-11.f, 11.f}) W->Bolt(this, L + F * 60 + FVector(0, 0, 120), Side(F, D), A.Range, A.Radius, 70 * P, G); break;
		case 1:
			W->Sfx(TEXT("Bow"), L); W->Ring(Aim, A.Radius, G, M ? 3.6f : 2);
			for (int32 i = 0; i < (M ? 9 : 5); ++i)
			{
				FTimerHandle H; TWeakObjectPtr<AMobaUnit> Me = this; const FVector Q = Aim; const float R = A.Radius;
				GetWorldTimerManager().SetTimer(H, [Me, Q, R, P, G] { if (Me.IsValid() && Me->Game()) { AMobaGame* GM = Me->Game(); GM->Sfx(TEXT("Rain"), Q, .6f);
					for (int32 k = 0; k < 9; ++k) { const FVector2D O = FMath::RandPointInCircle(R); if (AMobaFx* X = GM->Effect(4, Q + FVector(O.X - 120, O.Y, 700 + FMath::FRand() * 260), TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("M_Shot"), FLinearColor(.5f, .45f, .25f), FVector(.75f, .035f, .035f), 1.1f, FRotator(-80, 0, 0))) { X->Dir = FVector(.17f, 0, -1).GetSafeNormal(); X->Speed = 2300; } }
					Me->Area(Q, R, 26 * P, 0, .8f); Me->Game()->Ring(Q, R, G, .45f, true); } }, .25f + i * .4f, false);
			}
			break;
		case 2: Empowered = M ? 3 : 1; break;
		case 3: W->Sfx(TEXT("PowerShot"), L, .8f); W->Shake(L, .2f); W->Bolt(this, L + F * 60 + FVector(0, 0, 120), F, A.Range, A.Radius, 95 * P, G); if (M && Hit != 1) W->Bolt(this, L + F * 60 + FVector(0, 0, 120), Side(F, Hit ? 7 : -7), A.Range, A.Radius, 95 * P, G); break;
	}
}
void AMobaUnit::StartAttack(AMobaUnit* U)
{
	const FUnitDef& D = Def(Kind); const float Speed = 1;
	AttackCD = D.Interval / Speed;
	if (IsBuilding()) { LandAttack(U); return; }
	Anim(TEXT("Attack"), false, 1); const float L = Anims.FindRef("Attack") ? Anims["Attack"]->GetPlayLength() : .8f;
	bAction = true; ActSlot = -1; ActHits = 0; ActT = 0; ActLen = L; ActTarget = U; ActRate = FMath::Max(1.f, L / (D.Interval * .95f)); DashT = 0;
	Anim(TEXT("Attack"), false, ActRate);
	if (Kind == EKind::Captain) { Game()->Sfx(TEXT("Swing"), GetActorLocation(), .7f); Game()->Tell(EFx::Swing, this); }
}
void AMobaUnit::LandAttack(AMobaUnit* U)
{
	if (!U || (!U->Alive() && HasAuthority())) return;
	Game()->Tell(EFx::Land, this, U, Empowered);
	const FUnitDef& D = Def(Kind); float Dm = Damage(); const bool bHot = Empowered > 0; if (bHot) { Dm *= 1.4f + .15f * Rank(2); --Empowered; }
	const FVector HitP = U->GetActorLocation() + FVector(0, 0, FMath::Min(140.f, Def(U->Kind).Height * .6f)) - GetActorForwardVector() * 25; const float Vol = IsHero() ? .9f : .3f;
	if (Kind == EKind::Tower) Game()->Sfx(TEXT("TowerShot"), GetActorLocation(), .6f); else if (Kind == EKind::Mage) Game()->Sfx(TEXT("MagicShot"), GetActorLocation(), .3f); else if (D.bRanged) Game()->Sfx(TEXT("Bow"), GetActorLocation(), IsHero() ? .8f : .3f);
	else { Game()->Sfx(Kind == EKind::Captain ? (U->IsBuilding() || U->Kind == EKind::Shield ? TEXT("HitMetal") : TEXT("HitFlesh")) : TEXT("HitBlade"), HitP, Vol); Game()->Burst(HitP, FLinearColor(1, .8f, .45f), IsHero() ? 9 : 3, IsHero() ? 330 : 190, IsHero() ? 9 : 6, .3f); if (Kind == EKind::Captain) { Game()->Slash(this, 175, FLinearColor(1, .9f, .7f), .38f, -420); if (this == Game()->Me()) Game()->Shake(HitP, .1f); } }
	if (Kind == EKind::Tower) Game()->Shot(this, GetActorLocation() + FVector(0, 0, 540), U, Dm * (U->IsCreep() ? 1.35f : 1) / (1 + FMath::Max(0.f, Game()->Clock / 60 - 14) * .1f), TeamGlow(Team), 1100);
	else if (D.bRanged) Game()->Shot(this, GetActorLocation() + GetActorForwardVector() * 50 + FVector(0, 0, D.Height * .6f), U, Dm, Kind == EKind::Mage ? TeamGlow(Team) : bHot ? FLinearColor(1, .6f, .1f) : FLinearColor(.85f, .75f, .5f), Kind == EKind::Mage ? 950 : 1500);
	else U->TakeHit(Dm, this);
}
void AMobaUnit::Stun(float T) { if (IsBuilding()) return; StunT = FMath::Max(StunT, T); EndAction(); DashT = 0; Game()->Sfx(TEXT("Stun"), GetActorLocation(), .5f); Game()->Tell(EFx::Stun, this); if (IsHero()) Anim(TEXT("Stun"), true); else Anim(TEXT("Idle"), true); }
void AMobaUnit::TakeHit(float X, AMobaUnit* F)
{
	if (!HasAuthority() || !Alive() || !Vulnerable()) return;
	if (GuardT > 0) X *= .5f;
	if (IsHero()) X *= 100.f / (100 + Level * 3 + Items[1] * 10);
	if (IsBuilding() && F && F->Kind == EKind::Hunter) X *= .85f;
	if (IsBuilding()) X *= 1 + FMath::Max(0.f, Game()->Clock / 60 - 14) * .3f + FMath::Square(FMath::Max(0.f, Game()->Clock / 60 - 26)) * .4f;   // walls crumble after minute 14, so a match always ends
	HP -= X; FlashT = .12f; PunchT = .16f; if (IsHero() && X > 40) if (AMobaPlayer* PC = Game()->PcOf(this)) PC->C_Note(5, GetActorLocation(), int32(X)); LastAttacker = F; LastHitT = GetWorld()->GetTimeSeconds();
	if (F && F->HasTrophy() && F->Alive()) F->HP = FMath::Min(F->MaxHP, F->HP + X * .12f);
	if (F && F->Team != Team && F->IsHero()) for (const AMobaUnit* V : {(const AMobaUnit*)F, (const AMobaUnit*)this}) if (V->IsHero()) if (AMobaPlayer* PC = Game()->PcOf(V)) PC->C_Note(2, GetActorLocation() + FVector(FMath::FRandRange(-30.f, 30.f), 0, Def(Kind).Height), FMath::RoundToInt(X));
	if (F && F->IsHero() && IsHero())
		for (AMobaUnit* U : Game()->Units) if (U && U->Alive() && U->Team == Team && !U->IsHero() && FVector::Dist2D(U->GetActorLocation(), GetActorLocation()) < 700) { U->Provoker = F; U->ProvokeT = 2.5f; }
	if (IsBuilding()) Game()->Alarm(this);
	if (IsHero() && HP > 0 && X > MaxHP * .07f && GetWorld()->GetTimeSeconds() - LastCry > 2.5) { LastCry = GetWorld()->GetTimeSeconds(); Game()->Sfx(TEXT("Hurt"), GetActorLocation(), .55f); }
	if (HP <= 0) Die(F);
}
void AMobaUnit::Die(AMobaUnit* K)
{
	HP = 0; EndAction(); Order = EOrder::None; Target = nullptr; DeadT = 0; StunT = SlowT = GuardT = FuryT = 0; DashT = 0; Empowered = 0;
	if (!IsBuilding()) Anim(TEXT("Death"), false);
	Game()->OnDeath(this, K); if (!IsBuilding()) Game()->Tell(EFx::Death, this);   // guests notice fallen buildings by themselves
}
void AMobaUnit::AddXP(float X)
{
	XP += X;
	while (Level < MaxLevel && XP >= NeedXP(Level))
	{
		XP -= NeedXP(Level); ++Level; ++Points; const float H = Def(Kind).HPLvl; MaxHP += H; MaxMana += 28;
		if (Alive()) { HP += H; Mana += 28; } Grown(Level - 1);
	}
}
void AMobaUnit::Respawn() { HP = MaxHP; Mana = MaxMana; SetActorLocation(Home()); SetActorRotation(FRotator(0, Team == ETeam::Blue ? 0 : 180, 0)); SetActorHiddenInGame(false); Dest = Home(); Anim(TEXT("Idle"), true); }

// ---------------------------------------------------------------- movement
float AMobaUnit::Turn(const FVector& D, float Dt, float Rate)
{
	if (D.SizeSquared2D() < 1e-4f) return 0;
	if (Rate <= 0) Rate = IsHero() ? 560 : 420;
	const float Yaw = GetActorRotation().Yaw, Left = FMath::FindDeltaAngleDegrees(Yaw, FVector(D.X, D.Y, 0).Rotation().Yaw), S = FMath::Clamp(Left, -Rate * Dt, Rate * Dt);
	SetActorRotation(FRotator(0, Yaw + S, 0)); return Left - S;
}
void AMobaUnit::Step(const FVector& To, float Dt)
{
	const FVector L = GetActorLocation(); const FVector2D From(L), Goal(To); RouteT -= Dt;
	// plan again when the goal has moved; straight line if nothing is in the way
	if (FVector2D::DistSquared(RouteTo, Goal) > 60 * 60 && RouteT <= 0) { RouteTo = Goal; RouteT = IsHero() ? .12f : .35f; Route.Reset(); if (!FMobaMap::Clear(From, Goal)) FMobaMap::Path(From, FMobaMap::Snap(Goal), Route); if (!Route.Num()) Route.Add(Goal); }
	while (Route.Num() > 1 && FVector2D::DistSquared(From, Route[0]) < 45 * 45) Route.RemoveAt(0);
	const FVector2D Way = Route.Num() > 1 ? Route[0] : Goal; FVector D(Way - From, 0); const float S = MoveSpeed() * Dt, Len = D.Size();
	if (Len < 1) return;
	D /= Len;
	for (const AMobaUnit* U : Game()->Units)
		if (U && U != this && U->Alive() && U->IsBuilding())
		{
			const FVector B = (U->GetActorLocation() - L) * FVector(1, 1, 0); const float R = Def(U->Kind).Radius + Def(Kind).Radius + 12, Along = FVector::DotProduct(B, D);
			if (Along > 0 && Along < FMath::Min(Len, R + 160) && (B - D * Along).Size() < R) { const float Sd = FVector::CrossProduct(D, B).Z > 0 ? -1 : 1; D = (D * FMath::Clamp((B.Size() - R) / 160, 0.f, 1.f) + FVector(-B.Y, B.X, 0).GetSafeNormal() * Sd).GetSafeNormal(); }
		}
	// slide along trees instead of stopping
	FVector2D N = From + FVector2D(D) * FMath::Min(S, Len);
	if (!FMobaMap::Walk(N) && FMobaMap::Walk(From)) for (float A : {25.f, -25.f, 50.f, -50.f, 75.f, -75.f, 100.f, -100.f}) { const FVector T = D.RotateAngleAxis(A, FVector::UpVector); if (FMobaMap::Walk(From + FVector2D(T) * FMath::Max(S, 14.f))) { N = From + FVector2D(T) * S; D = T; break; } }
	SetActorLocation(FMobaMap::Ground(N));
	// always faces the way it runs; the legs sidestep only for the instant of a sharp turn
	const float A = Turn(D, Dt, IsHero() ? 900 : 0), V = MoveSpeed() / 100; Moving = TEXT("Run"); float Clip = Def(Kind).AnimSpeed;
	if (IsHero() && FMath::Abs(A) > 60) { Moving = A > 0 ? TEXT("RunRight") : TEXT("RunLeft"); Clip = 2.1f; }
	Anim(Moving, true, V / Clip);
	Steps(Dt);
}
void AMobaUnit::Separate()
{
	FVector L = GetActorLocation();
	for (const AMobaUnit* U : Game()->Units)
	{
		if (!U || U == this || !U->Alive()) continue;
		const float R = (Def(Kind).Radius + Def(U->Kind).Radius) * (U->IsBuilding() ? 1 : .85f); FVector D = (L - U->GetActorLocation()) * FVector(1, 1, 0); const float Len = D.Size();
		if (Len >= R) continue;
		if (Len < 1) D = FVector(0, GetUniqueID() > U->GetUniqueID() ? 1 : -1, 0); else D /= Len;
		L += D * (R - Len) * (U->IsBuilding() ? 1.f : IsHero() ? .15f : .35f);
	}
	FVector2D N(L); if (!FMobaMap::Walk(N)) N = FMobaMap::Walk(Spot()) ? Spot() : FMobaMap::Snap(N);   // nobody gets pushed into the forest
	SetActorLocation(FMobaMap::Ground(N));
}

// ---------------------------------------------------------------- creeps and towers
void AMobaUnit::ThinkCreep()
{
	if (Kind == EKind::Banner) for (AMobaUnit* U : Game()->Units) if (U && U->Alive() && U->Team == Team && U->IsCreep() && FVector::Dist2D(U->GetActorLocation(), GetActorLocation()) < 500) U->AuraT = .6f;
	AMobaUnit* Best = nullptr; float BestS = 1e9f; AMobaUnit* Goal = nullptr;
	for (AMobaUnit* U : Game()->Units)
	{
		if (!U || !U->Alive() || U->Team == Team || U->IsMonster()) continue;
		const float G = Gap(U); if (G > 560 && !U->IsBuilding()) continue; if (!U->Vulnerable() || !Game()->Sees(Team, U)) continue;
		if (U->Kind == EKind::Throne) Goal = U;
		if (G > 560) continue;
		float S = G + (U->IsHero() ? 220 : U->IsBuilding() ? 120 : 0) - (U->Kind == EKind::Shield ? 180 : 0) - (Target == U ? 90 : 0);
		if (ProvokeT > 0 && Provoker == U) S -= 500;
		if (S < BestS) { BestS = S; Best = U; }
	}
	if (Best) { Target = Best; Order = EOrder::Attack; return; }
	Target = nullptr; Order = EOrder::Move; const float Len = FMobaMap::LaneLen(Lane), S = FMobaMap::Along(Lane, Spot()), Next = S + Side() * 420;
	if ((Next < 300 || Next > Len - 300) || (Goal && FVector::Dist2D(Goal->GetActorLocation(), GetActorLocation()) < 1500)) { Dest = FMobaMap::Ground(FMobaMap::Base(-Side())); return; }
	const FVector2D P = FMobaMap::LaneAt(Lane, Next), D = (FMobaMap::LaneAt(Lane, Next + 60) - FMobaMap::LaneAt(Lane, Next - 60)).GetSafeNormal(); Dest = FMobaMap::Ground(FMobaMap::Snap(P + FVector2D(-D.Y, D.X) * LaneOff));
}
/** forest dwellers sleep at home, defend it, and do not chase far */
void AMobaUnit::ThinkMonster()
{
	const float Far = FVector2D::Distance(Spot(), Den), Leash = Kind == EKind::Boss ? 700 : 850; AMobaUnit* T = nullptr; float Best = 1e9f;
	if (Far < Leash)
	{
		const bool bAngry = GetWorld()->GetTimeSeconds() - LastHitT < 5;
		for (AMobaUnit* U : Game()->Heroes) if (U && U->Alive()) { const float G = Gap(U); if (G < (bAngry || Target == U ? 700 : 170) && G < Best) { Best = G; T = U; } }
		if (!T && bAngry && LastAttacker.IsValid() && LastAttacker->Alive() && !LastAttacker->IsBuilding() && Gap(LastAttacker.Get()) < 700) T = LastAttacker.Get();
	}
	if (T) { Target = T; Order = EOrder::Attack; return; }
	Target = nullptr; if (Far > 200) { Order = EOrder::Move; Dest = FMobaMap::Ground(Den); } else if (Order == EOrder::Attack) Order = EOrder::None;
	else if (Order == EOrder::None && Kind != EKind::Boss && FMath::FRand() < .05f) { const FVector2D To = Den + FMath::RandPointInCircle(130); if (FMobaMap::Walk(To)) { Order = EOrder::Move; Dest = FMobaMap::Ground(To); } }   // roams its camp
	if (GetWorld()->GetTimeSeconds() - LastHitT > 6 || Far > Leash) HP = FMath::Min(MaxHP, HP + MaxHP * .04f);
}
void AMobaUnit::ThinkTower()
{
	const float R = Def(Kind).Range; AMobaUnit* T = Target.Get();
	if (T && (!T->Alive() || Gap(T) > R)) T = nullptr;
	AMobaUnit* P = Provoker.Get(); if (ProvokeT > 0 && P && P->Alive() && Gap(P) <= R) T = P;
	if (!T) { float B = 1e9f; for (AMobaUnit* U : Game()->Units) if (U && U->Alive() && U->Team != Team && !U->IsBuilding() && !U->IsMonster() && Gap(U) <= R) { const float S = Gap(U) + (U->IsHero() ? 2000 : 0); if (S < B) { B = S; T = U; } } }
	Target = T;
}

void AMobaUnit::Tick(float Dt)
{
	Super::Tick(Dt); AMobaGame* G = Game(); if (!G) return; const bool bHost = HasAuthority();
	if (bHost) { const FVector L = GetActorLocation(); Pose.X = int16(L.X); Pose.Y = int16(L.Y); Pose.Yaw = uint16(int32(FRotator::ClampAxis(GetActorRotation().Yaw) / 360 * 65536) & 65535); Flags = (StunT > 0) | (SlowT > 0) << 1 | (GuardT > 0) << 2 | (FuryT > 0) << 3; }
	{ FlashT -= Dt; const float F = FlashT > 0 ? .13f : GuardT > 0 ? .04f : 0; if (F != LastFlash) for (UMaterialInstanceDynamic* M : Mats) if (M) M->SetScalarParameterValue("Flash", F); LastFlash = F; }
	{ const float P = FMath::Sin(FMath::Clamp(PunchT / .16f, 0.f, 1.f) * PI) * (IsBuilding() ? .012f : .07f); (IsBuilding() ? (USceneComponent*)Shell : (USceneComponent*)Body)->SetRelativeScale3D(FVector(1 + P, 1 + P, 1 - P)); }
	{ const float H = HP / MaxHP; Ghost = H > Ghost ? H : FMath::FInterpConstantTo(Ghost, H, Dt, FMath::Max(.25f, (Ghost - H) * 2.2f)); }
	if (!Alive())
	{
		DeadT += Dt; const float Hold = IsBuilding() ? 0 : 2.6f;
		if (DeadT > Hold && !IsHero()) { AddActorWorldOffset(FVector(0, 0, -Dt * (IsBuilding() ? 260 : 45))); if (bHost && DeadT > Hold + (IsBuilding() ? 3 : 1.5f)) Destroy(); }
		if (!IsBuilding() && ((IsHero() && DeadT > Hold) || !G->Sees(G->MyTeam(), this))) SetActorHiddenInGame(true);
		return;
	}
	DeadT = 0; if (!bHost) { PunchT = FMath::Max(0.f, PunchT - Dt); Guest(Dt); }
	else for (float* T : {&PunchT, &StunT, &SlowT, &GuardT, &FuryT, &AuraT, &AttackCD, &ProvokeT, &Cool[0], &Cool[1], &Cool[2], &Cool[3]}) *T = FMath::Max(0.f, *T - Dt);
	if (bHost && G->Phase != EPhase::Play) { if (!IsBuilding()) Anim(TEXT("Idle"), true); return; }
	if (!IsBuilding()) SetActorHiddenInGame(!G->Sees(G->MyTeam(), this));
	if (bHost && IsHero())
	{
		const bool bHome = FVector::Dist2D(GetActorLocation(), Home()) < 650; HP = FMath::Min(MaxHP, HP + Dt * (bHome ? MaxHP * .14f : 1.2f + Level * .3f)); Mana = FMath::Min(MaxMana, Mana + Dt * (bHome ? MaxMana * .14f : 1.8f + Level * .25f));
		if (bBot) ThinkBot(Dt);
	}
	else if (bHost && (ThinkT -= Dt) <= 0) { ThinkT = .25f; if (Kind == EKind::Tower) ThinkTower(); else if (IsCreep()) ThinkCreep(); else if (IsMonster()) ThinkMonster(); }
	if (IsBuilding())
	{
		// a tower between the camera and a hero turns see-through
		bool bHide = false; const FVector L = GetActorLocation(); for (const AMobaUnit* H : G->Heroes) if (H && H->Alive()) { const FVector D = H->GetActorLocation() - L; bHide |= FMath::Abs(D.X) < 210 && D.Y < -30 && D.Y > -Def(Kind).Height * .75f; }
		See = FMath::FInterpTo(See, bHide ? .3f : 1.01f, Dt, 9); for (UMaterialInstanceDynamic* M : Mats) if (M) M->SetScalarParameterValue("Fade", See);
	}
	if (IsBuilding()) { if (AMobaUnit* T = bHost ? Target.Get() : nullptr; T && T->Alive() && AttackCD <= 0 && Kind == EKind::Tower) StartAttack(T); return; }
	if (StunT > 0) { if ((StarT -= Dt) <= 0) { StarT = .22f; const float A = GetWorld()->GetTimeSeconds() * 5; G->Burst(GetActorLocation() + FVector(FMath::Cos(A) * 45, FMath::Sin(A) * 45, Def(Kind).Height + 12), FLinearColor(1, .85f, .2f), 2, 40, 11, .5f, .8f); } if (bHost) Separate(); return; }
	if (!bHost) return;

	if (bAction)
	{
		ActT += Dt * ActRate;
		if (ActSlot < 0)
		{
			AMobaUnit* T = ActTarget.Get(); if (T) Turn(T->GetActorLocation() - GetActorLocation(), Dt, 900);
			if (ActHits == 0 && ActT >= Def(Kind).HitTime) { ActHits = 1; LandAttack(T); }
			if (ActHits && IsHero() && Order == EOrder::Move) EndAction();
		}
		else
		{
			const FAbilityDef& A = Ability(Kind, ActSlot); Turn(CastDir, Dt, 1300);
			if (DashT > 0) { const FVector2D N = Spot() + FVector2D(Dash) * FMath::Min(Dt, DashT); DashT -= Dt; if (FMobaMap::Walk(N)) SetActorLocation(FMobaMap::Ground(N)); else DashT = 0; }
			while (bAction && ActHits < A.Hits.Num() && ActT >= A.Hits[ActHits]) Execute(ActSlot, ActHits++);
			if (A.bMobile && Order == EOrder::Move && FVector::Dist2D(Dest, GetActorLocation()) > 10) { const FVector2D N = Spot() + (FVector2D(Dest) - Spot()).GetSafeNormal() * MoveSpeed() * Dt; if (FMobaMap::Walk(N)) SetActorLocation(FMobaMap::Ground(N)); }
		}
		if (ActT >= ActLen) EndAction();
		Separate(); if (bAction) return;
	}
	AMobaUnit* T = Target.Get();
	if (Order == EOrder::Attack && (!T || !T->Alive() || (T->Team == Team && !CanDeny(T)) || !G->Sees(Team, T))) { Order = EOrder::None; Target = nullptr; }
	if (Order == EOrder::Attack)
	{
		if (Gap(T) <= Def(Kind).Range) 
		{
			const float Left = Turn(T->GetActorLocation() - GetActorLocation(), Dt);
			if (IsHero() && FMath::Abs(Left) > 30) { Moving = Left > 0 ? TEXT("TurnRight") : TEXT("TurnLeft"); Anim(Moving, true, 1.5f); }   // face the enemy first, then strike
			else if (AttackCD <= 0) StartAttack(T); else Anim(TEXT("Idle"), true);
		}
		else Step(T->GetActorLocation(), Dt);
	}
	else if (Order == EOrder::Move)
	{
		if (FVector::Dist2D(Dest, GetActorLocation()) < 12) Order = EOrder::None; else Step(Dest, Dt);
		// no headway for a while (a crowd or a wall in the way): plan anew, then give up
		if ((StuckT += Dt) > .5f) { StuckT = 0; if (FVector2D::Distance(Spot(), LastSpot) < MoveSpeed() * .08f) { RouteTo = FVector2D(1e9, 1e9); if (++StuckN >= 3 && IsHero()) { Order = EOrder::None; StuckN = 0; } } else StuckN = 0; LastSpot = Spot(); }
	}
	else Anim(TEXT("Idle"), true);
	Separate();
}
