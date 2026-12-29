#include "MobaUnit.h"
#include "MobaGame.h"
#include "MobaAnim.h"
#include "MobaPlayer.h"
#include "MobaThing.h"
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
		{TEXT("Ironward"),    TEXT("Captain"),      800, 95, 58, 4.4f, 1.25f, 95, 370, 48, 220, 0, 180, 12 / 30.f, 2.58f, false},
		{TEXT("Briarshot"),    TEXT("Hunter"),       500, 55, 39, 3.1f, 1.30f, 460, 355, 42, 200, 0, 180, 15 / 30.f, 3.09f, true},
		{TEXT("Tempestra"),   TEXT("Gromnitsa"),    520, 55, 46, 3.0f, 1.45f, 500, 345, 42, 206, 0, 180, 13 / 30.f, 3.17f, true},
		{TEXT("Houndmaster"),     TEXT("Lovchiy"),      680, 78, 52, 4.0f, 1.30f, 110, 365, 44, 208, 0, 180, 10 / 30.f, 3.5f, false},
		{TEXT("Apothecary"),     TEXT("Lekar"),        600, 66, 42, 3.0f, 1.40f, 400, 350, 46, 192, 0, 180, 13 / 30.f, 2.5f, true},
		{TEXT("Razorhand"),     TEXT("Rubaka"),       800, 92, 59, 4.8f, 1.12f, 110, 370, 42, 210, 0, 180, 10 / 30.f, 3.5f, false},
		{TEXT("Mirewitch"),       TEXT("Top"),          540, 58, 45, 3.2f, 1.40f, 470, 345, 46, 212, 0, 180, 13 / 30.f, 2.5f, true},
		{TEXT("Boulderhide"),      TEXT("Valun"),        940, 108, 60, 4.2f, 1.35f, 105, 360, 60, 235, 0, 180, 15 / 30.f, 1.82f, false},
		{TEXT("Duskowl"),    TEXT("Nochnitsa"),    580, 64, 47, 3.5f, 1.35f, 430, 360, 42, 208, 0, 180, 10 / 30.f, 3.5f, true},
		{TEXT("Rootmother"),   TEXT("Travnitsa"),    560, 62, 40, 3.0f, 1.40f, 420, 350, 46, 180, 0, 180, 13 / 30.f, 2.5f, true},
		{TEXT("Мечник"),     TEXT("Creep_Sword"),  420, 0, 17, 0, 1.10f, 40, 310, 34, 117, 24, 37, 11 / 30.f, 2.0f, false},
		{TEXT("Маг"),        TEXT("Creep_Mage"),   260, 0, 24, 0, 1.40f, 420, 310, 32, 117, 32, 41, 12 / 30.f, 2.0f, true},
		{TEXT("Щитовик"),    TEXT("Creep_Shield"), 780, 0, 14, 0, 1.20f, 40, 310, 38, 117, 55, 60, 9 / 30.f, 2.0f, false},
		{TEXT("Лучник"),     TEXT("Creep_Archer"), 300, 0, 32, 0, 1.40f, 480, 310, 32, 117, 52, 60, 13 / 30.f, 2.0f, true},
		{TEXT("Знаменосец"), TEXT("Creep_Banner"), 460, 0, 14, 0, 1.30f, 60, 310, 34, 117, 80, 80, 11 / 30.f, 2.0f, false},
		{TEXT("Древень"),    TEXT("Sprout"),       360, 0, 22, 0, 1.20f, 40, 300, 38, 135, 34, 48, 11 / 30.f, 2.2f, false},
		{TEXT("Голем"),      TEXT("Golem"),       1050, 0, 46, 0, 1.70f, 60, 270, 62, 235, 95, 130, 20 / 30.f, 1.4f, false},
		{TEXT("Каменный страж"), TEXT("Boss"),    3800, 0, 95, 0, 1.90f, 90, 300, 115, 430, 150, 500, 20 / 30.f, 2.4f, false},
		{TEXT("Караван"),    TEXT("SM_Cart"),     1100, 0, 0, 0, 1.00f, 0, 390, 70, 190, 150, 60, 0, 1, false},
		{TEXT("Башня"),      TEXT("SM_Tower"),    7200, 0, 130, 0, 1.10f, 560, 0, 185, 600, 0, 120, 0, 1, true},
		{TEXT("Трон"),       TEXT("SM_Throne"),   11000, 0, 0, 0, 1.00f, 0, 0, 300, 450, 0, 0, 0, 1, false},
		{TEXT("Казарма"),    TEXT("SM_Barrack"),  4200, 0, 0, 0, 1.00f, 0, 0, 150, 330, 0, 80, 0, 1, false},
		{TEXT("Фонтан"),     TEXT("SM_Fountain"), 9999, 0, 150, 0, .5f, 750, 0, 190, 380, 0, 0, 0, 1, true}};
	return D[int32(K)];
}
const FAbilityDef& Ability(EKind Hero, int32 S)
{
	static const FAbilityDef A[HeroNum][4] = {
		{{TEXT("Железный приговор"), TEXT("Рывок вперёд, урон и оглушение"), TEXT("Ability1_ShieldBash"), TEXT("ударная волна бьёт вдвое дальше"), 9, 70, 260, 195, {10 / 30.f}, false},
		 {TEXT("Гнев горы"), TEXT("Прыжок с молотом: урон по площади и замедление"), TEXT("Ability2_HammerSlam"), TEXT("через мгновение земля содрогается ещё раз"), 13, 90, 520, 295, {19 / 30.f}, false},
		 {TEXT("Боевой клич"), TEXT("Меньше урона по тебе, больше урона у крипов рядом"), TEXT("Ability3_WarCry"), TEXT("клич лечит тебя и союзников рядом"), 18, 60, 0, 650, {13 / 30.f}, false},
		 {TEXT("Вихрь"), TEXT("Вращение с молотом, можно двигаться"), TEXT("Ultimate_Whirlwind"), TEXT("вихрь затягивает врагов к тебе"), 60, 140, 0, 335, {.43f, .68f, .93f, 1.18f}, true}},
		{{TEXT("Игла терновника"), TEXT("Стрела пробивает всех на линии"), TEXT("Ability1_PowerShot"), TEXT("летят сразу три стрелы веером"), 9, 75, 1250, 80, {1.0f}, false},
		 {TEXT("Дождь стрел"), TEXT("Стрелы накрывают область и замедляют"), TEXT("Ability2_ArrowRain"), TEXT("дождь идёт почти вдвое дольше"), 14, 90, 900, 305, {.8f}, false},
		 {TEXT("Шаг в листву"), TEXT("Рывок; следующая атака сильнее на 60%"), TEXT("Ability3_DodgeRoll"), TEXT("усиливает три атаки вместо одной"), 11, 45, 430, 0, {.05f}, false},
		 {TEXT("Три последних слова"), TEXT("Три пробивающие стрелы подряд"), TEXT("Ultimate_TripleShot"), TEXT("пять стрел вместо трёх"), 60, 140, 1400, 90, {16 / 30.f, 26 / 30.f, 36 / 30.f}, false}},
		{{TEXT("Искра"), TEXT("Снаряд бьёт первого врага на пути"), TEXT("Ability1_Spark"), TEXT("перескакивает ещё на двух врагов рядом"), 8, 80, 950, 60, {10 / 30.f}, false},
		 {TEXT("Столб молнии"), TEXT("Через мгновение бьёт в точку: урон и оглушение"), TEXT("Ability2_Pillar"), TEXT("рядом бьёт второй столб"), 14, 100, 800, 240, {16 / 30.f}, false},
		 {TEXT("Разряд"), TEXT("Мгновенный скачок"), TEXT("Ability3_Blink"), TEXT("на старом месте взрыв"), 13, 55, 450, 0, {5 / 30.f}, false},
		 {TEXT("Гроза"), TEXT("5 секунд туча идёт за тобой и бьёт врагов рядом"), TEXT("Ultimate_Storm"), TEXT("удары замедляют"), 80, 180, 0, 600, {16 / 30.f}, true}},
		{{TEXT("Аркан"), TEXT("Верёвка притягивает первого врага на пути"), TEXT("Ability1"), TEXT("попадание возвращает половину перезарядки"), 16, 100, 900, 55, {10 / 30.f}, false},
		 {TEXT("Капкан"), TEXT("Тайная ловушка на минуту, до трёх сразу. Держит на месте"), TEXT("Ability2"), TEXT("ловит всех рядом"), 12, 60, 500, 95, {16 / 30.f}, false},
		 {TEXT("Тайная тропа"), TEXT("Ты и союзники рядом бежите быстрее"), TEXT("Ability3"), TEXT("снимает замедления"), 20, 70, 0, 700, {5 / 30.f}, true},
		 {TEXT("Большая охота"), TEXT("Метка: враг виден сквозь туман и получает больше урона"), TEXT("Ultimate"), TEXT("убийство цели сразу возвращает Аркан"), 90, 140, 1200, 0, {16 / 30.f}, false}},
		{{TEXT("Тёплые руки"), TEXT("Лечит союзника у курсора или тебя"), TEXT("Ability1"), TEXT("лечит и второго раненого рядом"), 10, 80, 700, 0, {10 / 30.f}, false},
		 {TEXT("Едкая склянка"), TEXT("Область: урон, замедление, враги бьют слабее"), TEXT("Ability2"), TEXT("держится 5 секунд"), 14, 85, 800, 280, {10 / 30.f}, false},
		 {TEXT("Нашатырь"), TEXT("Снимает с союзника оглушение, корни и немоту, ускоряет"), TEXT("Ability3"), TEXT("ненадолго защищает от нового контроля"), 18, 60, 700, 0, {5 / 30.f}, true},
		 {TEXT("Не сегодня"), TEXT("Союзник несколько секунд не может умереть"), TEXT("Ultimate"), TEXT("в конце лечит на 30% здоровья"), 120, 160, 800, 0, {16 / 30.f}, false}},
		{{TEXT("Выпад"), TEXT("Рывок, урон всем на пути"), TEXT("Ability1"), TEXT("убийство героя сразу возвращает выпад"), 10, 50, 380, 90, {4 / 30.f}, false},
		 {TEXT("Рваные раны"), TEXT("Следующие три атаки вызывают кровотечение"), TEXT("Ability2"), TEXT("половина кровотечения лечит"), 12, 60, 0, 0, {7 / 30.f}, true},
		 {TEXT("Парирование"), TEXT("Обычные атаки по тебе не попадают"), TEXT("Ability3"), TEXT("потом бежишь быстрее"), 18, 60, 0, 0, {4 / 30.f}, true},
		 {TEXT("Кровавая пляска"), TEXT("Атакуешь на 60% быстрее и лечишься от урона"), TEXT("Ultimate"), TEXT("убийство героя продлевает на 3 секунды"), 80, 150, 0, 230, {10 / 30.f}, true}},
		{{TEXT("Чёрная топь"), TEXT("Лужа ранит всех, кто в ней стоит"), TEXT("Ability1"), TEXT("в конце взрывается"), 8, 80, 750, 220, {16 / 30.f}, false},
		 {TEXT("Проклятие"), TEXT("Враг получает больше урона и замедлен"), TEXT("Ability2"), TEXT("после смерти цели переходит на соседа"), 14, 85, 650, 0, {10 / 30.f}, false},
		 {TEXT("Туманный шаг"), TEXT("Невидимость и скорость, атака прерывает"), TEXT("Ability3"), TEXT("следующий навык сильнее на 30%"), 18, 70, 0, 0, {5 / 30.f}, true},
		 {TEXT("Трясина"), TEXT("Большое болото: урон и замедление, а кто задержался, застревает"), TEXT("Ultimate"), TEXT("затягивает к середине"), 85, 180, 900, 450, {16 / 30.f}, false}},
		{{TEXT("Осколок скалы"), TEXT("Бросает камень: урон и замедление"), TEXT("Ability1"), TEXT("раскалывается и бьёт всех за целью"), 10, 75, 800, 110, {14 / 30.f}, false},
		 {TEXT("Каменная кожа"), TEXT("Получаешь на 40% меньше урона"), TEXT("Ability2"), TEXT("в конце разлетаются осколки"), 18, 60, 0, 300, {8 / 30.f}, true},
		 {TEXT("Хватка великана"), TEXT("Хватает врага вплотную и бросает в сторону курсора"), TEXT("Ability3"), TEXT("оглушает тех, в кого попал"), 16, 90, 0, 170, {9 / 30.f, 20 / 30.f}, false},
		 {TEXT("Землетрясение"), TEXT("Три волны вокруг, последняя оглушает"), TEXT("Ultimate"), TEXT("радиус больше на треть"), 90, 160, 0, 450, {16 / 30.f, 28 / 30.f, 43 / 30.f}, false}},
		{{TEXT("Пике"), TEXT("Взлетает и падает в точку: урон и замедление"), TEXT("Ability1"), TEXT("приземление оглушает"), 13, 80, 600, 220, {17 / 30.f}, false},
		 {TEXT("Совиный крик"), TEXT("Вокруг тебя урон и немота на 2 секунды"), TEXT("Ability2"), TEXT("радиус больше на треть"), 15, 90, 0, 350, {5 / 30.f}, false},
		 {TEXT("Ночной глаз"), TEXT("Сова 8 секунд показывает местность, дозоры и капканы"), TEXT("Ability3"), TEXT("две совы сразу"), 25, 50, 1800, 900, {10 / 30.f}, false},
		 {TEXT("Полночь"), TEXT("Враги видят вдвое ближе, твоя команда бежит быстрее"), TEXT("Ultimate"), TEXT("первый удар каждого союзника сильнее"), 110, 150, 0, 900, {16 / 30.f}, false}},
		{{TEXT("Цепкие корни"), TEXT("Корни бегут по земле и держат первого врага"), TEXT("Ability1"), TEXT("держит всех на линии"), 14, 90, 800, 60, {16 / 30.f}, false},
		 {TEXT("Кора"), TEXT("Щит на союзнике у курсора или на тебе"), TEXT("Ability2"), TEXT("лопаясь, замедляет врагов рядом"), 14, 80, 700, 0, {10 / 30.f}, false},
		 {TEXT("Целебный цветок"), TEXT("Раненый союзник наступит и вылечится. До трёх сразу"), TEXT("Ability3"), TEXT("лечит всех рядом"), 12, 60, 600, 95, {16 / 30.f}, false},
		 {TEXT("Сердце рощи"), TEXT("6 секунд союзники рядом быстро лечатся"), TEXT("Ultimate"), TEXT("и получают меньше урона"), 95, 170, 0, 500, {16 / 30.f}, false}}};
	return A[int32(Hero)][S];
}
static const FLinearColor TeamGlow(ETeam T) { return T == ETeam::Blue ? FLinearColor(.1f, .8f, 1) : FLinearColor(1, .25f, .08f); }

AMobaUnit::AMobaUnit()
{
	PrimaryActorTick.bCanEverTick = true; bReplicates = true; bAlwaysRelevant = true; SetReplicateMovement(false); SetNetUpdateFrequency(15); SetMinNetUpdateFrequency(4);
	Root = CreateDefaultSubobject<USceneComponent>("Root"); RootComponent = Root;
	Body = CreateDefaultSubobject<USkeletalMeshComponent>("Body"); Body->SetupAttachment(Root);
	Shell = CreateDefaultSubobject<UStaticMeshComponent>("Shell"); Shell->SetupAttachment(Root);
	for (UPrimitiveComponent* C : {(UPrimitiveComponent*)Body, (UPrimitiveComponent*)Shell}) { C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetRelativeRotation(FRotator(0, -90, 0)); C->bForceMipStreaming = true; }   // full textures at once: no sharpening before the eyes
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered; Body->bEnableUpdateRateOptimizations = true;   // nobody off screen or in the fog is animated
}
void AMobaUnit::AlwaysMove() { Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; }
AMobaGame* AMobaUnit::Game() const { return AMobaGame::Of(this); }

void AMobaUnit::SetupLook()
{
	const FString N = Def(Kind).Asset; UMeshComponent* C = Body; Mats.Reset(); const bool bProp = Kind == EKind::Barrack || Kind == EKind::Fountain || Kind == EKind::Caravan;
	(Solid() ? (void)Body->SetSkeletalMesh(nullptr) : (void)Shell->SetStaticMesh(nullptr));   // the level places a unit first and names its kind later
	if (Solid()) { Shell->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/%s/%s.%s"), bProp ? TEXT("Fx") : TEXT("Static"), *N, *N))); C = Shell; }
	else Body->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/%s/SK_%s.SK_%s"), *N, *N, *N)));
	const bool bLeafy = Kind == EKind::Hunter || Kind >= EKind::Top && Kind <= EKind::Travnitsa;   // forest heroes turn autumn on the red side
	C->EmptyOverrideMaterials();   // a guest builds the unit before its kind arrives: drop the look of the default kind
	for (int32 i = 0; i < C->GetNumMaterials(); ++i)
		if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(i))
		{
			M->SetScalarParameterValue("TeamAmt", Team == ETeam::Red && !bLeafy && Kind != EKind::Fountain ? 1 : 0); M->SetScalarParameterValue("TeamLeaf", Team == ETeam::Red && bLeafy ? 1 : 0); Mats.Add(M);
		}
}
bool AMobaUnit::Wears() const { if (Kind == EKind::Barrack || Kind == EKind::Fountain || Kind == EKind::Caravan) return Mats.Num() > 0; FString N = Def(Kind).Asset; N.RemoveFromStart(TEXT("SM_")); for (const auto& M : Mats) if (!M || !M->Parent || !M->Parent->GetName().StartsWith(TEXT("MI_") + N)) return false; return Mats.Num() > 0; }
void AMobaUnit::OnConstruction(const FTransform& X) { Super::OnConstruction(X); SetupLook(); }
void AMobaUnit::BeginPlay()
{
	Super::BeginPlay(); SetupLook();
	const FUnitDef& D = Def(Kind); if (IsHero()) NetPriority = 3; if (HasAuthority()) HP = MaxHP = D.HP * (IsCreep() && Game() ? Game()->Might[int32(Team)] : Kind == EKind::Tower ? (Tier == 0 ? .75f : Tier == 1 ? .95f : Tier == 2 ? 1.2f : 1.3f) : 1); Den = LastSpot = Spot(); ThinkT = FMath::FRand() * .3f; Dest = GetActorLocation();
	if (IsHero() && HasAuthority()) Mana = MaxMana = 260;
	if (AMobaGame* G = Game()) G->Units.Add(this);
	if (!HasAuthority() && !IsBuilding()) { SetActorLocation(FMobaMap::Ground(FVector2D(Pose.X, Pose.Y))); if (!Alive()) DeadT = 9; }
	if (Kind == EKind::Barrack || Kind == EKind::Fountain) Shell->SetRelativeRotation(FRotator::ZeroRotator);   // sculpted props look along X
	if (!Solid()) { Body->SetAnimationMode(EAnimationMode::AnimationBlueprint); Body->SetAnimInstanceClass(UMobaAnim::StaticClass()); Anim(TEXT("Idle"), true); }
}
void AMobaUnit::EndPlay(const EEndPlayReason::Type R) { if (AMobaGame* G = Game()) { G->Units.Remove(this); if (Cell >= 0) G->Grid[Cell].Remove(this); } Super::EndPlay(R); }

static const TCHAR* Clips[] = {TEXT("Idle"), TEXT("Run"), TEXT("RunLeft"), TEXT("RunRight"), TEXT("TurnLeft"), TEXT("TurnRight"), TEXT("Stun"), TEXT("Attack"), TEXT("Death"), TEXT("Ability1_ShieldBash"), TEXT("Ability2_HammerSlam"), TEXT("Ability3_WarCry"), TEXT("Ultimate_Whirlwind"), TEXT("Ability1_PowerShot"), TEXT("Ability2_ArrowRain"), TEXT("Ability3_DodgeRoll"), TEXT("Ultimate_TripleShot"), TEXT("Ability1_Spark"), TEXT("Ability2_Pillar"), TEXT("Ability3_Blink"), TEXT("Ultimate_Storm"), TEXT("Ability1"), TEXT("Ability2"), TEXT("Ability3"), TEXT("Ultimate")};
/** states guests need to know, one bit each */
static float AMobaUnit::* const FlagList[] = {&AMobaUnit::StunT, &AMobaUnit::SlowT, &AMobaUnit::GuardT, &AMobaUnit::FuryT, &AMobaUnit::RootT, &AMobaUnit::SilenceT, &AMobaUnit::HideT, &AMobaUnit::HasteT, &AMobaUnit::MarkT, &AMobaUnit::SeerT, &AMobaUnit::VulnT, &AMobaUnit::DeathlessT, &AMobaUnit::EvadeT, &AMobaUnit::RageT, &AMobaUnit::ChannelT, &AMobaUnit::WeakT, &AMobaUnit::StasisT, &AMobaUnit::WillT, &AMobaUnit::SpikeT};
void AMobaUnit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AMobaUnit, Kind, COND_InitialOnly); DOREPLIFETIME_CONDITION(AMobaUnit, Team, COND_InitialOnly); DOREPLIFETIME_CONDITION(AMobaUnit, Lane, COND_InitialOnly); DOREPLIFETIME_CONDITION(AMobaUnit, Tier, COND_InitialOnly);
	DOREPLIFETIME(AMobaUnit, Crate); DOREPLIFETIME(AMobaUnit, CrateNum); DOREPLIFETIME(AMobaUnit, CrateOn); DOREPLIFETIME(AMobaUnit, CrateUse); DOREPLIFETIME(AMobaUnit, TpCool); DOREPLIFETIME(AMobaUnit, BuyT); DOREPLIFETIME(AMobaUnit, Vet); DOREPLIFETIME(AMobaUnit, Dealt); DOREPLIFETIME(AMobaUnit, Healed); DOREPLIFETIME(AMobaUnit, Razed); DOREPLIFETIME(AMobaUnit, TeleTo);
	DOREPLIFETIME(AMobaUnit, HP); DOREPLIFETIME(AMobaUnit, MaxHP); DOREPLIFETIME(AMobaUnit, Mana); DOREPLIFETIME(AMobaUnit, MaxMana); DOREPLIFETIME(AMobaUnit, Gold); DOREPLIFETIME(AMobaUnit, XP); DOREPLIFETIME(AMobaUnit, Level); DOREPLIFETIME(AMobaUnit, Kills); DOREPLIFETIME(AMobaUnit, Deaths); DOREPLIFETIME(AMobaUnit, LastHits); DOREPLIFETIME(AMobaUnit, Denies);
	DOREPLIFETIME(AMobaUnit, Ranks); DOREPLIFETIME(AMobaUnit, Points); DOREPLIFETIME(AMobaUnit, Bag); DOREPLIFETIME(AMobaUnit, Num); DOREPLIFETIME(AMobaUnit, BagCool); DOREPLIFETIME(AMobaUnit, Part); DOREPLIFETIME(AMobaUnit, Shield); DOREPLIFETIME(AMobaUnit, Cool); DOREPLIFETIME(AMobaUnit, RespawnT); DOREPLIFETIME(AMobaUnit, Who); DOREPLIFETIME(AMobaUnit, Flags); DOREPLIFETIME(AMobaUnit, Pose); DOREPLIFETIME(AMobaUnit, bBot);
}
void AMobaUnit::OnRep_HP(float Old) { if (HP < Old - .5f) { FlashT = .12f; PunchT = .16f; LastHitT = GetWorld()->GetTimeSeconds(); } if (HP > 0 && Old <= 0) { DeadT = 0; Ghost = 1; Past.Reset(); } if (HP <= 0 && Old > 0 && IsBuilding()) if (AMobaGame* G = Game()) G->ShowDeath(this); }
void AMobaUnit::OnRep_Level(int32 Old) { if (Level > Old && IsHero() && HasActorBegunPlay()) Grown(Old); }
void AMobaUnit::OnRep_Pose(const FPose& Old)
{
	Past.Add({GetWorld()->GetTimeSeconds(), FVector2D(Pose.X, Pose.Y), Pose.Yaw * 360.f / 65536}); if (Past.Num() > 8) Past.RemoveAt(0);
	if (!HasActorBegunPlay() || Solid()) return; const uint8 C = FMath::Min<uint8>(Pose.Clip, UE_ARRAY_COUNT(Clips) - 1); if (C != Old.Clip || Pose.Seq != Old.Seq || Pose.Rate != Old.Rate) Anim(Clips[C], C < 7, Pose.Rate / 32.f);
}
/** a guest's copy: glides between received positions a moment in the past, so it moves evenly whatever the connection does */
void AMobaUnit::Guest(float Dt)
{
	if (IsBuilding()) return;
	for (int32 i = 0; i < UE_ARRAY_COUNT(FlagList); ++i) this->*FlagList[i] = Flags & 1 << i ? .3f : 0;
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
		case EFx::Start: { static const TCHAR* Start[2][4] = {{TEXT("Swing"), TEXT("SwingHeavy"), nullptr, nullptr}, {nullptr, nullptr, TEXT("Hunter_2"), nullptr}}; if (Kind <= EKind::Hunter) if (const TCHAR* N = Start[int32(Kind)][E.P & 3]) Game()->Sfx(N, GetActorLocation()); break; }
		case EFx::Death: Game()->ShowDeath(this); break;
		case EFx::Zap: Game()->Zap(GetActorLocation()); break;
		case EFx::Snap: Game()->Sfx(TEXT("Lovchiy_1b"), GetActorLocation()); break;
		case EFx::Bloom: Game()->Sfx(TEXT("Travnitsa_2b"), GetActorLocation()); break;
		case EFx::Item: ShowItem(E.P, E.V); break;
		case EFx::Miss: Game()->Float(GetActorLocation() + FVector(0, 0, 210), TEXT("мимо"), FLinearColor(.7f, .75f, .8f), 17); break;
		case EFx::Crit: Game()->Float(GetActorLocation() + FVector(0, 0, 220), FString::Printf(TEXT("%d!"), E.P * 10), FLinearColor(1, .22f, .08f), 30); break;
		case EFx::Heal: Game()->Burst(GetActorLocation() + FVector(0, 0, 90), FLinearColor(.2f, 1, .3f), 9, 170, 10, .8f, 1.6f); break;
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
	if (Solid()) return;
	if (HasAuthority()) for (uint8 i = 0; i < UE_ARRAY_COUNT(Clips); ++i) if (!FCString::Strcmp(Clips[i], Name)) { if (i != Pose.Clip || !bLoop) ++Pose.Seq; Pose.Clip = i; Pose.Rate = uint8(FMath::Clamp(Rate * 32, 1.f, 255.f)); break; }
	const FString A = Def(Kind).Asset; TObjectPtr<UAnimSequence>& S = Anims.FindOrAdd(Name);
	if (!S) { const FString F = FString::Printf(TEXT("A_%s_%s"), *A, Name); S = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Models/%s/%s.%s"), *A, *F, *F)); }
	if (UMobaAnim* Inst = ::Cast<UMobaAnim>(Body->GetAnimInstance())) Inst->Play(S, bLoop, Rate);
}
float AMobaUnit::Gap(const AMobaUnit* U) const { return FVector::Dist2D(GetActorLocation(), U->GetActorLocation()) - Def(Kind).Radius - Def(U->Kind).Radius; }
float AMobaUnit::Damage() const { const FUnitDef& D = Def(Kind); return (D.Dmg + D.DmgLvl * (Level - 1) + St.Dmg + Ranks[4] * 12) * (WeakT > 0 ? .75f : 1) * (FuryT > 0 ? 1.35f : 1) * (HasTrophy() ? 1.25f : 1) * (AuraT > 0 ? 1.3f : 1) * Vet * (Kind == EKind::Tower ? (Tier == 0 ? .85f : Tier == 1 ? 1 : Tier == 2 ? 1.15f : 1.3f) : 1) * (IsCreep() && Game() ? Game()->Might[int32(Team)] : 1); }
float AMobaUnit::CoolTime(int32 S) const { return Ability(Kind, S).Cooldown * (1 - .08f * FMath::Max(0, Rank(S) - 1)) * (1 - St.Quick); }
bool AMobaUnit::HasTrophy() const { const AMobaGame* G = IsHero() ? Game() : nullptr; return G && G->TrophyOwner == this; }
FVector AMobaUnit::Home() const { return FMobaMap::Ground(FMobaMap::Home(Side())); }
float AMobaUnit::MoveSpeed() const { return (Def(Kind).Speed + St.Speed) * (SlowT > 0 ? .55f : 1) * (HasteT > 0 ? 1 + HasteK : 1); }
float AMobaUnit::WaveCost(int32 S) const { const AMobaGame* G = Game(); return (S == 0 ? 220 : S == 1 ? 260 : 320) + (G ? G->WaveExtra[int32(Team)][S] * 240 : 0); }
/** the order of a siege: towers of a lane from the far one, then the barracks of that lane, then the pair of towers by the throne, then the throne */
bool AMobaUnit::Vulnerable() const
{
	if (!IsBuilding()) return StasisT <= 0;
	const AMobaGame* G = Game(); if (!G) return true;
	if (Kind == EKind::Fountain || G->FortT[int32(Team)] > 0) return false;
	bool Gate[3] = {}, bGuard = false; int32 Bars[3] = {};
	for (const AMobaUnit* U : G->Units)
	{
		if (!U || U == this || !U->IsBuilding() || !U->Alive() || U->Team != Team) continue;
		if (U->Kind == EKind::Tower) { if (U->Lane < 0) bGuard = true; else { if (U->Tier == 2) Gate[U->Lane] = true; if (Kind == EKind::Tower && U->Lane == Lane && U->Tier < Tier) return false; } }
		else if (U->Kind == EKind::Barrack) ++Bars[FMath::Clamp(U->Lane, 0, 2)];
	}
	if (Kind == EKind::Tower && Lane >= 0) return true;
	if (Kind == EKind::Barrack) return !Gate[FMath::Clamp(Lane, 0, 2)];
	if (Kind == EKind::Throne) return !bGuard;
	for (int32 k = 0; k < 3; ++k) if (!Gate[k] && !Bars[k]) return true; return false;
}
bool AMobaUnit::Exposed() const
{
	if (!Vulnerable()) return false; if (!IsBuilding()) return true;
	bool bNear = false; Game()->Around(GetActorLocation(), 1000, [&](AMobaUnit* U) { bNear |= U->IsCreep() && U->Team != Team; }); return bNear;
}

// ---------------------------------------------------------------- commands
void AMobaUnit::OrderSweep(const FVector& P) { OrderMove(P); if (Alive()) { bSweep = true; SweepTo = Dest; } }
/** a free journey home or to any own building, once in 90 seconds */
bool AMobaUnit::Teleport(const FVector& P)
{
	if (!HasAuthority() || !IsHero() || !Alive() || TpCool > 0 || StunT > 0 || StasisT > 0 || RootT > 0 || SilenceT > 0) return false;
	FVector To = Home(); float Best = FVector::Dist2D(P, To); for (AMobaUnit* U : Game()->Units) if (U && U->Alive() && U->Team == Team && (U->Kind == EKind::Tower || U->Kind == EKind::Barrack)) if (const float Q = FVector::Dist2D(P, U->GetActorLocation()); Q < Best) { Best = Q; FVector D = ((P - U->GetActorLocation()) * FVector(1, 1, 0)).GetSafeNormal(); if (D.IsNearlyZero()) D = (Home() - U->GetActorLocation()).GetSafeNormal2D(); To = U->GetActorLocation() + D * (Def(U->Kind).Radius + 130); }
	EndAction(); OrderStop(); TeleTo = FMobaMap::Ground(FMobaMap::Snap(FVector2D(To))); ChannelT = 3; bTele = true; TpCool = 90; HideT = 0; return true;
}
bool AMobaUnit::Buyout() { if (!HasAuthority() || !IsHero() || Alive() || BuyT > 0 || Gold < BuyoutCost()) return false; Gold -= BuyoutCost(); BuyT = 420; RespawnT = 0; Respawn(); Game()->Say(FString::Printf(TEXT("%s выкупается и возвращается в бой"), Def(Kind).Title)); return true; }
void AMobaUnit::OrderMove(const FVector& P)
{
	if (!Alive()) return; bSweep = false;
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
	Order = EOrder::Attack; Target = U; bSweep = false;
}
void AMobaUnit::OrderStop() { bSweep = false; Order = EOrder::None; Target = nullptr; if (bAction && ActSlot < 0) EndAction(); }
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
	if (!IsHero() || !Alive() || StunT > 0 || SilenceT > 0 || StasisT > 0) return false;
	const FAbilityDef& A = Ability(Kind, S);
	if (!Rank(S) || Cool[S] > 0 || Mana < A.Mana || (bAction && ActSlot >= 0)) return false;
	if (RootT > 0 && ((Kind == EKind::Captain && S < 2) || (Kind == EKind::Hunter && S == 2) || (Kind == EKind::Gromnitsa && S == 2) || (Kind == EKind::Rubaka && S == 0) || (Kind == EKind::Nochnitsa && S == 0))) return false;   // no leaping out of roots
	Mana -= A.Mana; Cool[S] = CoolTime(S); HideT = 0; ChannelT = 0;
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
	if (Kind == EKind::Rubaka && S == 0) SetDash(GetActorLocation() + D.GetSafeNormal() * A.Range, .24f);
	if (Kind == EKind::Nochnitsa && S == 0) SetDash(Aim, A.Hits[0]);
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
			if (SlowTime > 0) U->Slow(SlowTime); U->TakeHit(Dmg, this);
		}
}
void AMobaUnit::Execute(int32 S, int32 Hit)
{
	const FAbilityDef& A = Ability(Kind, S); const FVector L = GetActorLocation(), F = CastDir; const FLinearColor C(1, .42f, .05f), G(.28f, .95f, .1f); AMobaGame* W = Game();
	static const float Power[] = {1, 1, 1.4f, 1.85f, 2.35f}; const float P = Power[FMath::Clamp(Rank(S) + (S == 3 ? 1 : 0), 0, 4)] * (1 + Level * .015f) * (1 + St.Amp) * Boost; const bool M = Master(S); if (HasAuthority() && Hit == A.Hits.Num() - 1 && !(Kind == EKind::Top && S == 2)) Boost = 1;
	auto Side = [](const FVector& D, float Deg) { return D.RotateAngleAxis(Deg, FVector::UpVector); };
	W->Tell(EFx::Exec, this, nullptr, uint8(S << 4 | Hit), Aim, CastDir);
	if (this == W->Me()) W->Snap(FString::Printf(TEXT("%s_%d"), Def(Kind).Asset, S), Kind == EKind::Hunter && S == 1 ? .6f : .1f);
	if (Kind == EKind::Captain) switch (S)
	{
		case 0: W->Sfx(TEXT("Captain_0"), L); W->Shake(L, .35f); W->Burst(L + F * 110 + FVector(0, 0, 90), C, 18, 420, 11, .45f); W->Push(TEXT("Shield"), L + F * 70 + FVector(0, 0, 30), F, M ? 420.f : 190.f, 1.5f, M ? .7f : .5f); Area(L + F * 110, A.Radius, 85 * P, 1.2f); W->Ring(L + F * 110, A.Radius, C);
			if (M) { Area(L + F * 380, A.Radius, 60 * P, .8f); W->Ring(L + F * 380, A.Radius, C, .55f, true); W->Burst(L + F * 380, FLinearColor(.4f, .26f, .14f), 22, 480, 15, .6f); } break;
		case 1: W->Sfx(TEXT("Captain_1"), L); W->Shake(L, .75f); W->Burst(L + F * 90, FLinearColor(.4f, .26f, .14f), 34, 560, 20, .8f, 1.2f); W->Effect(3, L + F * 90 + FVector(0, 0, 4), TEXT("/Engine/BasicShapes/Plane.Plane"), TEXT("M_Crack"), C, FVector(A.Radius / 46, A.Radius / 46, 1), 1.9f, FRotator(0, FMath::FRand() * 360, 0)); W->Crown(TEXT("Spikes"), L + F * 60, A.Radius * .75f, 9, .95f, 1.5f); Area(L + F * 60, A.Radius, 105 * P, 0, 2); W->Ring(L + F * 60, A.Radius, C, .6f, true);
			if (M) { FTimerHandle H; TWeakObjectPtr<AMobaUnit> Me = this; const FVector Q = L + F * 60; const float R = A.Radius * 1.2f; GetWorldTimerManager().SetTimer(H, [Me, Q, R, P, C] { if (!Me.IsValid() || !Me->Game()) return; AMobaGame* G2 = Me->Game(); G2->Sfx(TEXT("Captain_1"), Q, .7f); G2->Shake(Q, .5f); G2->Ring(Q, R, C, .6f, true); G2->Crown(TEXT("Spikes"), Q, R * .9f, 12, 1.25f, 1.3f); G2->Burst(Q, FLinearColor(.4f, .26f, .14f), 26, 620, 17, .8f, 1.3f); Me->Area(Q, R, 60 * P, 0, 1.5f); }, .7f, false); } break;
		case 2: GuardT = 5; GuardK = .5f; W->Sfx(TEXT("Captain_2"), L); W->Shake(L, .25f); W->Model(TEXT("Banner"), 7, FMobaMap::Ground(FVector2D(L - F * 90)), 1.5f, 4.f + Rank(S), FRotator(0, F.Rotation().Yaw, 0)); W->Orbit(this, TEXT("Shield"), 4, 110, 45, .75f, 4.f + Rank(S), 100); W->Ring(L, A.Radius, C, .7f); for (AMobaUnit* U : W->Units) if (U && U->Alive() && U->Team == Team && !U->IsBuilding() && FVector::Dist2D(L, U->GetActorLocation()) < A.Radius) { U->FuryT = 4 + Rank(S); if (M) { if (HasAuthority()) U->HP = FMath::Min(U->MaxHP, U->HP + U->MaxHP * .16f); W->Burst(U->GetActorLocation() + FVector(0, 0, 90), FLinearColor(.2f, 1, .3f), 6, 160, 9, .7f, 1.5f); } } GuardT = 4 + Rank(S); break;
		case 3: W->Sfx(TEXT("Captain_3"), L); W->Shake(L, .2f); W->Slash(this, A.Radius, C, .8f, 1500, .3f); W->Orbit(this, TEXT("Hammer"), 3, A.Radius * .55f, 85, 1.25f, .34f, 1500, nullptr, FLinearColor::White, -90); W->Burst(L, FLinearColor(.4f, .26f, .14f), 10, 420, 11, .45f, .4f); Area(L, A.Radius, 62 * P); W->Ring(L, A.Radius, C, .3f);
			if (M && HasAuthority()) for (AMobaUnit* U : W->Units) if (U && U->Alive() && U->Team != Team && !U->IsBuilding() && U->Kind != EKind::Boss && FVector::Dist2D(L, U->GetActorLocation()) < A.Radius * 1.6f) { const FVector2D N = U->Spot() + (Spot() - U->Spot()).GetClampedToMaxSize(95); if (FMobaMap::Walk(N)) U->SetActorLocation(FMobaMap::Ground(N)); } break;
	}
	else if (Kind != EKind::Hunter) Skill(S, Hit, P, M);
	else switch (S)
	{
		case 0: W->Sfx(TEXT("Hunter_0"), L); W->Shake(L, .3f); W->Burst(L + F * 90 + FVector(0, 0, 120), G, 14, 330, 9, .35f); W->Bolt(this, L + F * 60 + FVector(0, 0, 120), F, A.Range, A.Radius, 95 * P, G); if (M) for (float D : {-11.f, 11.f}) W->Bolt(this, L + F * 60 + FVector(0, 0, 120), Side(F, D), A.Range, A.Radius, 70 * P, G); break;
		case 1:
			W->Sfx(TEXT("Bow"), L); W->Ring(Aim, A.Radius, G, M ? 3.6f : 2);
			for (int32 i = 0; i < (M ? 9 : 5); ++i)
			{
				FTimerHandle H; TWeakObjectPtr<AMobaUnit> Me = this; const FVector Q = Aim; const float R = A.Radius;
				GetWorldTimerManager().SetTimer(H, [Me, Q, R, P, G] { if (Me.IsValid() && Me->Game()) { AMobaGame* GM = Me->Game(); GM->Sfx(TEXT("Hunter_1"), Q, .8f, .15f);
					for (int32 k = 0; k < 9; ++k) { const FVector2D O = FMath::RandPointInCircle(R); if (AMobaFx* X = GM->Model(TEXT("Arrow"), 4, Q + FVector(O.X - 120, O.Y, 700 + FMath::FRand() * 260), 1.3f, 1.4f, FRotator(-80, 0, 0))) { X->Dir = FVector(.17f, 0, -1).GetSafeNormal(); X->Speed = 2300; } }
					Me->Area(Q, R, 24 * P, 0, .8f); Me->Game()->Ring(Q, R, G, .45f, true); } }, .25f + i * .4f, false);
			}
			break;
		case 2: Empowered = M ? 3 : 1; W->Burst(L + FVector(0, 0, 60), FLinearColor(.35f, .95f, .25f), 20, 300, 13, .8f); break;
		case 3: W->Sfx(TEXT("Hunter_3"), L); W->Shake(L, .2f); W->Bolt(this, L + F * 60 + FVector(0, 0, 120), F, A.Range, A.Radius, 95 * P, G); if (M && Hit != 1) W->Bolt(this, L + F * 60 + FVector(0, 0, 120), Side(F, Hit ? 7 : -7), A.Range, A.Radius, 95 * P, G); break;
	}
}
void AMobaUnit::StartAttack(AMobaUnit* U)
{
	const FUnitDef& D = Def(Kind); const float Speed = (1 + St.Haste + (RageT > 0 ? .6f : 0)) * (ChillT > 0 ? .75f : 1); HideT = 0; ChannelT = 0;
	AttackCD = D.Interval / Speed;
	if (IsBuilding()) { LandAttack(U); return; }
	Anim(TEXT("Attack"), false, 1); const float L = Anims.FindRef("Attack") ? Anims["Attack"]->GetPlayLength() : .8f;
	bAction = true; ActSlot = -1; ActHits = 0; ActT = 0; ActLen = L; ActTarget = U; ActRate = FMath::Max(1.f, L / (D.Interval / Speed * .95f)); DashT = 0;
	Anim(TEXT("Attack"), false, ActRate);
	if (Kind == EKind::Captain) { Game()->Sfx(TEXT("Swing"), GetActorLocation(), .7f); Game()->Tell(EFx::Swing, this); }
}
void AMobaUnit::LandAttack(AMobaUnit* U)
{
	if (!U || (!U->Alive() && HasAuthority())) return;
	Game()->Tell(EFx::Land, this, U, Empowered);
	const FUnitDef& D = Def(Kind); float Dm = Damage(); const bool bHot = Empowered > 0; if (bHot) { Dm *= 1.4f + .15f * Rank(2); --Empowered; } if (bNightHit && HasAuthority()) { Dm += 40; bNightHit = false; }
	const bool bMagic = Kind == EKind::Mage || Kind == EKind::Gromnitsa || Kind == EKind::Lekar || Kind == EKind::Top || Kind == EKind::Travnitsa;
	const FVector HitP = U->GetActorLocation() + FVector(0, 0, FMath::Min(140.f, Def(U->Kind).Height * .6f)) - GetActorForwardVector() * 25; const float Vol = IsHero() ? .9f : .3f;
	if (Kind == EKind::Tower) Game()->Sfx(TEXT("TowerShot"), GetActorLocation(), .6f); else if (bMagic) Game()->Sfx(TEXT("MagicShot"), GetActorLocation(), IsHero() ? .6f : .3f); else if (D.bRanged) Game()->Sfx(TEXT("Bow"), GetActorLocation(), IsHero() ? .8f : .3f);
	else { Game()->Sfx(Kind == EKind::Captain ? (U->IsBuilding() || U->Kind == EKind::Shield ? TEXT("HitMetal") : TEXT("HitFlesh")) : TEXT("HitBlade"), HitP, Vol); Game()->Burst(HitP, FLinearColor(1, .8f, .45f), IsHero() ? 9 : 3, IsHero() ? 330 : 190, IsHero() ? 9 : 6, .3f); if (Kind == EKind::Captain) { Game()->Slash(this, 175, FLinearColor(1, .9f, .7f), .38f, -420); if (this == Game()->Me()) Game()->Shake(HitP, .1f); } }
	if (Kind == EKind::Tower) Game()->Shot(this, GetActorLocation() + FVector(0, 0, 540), U, Dm * (U->IsCreep() ? 1.35f : 1) / (1 + FMath::Max(0.f, Game()->Clock / 60 - 24) * .1f), TeamGlow(Team), 1100);
	else if (D.bRanged) Game()->Shot(this, GetActorLocation() + GetActorForwardVector() * 50 + FVector(0, 0, D.Height * .6f), U, Dm, Kind == EKind::Mage ? TeamGlow(Team) : Kind == EKind::Gromnitsa ? FLinearColor(.3f, .65f, 1) : Kind == EKind::Lekar ? FLinearColor(1, .75f, .25f) : Kind == EKind::Top ? FLinearColor(.4f, .8f, .15f) : Kind == EKind::Travnitsa ? FLinearColor(1, .5f, .75f) : bHot ? FLinearColor(1, .6f, .1f) : FLinearColor(.85f, .75f, .5f), bMagic ? 950 : 1500);
	else U->TakeHit(Dm, this, true);
}
void AMobaUnit::Stun(float T) { if (!Free()) return; ChannelT = 0; StunT = FMath::Max(StunT, T); EndAction(); DashT = 0; Game()->Sfx(TEXT("Stun"), GetActorLocation(), .5f); Game()->Tell(EFx::Stun, this); if (IsHero()) Anim(TEXT("Stun"), true); else Anim(TEXT("Idle"), true); }
void AMobaUnit::TakeHit(float X, AMobaUnit* F, bool bAttack)
{
	if (!HasAuthority() || !Alive() || !Vulnerable()) return;
	if (IsBuilding() && F && F->IsHero() && !Exposed()) return;   // no creeps, no siege
	if (WillT > 0 && !bAttack && F && F->IsHero()) return;
	if (bAttack && F && !F->IsBuilding() && !IsBuilding() && GetActorLocation().Z - F->GetActorLocation().Z > 70 && FMath::FRand() < .25f) { FFxEvent E; E.T = uint8(EFx::Miss); Replay(E); Game()->Tell(EFx::Miss, this); return; }   // uphill one blow in four goes wide
	if (bAttack && EvadeT > 0) { Game()->Burst(GetActorLocation() + FVector(0, 0, 100), FLinearColor(.8f, .9f, 1), 5, 260, 7, .3f); return; }
	if (F && F->IsHero() && F != this && F->Team != Team) F->Strike(this, X, bAttack);
	if (GuardT > 0) X *= GuardK; if (VulnT > 0) X *= 1 + VulnK; if (RustT > 0) X *= 1.12f; if (!bAttack && F && F->IsHero()) X *= 1 - St.Resist;
	if (IsHero()) X *= 100.f / (100 + Level * 3 + St.Armor);
	if (F && F->IsHero() && F->Team != Team) { if (IsHero()) { RegenT = BrewT = 0; HurtT = 3; } HideT = 0; }
	if (bAttack && F && F->IsHero() && !IsBuilding())
	{
		if (const float K = F->St.Steal + (F->RageT > 0 ? .2f : 0); K > 0 && F->Alive()) F->HP = FMath::Min(F->MaxHP, F->HP + X * K);
		if (F->BleedHits > 0 && F->Kind == EKind::Rubaka) { --F->BleedHits; static const float Pw[] = {1, 1, 1.4f, 1.85f, 2.35f}; BleedDps = (BleedT > 0 ? BleedDps : 0) + 30 * Pw[FMath::Clamp(F->Rank(1), 0, 4)] * (1 + F->Level * .015f) / 4; BleedT = 4; Bleeder = F; }
		if (IsHero() || IsCreep()) if (F->Find(Maul) >= 0 && F->BagCool[F->Find(Maul)] <= 0 && FMath::FRand() < .2f) { F->BagCool[F->Find(Maul)] = 4; Stun(.8f); }
	}
	if (Shield > 0) { const float Q = FMath::Min(Shield, X); Shield -= Q; X -= Q; if (Shield <= 0) { ShieldT = 0; if (bBarkBurst) { bBarkBurst = false; Game()->Around(GetActorLocation(), 300, [&](AMobaUnit* U) { if (U->Team != Team) U->Slow(1.5f); }); Game()->Ring(GetActorLocation(), 300, FLinearColor(.4f, .9f, .3f), .5f); } } if (X <= 0) return; }
	if (DeathlessT > 0) X = FMath::Min(X, HP - 1);
	if (IsBuilding() && F && F->Kind == EKind::Hunter) X *= .85f;
	if (IsBuilding()) X *= 1 + FMath::Max(0.f, Game()->Clock / 60 - 24) * .3f + FMath::Square(FMath::Max(0.f, Game()->Clock / 60 - 34)) * .4f;   // walls crumble after minute 24, so a match always ends
	if (F && F->IsHero() && F->Team != Team) { if (IsHero()) F->Dealt += FMath::Min(X, HP); if (IsBuilding()) F->Razed += FMath::Min(X, HP); }
	static bool bSpike = false; if (SpikeT > 0 && !bSpike && F && F != this && F->Alive() && !F->IsBuilding()) { bSpike = true; F->TakeHit(X * .6f, this); bSpike = false; }
	HP -= X; FlashT = .12f; PunchT = .16f; if (IsHero() && X > 40) if (AMobaPlayer* PC = Game()->PcOf(this)) PC->C_Note(5, GetActorLocation(), int32(X)); LastAttacker = F; LastHitT = GetWorld()->GetTimeSeconds(); LastHitGame = Game()->Clock;
	if (F && F->HasTrophy() && F->Alive()) F->HP = FMath::Min(F->MaxHP, F->HP + X * .12f);
	if (F && F->Team != Team && F->IsHero()) for (const AMobaUnit* V : {(const AMobaUnit*)F, (const AMobaUnit*)this}) if (V->IsHero()) if (AMobaPlayer* PC = Game()->PcOf(V)) PC->C_Note(2, GetActorLocation() + FVector(FMath::FRandRange(-30.f, 30.f), 0, Def(Kind).Height), FMath::RoundToInt(X));
	if (F && F->IsHero() && IsHero())
		for (AMobaUnit* U : Game()->Units) if (U && U->Alive() && U->Team == Team && !U->IsHero() && FVector::Dist2D(U->GetActorLocation(), GetActorLocation()) < 700) { U->Provoker = F; U->ProvokeT = 2.5f; }
	if (IsBuilding()) Game()->Alarm(this);
	if (IsHero() && HP > 0 && X > MaxHP * .07f && GetWorld()->GetTimeSeconds() - LastCry > 2.5) { LastCry = GetWorld()->GetTimeSeconds(); Game()->Sfx(TEXT("Hurt"), GetActorLocation(), .55f); }
	if (HP <= 0 && IsHero()) if (const int32 S = Find(Spark2); S >= 0 && BagCool[S] <= 0) { BagCool[S] = Item(Spark2).Cool; HP = MaxHP * .4f; Mana = FMath::Max(Mana, MaxMana * .3f); EndAction(); OrderStop(); StunT = RootT = SilenceT = BleedT = 0; StasisT = 1.2f; ShowItem(Spark2, GetActorLocation()); Game()->Tell(EFx::Item, this, nullptr, Spark2, GetActorLocation()); return; }
	if (HP <= 0) Die(F);
}
/** what the items of an attacking hero add to a blow */
void AMobaUnit::Strike(AMobaUnit* U, float& X, bool bAttack)
{
	if (!U->IsHero() && !U->IsBuilding() && (Find(Axe) >= 0 || Find(Reaper) >= 0 || Find(Greed) >= 0)) X *= 1.35f;
	if (!bAttack || U->IsBuilding()) return; ++Blows;
	if (Find(Crusher) >= 0 && Blows % 4 == 0) { X *= 2; FFxEvent E; E.T = uint8(EFx::Crit); E.P = uint8(FMath::Clamp(X / 10, 1.f, 255.f)); U->Replay(E); Game()->Tell(EFx::Crit, U, nullptr, E.P); }
	if (Find(Needle) >= 0) U->RustT = 4;
	const FVector P = U->GetActorLocation(); const float Q = X;
	if (Find(Reaper) >= 0) Game()->Around(P, 240, [&](AMobaUnit* V) { if (V != U && V->Team != Team && !V->IsBuilding()) V->TakeHit(Q * .4f, this); });
	if (Find(Thunder) >= 0 && Blows % 5 == 0) { int32 N = 0; Game()->Around(P, 480, [&](AMobaUnit* V) { if (V->Team != Team && !V->IsBuilding() && N < 4) { ++N; Game()->Zap(V->GetActorLocation()); Game()->Tell(EFx::Zap, V); V->TakeHit(110, this); } }); }
}
void AMobaUnit::Die(AMobaUnit* K)
{
	HP = 0; EndAction(); Order = EOrder::None; Target = nullptr; DeadT = 0; DashT = 0; Empowered = BleedHits = 0; Shield = 0; Boost = 1; bNightHit = bBarkBurst = false;
	if (IsHero() && MarkT > 0 && Marker.IsValid() && Marker->Master(3)) Marker->Cool[0] = 0;
	if (CurseT > 0 && Curser.IsValid() && Curser->Master(1)) if (AMobaUnit* N = Curser->HeroNear(GetActorLocation(), 500, false); N && N != this) N->Curse(Curser.Get(), 4, VulnK);
	if (IsHero() && K && K->Kind == EKind::Rubaka && K->Team != Team) { if (K->Master(0)) K->Cool[0] = 0; if (K->RageT > 0 && K->Master(3)) K->RageT += 3; }
	for (float* T : {&StunT, &SlowT, &GuardT, &FuryT, &RootT, &SilenceT, &WeakT, &VulnT, &HideT, &HasteT, &ShieldT, &EvadeT, &DeathlessT, &RageT, &MarkT, &RegenT, &BrewT, &ImmuneT, &BleedT, &PullT, &ChannelT, &CurseT, &StasisT, &WillT, &SpikeT, &RustT, &ChillT, &HurtT}) *T = 0; bTele = bSweep = false;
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
	if (Kind == EKind::Caravan) { Turn(D, Dt, 160); return; }
	const float A = Turn(D, Dt, IsHero() ? 900 : 0), V = MoveSpeed() / 100; Moving = TEXT("Run"); float Clip = Def(Kind).AnimSpeed;
	if (IsHero() && FMath::Abs(A) > 60) { Moving = A > 0 ? TEXT("RunRight") : TEXT("RunLeft"); Clip = 2.1f; }
	Anim(Moving, true, V / Clip);
	Steps(Dt);
}
void AMobaUnit::Separate()
{
	FVector L = GetActorLocation();
	Game()->Around(L, 420, [&](AMobaUnit* U)
	{
		if (U == this) return;
		const float R = (Def(Kind).Radius + Def(U->Kind).Radius) * (U->IsBuilding() ? 1 : .85f); FVector D = (L - U->GetActorLocation()) * FVector(1, 1, 0); const float Len = D.Size();
		if (Len >= R) return;
		if (Len < 1) D = FVector(0, GetUniqueID() > U->GetUniqueID() ? 1 : -1, 0); else D /= Len;
		L += D * (R - Len) * (U->IsBuilding() ? 1.f : IsHero() ? .15f : .35f);
	});
	FVector2D N(L); if (!FMobaMap::Walk(N)) N = FMobaMap::Walk(Spot()) ? Spot() : FMobaMap::Snap(N);   // nobody gets pushed into the forest
	SetActorLocation(FMobaMap::Ground(N));
}

// ---------------------------------------------------------------- creeps and towers
void AMobaUnit::ThinkCreep()
{
	if (Kind == EKind::Banner) Game()->Around(GetActorLocation(), 500, [&](AMobaUnit* U) { if (U->Team == Team && U->IsCreep()) U->AuraT = .6f; });
	AMobaUnit* Best = nullptr; float BestS = 1e9f; AMobaUnit* Goal = nullptr;
	Game()->Around(GetActorLocation(), 1000, [&](AMobaUnit* U)
	{
		if (U->Team == Team || U->IsMonster()) return;
		const float G = Gap(U); if ((G > 560 && U->Kind != EKind::Throne) || !U->Vulnerable() || !Game()->Sees(Team, U)) return;
		if (U->Kind == EKind::Throne) Goal = U;
		if (G > 560) return;
		float S = G + (U->IsHero() ? 220 : U->IsBuilding() ? 120 : 0) - (U->Kind == EKind::Shield ? 180 : 0) - (Target == U ? 90 : 0);
		if (ProvokeT > 0 && Provoker == U) S -= 500;
		if (S < BestS) { BestS = S; Best = U; }
	});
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
	AMobaUnit* P = Provoker.Get(); if (ProvokeT > 0 && P && P->Alive() && Gap(P) <= R && Game()->Sees(Team, P)) T = P;
	if (!T) { float B = 1e9f; Game()->Around(GetActorLocation(), R + 300, [&](AMobaUnit* U) { if (U->Team != Team && !U->IsBuilding() && !U->IsMonster() && Gap(U) <= R && Game()->Sees(Team, U)) { const float S = Gap(U) + (U->IsHero() ? 2000 : 0); if (S < B) { B = S; T = U; } } }); }
	Target = T;
	if (Tier == 4 && Game()->Clock - LastHitGame > 8 && HP < MaxHP) HP = FMath::Min(MaxHP, HP + 6);   // the last pair mends itself
}
/** the spring at home: nobody of the other side stands here for long */
void AMobaUnit::ThinkFountain()
{
	AMobaUnit* T = nullptr; float B = 1e9f; Game()->Around(GetActorLocation(), 1000, [&](AMobaUnit* U) { if (U->Team == Team || U->IsBuilding() || U->Team == ETeam::Neutral) return; const float S = Gap(U) + (U->IsHero() ? 0 : 1500); if (S < B) { B = S; T = U; } });
	Target = T;
}
/** the caravan of a team: loads at home, rides along a lane to its own front, hands out the goods, comes back, takes the next lane */
void AMobaUnit::ThinkCaravan()
{
	AMobaGame* G = Game(); const int32 t = int32(Team); const FVector L = GetActorLocation(); const float S = Side();
	for (AMobaUnit* H : G->Heroes) if (H && H->Alive() && H->Team == Team && FVector::Dist2D(H->GetActorLocation(), L) < 950) for (int32 k = 0; k < 4; ++k) if (H->Crate[k] && H->CrateOn[k] && H->Receive(k)) { if (AMobaPlayer* PC = G->PcOf(H)) { PC->C_Say(TEXT("Караван привёз твою покупку")); PC->C_Note(6, L, 0); } }
	if (HP < MaxHP) HP = FMath::Min(MaxHP, HP + MaxHP * .004f);
	const bool bWant = G->CartWant[t] < 3 && G->CartWant[t] != Lane;
	if (CartGo == 0)
	{
		if ((CartT -= .25f) > 0) { Order = EOrder::None; return; }
		int32 Any = 0, Need[3] = {}; for (AMobaUnit* H : G->Heroes) if (H && H->Team == Team) for (int32 k = 0; k < 4; ++k) if (H->Crate[k]) { H->CrateOn[k] = 1; ++Any; int32 Ln = H->Duty; float Best = 1e9f; for (int32 q = 0; q < 3; ++q) { float Off = 0; FMobaMap::Along(q, H->Spot(), &Off); if (Off < Best) { Best = Off; Ln = q; } } ++Need[Ln]; }
		int32 To = (Lane + 1) % 3; for (int32 q = 0; q < 3; ++q) if (Need[q] > Need[To]) To = q; if (G->CartWant[t] < 3) { To = G->CartWant[t]; G->CartWant[t] = 3; }
		Lane = To; CartGo = 1;
	}
	const float Len = FMobaMap::LaneLen(Lane); float Off = 0; const float At = FMobaMap::Along(Lane, Spot(), &Off), Mine = S > 0 ? At : Len - At;
	if (CartGo == 1)
	{
		// as far as the own creeps have pushed, but not past the middle by much; an enemy hero in sight turns it round
		float Front = Len * .18f; bool bFoe = false; for (AMobaUnit* U : G->Units) if (U && U->Alive()) { if (U->Team == Team && U->Lane == Lane && (U->IsCreep() || U->Kind == EKind::Tower)) { const float A = FMobaMap::Along(Lane, U->Spot()); Front = FMath::Max(Front, (S > 0 ? A : Len - A) - 420); } if (U->IsHero() && U->Team != Team && G->Sees(Team, U) && FVector::Dist2D(U->GetActorLocation(), L) < 900) bFoe = true; }
		if (Mine > FMath::Min(Front, Len * .6f) || bFoe || bWant) CartGo = 2;
	}
	const float Next = At + S * (CartGo == 1 ? 420 : -420); Order = EOrder::Move;
	if (CartGo == 2 && (Mine < 900 || FVector::Dist2D(L, Home()) < 1500)) { Dest = FMobaMap::Ground(FMobaMap::Snap(FMobaMap::Home(S) + (FMobaMap::Base(S) - FMobaMap::Home(S)).GetSafeNormal() * 260)); if (FVector::Dist2D(L, Dest) < 60) { CartGo = 0; CartT = 5; } return; }
	Dest = FMobaMap::Ground(FMobaMap::Snap(FMobaMap::LaneAt(Lane, Next)));
}
/** the journey by scroll: the hero rises, a column of light stands here and where he will land */
void AMobaUnit::DrawTele(float Dt)
{
	AMobaGame* G = Game(); const bool bNow = ChannelT > 0 && Alive(); const FVector L = GetActorLocation(), To = TeleTo; const FLinearColor C(.25f, .6f, 1);
	auto Beam = [&](const FVector& P, float W, float Life) { G->Effect(5, P + FVector(0, 0, 420), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("M_Soft"), C, FVector(W, W, 8.4f), Life); };
	if (bNow && !bWasTele) { G->Sfx(TEXT("Tele"), L); G->Sfx(TEXT("Tele"), To, .7f); TeleDraw = 0; G->Orbit(this, TEXT("Rune"), 4, 120, 60, .3f, 3, 170); }
	if (!bNow && bWasTele && Alive() && FVector::Dist2D(L, To) < 200) { G->Sfx(TEXT("TeleDone"), To); Beam(To, 2.2f, .7f); G->Ring(To, 330, C, .8f, true); G->Burst(To + FVector(0, 0, 60), FLinearColor(.5f, .8f, 1), 34, 520, 12, .8f); G->Shake(To, .2f); G->Crown(TEXT("Crystal"), To, 120, 8, .9f, .9f, TEXT("M_Shot"), FLinearColor(.08f, .3f, .8f)); }
	bWasTele = bNow; Rise = FMath::FInterpTo(Rise, bNow ? 1 : 0, Dt, bNow ? 1.6f : 14);
	if (bNow && (TeleDraw -= Dt) <= 0) { TeleDraw = .28f; for (const FVector& P : {L, To}) { G->Ring(P, 150, C, .75f, true); G->Ring(P, 95, FLinearColor(.6f, .85f, 1), .5f); Beam(P, 1.5f, .45f); G->Burst(P + FVector(0, 0, 20), FLinearColor(.45f, .75f, 1), 7, 130, 9, 1, 3.2f); } }
	if (Rise > .01f || Body->GetRelativeLocation().Z > .1f) { const float H = Rise > .01f ? Rise : 0; Body->SetRelativeLocation(FVector(0, 0, 75 * H + 6 * H * FMath::Sin(GetWorld()->GetTimeSeconds() * 5))); Body->SetRelativeRotation(FRotator(0, -90 + (bNow ? 540 * FMath::Square(H) : 0), 0)); }
}

void AMobaUnit::Tick(float Dt)
{
	Super::Tick(Dt); AMobaGame* G = Game(); if (!G) return; const bool bHost = HasAuthority();
	if (bHost) { const FVector L = GetActorLocation(); Pose.X = int16(L.X); Pose.Y = int16(L.Y); Pose.Yaw = uint16(int32(FRotator::ClampAxis(GetActorRotation().Yaw) / 360 * 65536) & 65535); uint32 Fl = 0; for (int32 i = 0; i < UE_ARRAY_COUNT(FlagList); ++i) Fl |= uint32(this->*FlagList[i] > 0) << i; Flags = Fl; }
	{ FlashT -= Dt; const float F = FlashT > 0 ? .13f : GuardT > 0 ? .04f : 0; if (F != LastFlash) for (UMaterialInstanceDynamic* M : Mats) if (M) M->SetScalarParameterValue("Flash", F); LastFlash = F; }
	{ const float P = FMath::Sin(FMath::Clamp(PunchT / .16f, 0.f, 1.f) * PI) * (IsBuilding() ? .012f : .07f), V = Vet > 1.05f ? FMath::Min(1.35f, 1 + (Vet - 1) * .32f) : 1; (Solid() ? (USceneComponent*)Shell : (USceneComponent*)Body)->SetRelativeScale3D(FVector(1 + P, 1 + P, 1 - P) * V); }
	{ const float H = HP / MaxHP; Ghost = H > Ghost ? H : FMath::FInterpConstantTo(Ghost, H, Dt, FMath::Max(.25f, (Ghost - H) * 2.2f)); }
	if (!Alive())
	{
		DeadT += Dt; const float Hold = IsBuilding() ? 0 : 2.6f;
		if (DeadT > Hold && !IsHero()) { AddActorWorldOffset(FVector(0, 0, -Dt * (IsBuilding() ? 260 : 45))); if (bHost && DeadT > Hold + (IsBuilding() ? 3 : 1.5f)) Destroy(); }
		if (!IsBuilding() && ((IsHero() && DeadT > Hold) || !G->Sees(G->MyTeam(), this))) SetActorHiddenInGame(true);
		return;
	}
	DeadT = 0; if (!bHost) { PunchT = FMath::Max(0.f, PunchT - Dt); Guest(Dt); }
	else for (float* T : {&PunchT, &StunT, &SlowT, &GuardT, &FuryT, &AuraT, &AttackCD, &ProvokeT, &Cool[0], &Cool[1], &Cool[2], &Cool[3], &RootT, &SilenceT, &WeakT, &VulnT, &HideT, &HasteT, &ShieldT, &EvadeT, &DeathlessT, &RageT, &MarkT, &SeerT, &ImmuneT, &CurseT, &BagCool[0], &BagCool[1], &BagCool[2], &BagCool[3], &BagCool[4], &BagCool[5], &TpCool, &BuyT, &StasisT, &WillT, &SpikeT, &RustT, &ChillT, &HurtT}) *T = FMath::Max(0.f, *T - Dt);
	if (IsHero()) DrawTele(Dt);
	if (bHost && G->Phase != EPhase::Play) { if (!IsBuilding()) Anim(TEXT("Idle"), true); return; }
	if (!IsBuilding()) SetActorHiddenInGame(!G->Sees(G->MyTeam(), this));
	if (IsHero() && !IsBuilding()) { See = FMath::FInterpTo(See, HideT > 0 ? .4f : 1.01f, Dt, 8); for (UMaterialInstanceDynamic* M : Mats) if (M) M->SetScalarParameterValue("Fade", See); }
	if (bHost)
	{
		if (ShieldT <= 0) Shield = 0;
		if (BleedT > 0) { const float D = FMath::Min(Dt, BleedT); BleedT -= Dt; if (AMobaUnit* F = Bleeder.Get()) { BleedAcc += BleedDps * D; if (BleedAcc > 12 || BleedT <= 0) { const float X = BleedAcc; BleedAcc = 0; if (F->Master(1)) F->Heal(X * .5f, false); G->Burst(GetActorLocation() + FVector(0, 0, 70), FLinearColor(.7f, .03f, .03f), 4, 120, 8, .5f); TakeHit(X, F); if (!Alive()) return; } } }
		if (PullT > 0) { const float D = FMath::Min(Dt, PullT); PullT -= Dt; const FVector2D N = Spot() + FVector2D(PullV) * D; if (FMobaMap::Walk(N)) SetActorLocation(FMobaMap::Ground(N)); else PullT = 0; }
		if (ChannelT > 0) { ChannelT -= Dt; if (ChannelT <= 0) { ChannelT = 0; bTele = false; SetActorLocation(TeleTo); OrderStop(); } else if (Order != EOrder::None) ChannelT = 0; }
		if (bTele && ChannelT <= 0) { bTele = false; TpCool = FMath::Min(TpCool, 30.f); }   // broken off: half a minute, not ninety seconds
	}
	if (bHost && IsHero())
	{
		const bool bHome = FVector::Dist2D(GetActorLocation(), Home()) < 650; HP = FMath::Min(MaxHP, HP + Dt * (bHome ? MaxHP * .14f : 1.2f + Level * .3f) + Dt * (St.Reg + (RegenT > 0 ? 150 / 8.f : 0))); Mana = FMath::Min(MaxMana, Mana + Dt * (bHome ? MaxMana * .14f : 1.8f + Level * .25f) + Dt * (St.ManaReg + (BrewT > 0 ? 100 / 8.f : 0))); RegenT = FMath::Max(0.f, RegenT - Dt); BrewT = FMath::Max(0.f, BrewT - Dt);
		if ((AuraBeat -= Dt) <= 0) { AuraBeat = .5f; if (Find(IceHeart) >= 0) G->Around(GetActorLocation(), 700, [&](AMobaUnit* U) { if (U->Team != Team) U->ChillT = .8f; }); if (AtHome()) for (int32 k = 0; k < 4; ++k) if (Crate[k] && !CrateOn[k]) Receive(k); }
		if (bSweep && !bAction && ChannelT <= 0 && StunT <= 0 && StasisT <= 0 && (SweepT -= Dt) <= 0)
		{
			SweepT = .15f; if (Order != EOrder::Attack || !Target.IsValid() || !Target->Alive())
			{
				AMobaUnit* B = nullptr; float Bs = 1e9f; G->Around(GetActorLocation(), Def(Kind).Range + 420, [&](AMobaUnit* U) { if (U->Team == Team || !G->Sees(Team, U) || !U->Exposed()) return; const float Q = Gap(U) + (U->IsBuilding() ? 300 : 0); if (Q < Bs) { Bs = Q; B = U; } });
				if (B) { Order = EOrder::Attack; Target = B; } else if (FVector::Dist2D(SweepTo, GetActorLocation()) < 30) bSweep = false; else { Order = EOrder::Move; Target = nullptr; Dest = SweepTo; }
			}
		}
		if (bBot) ThinkBot(Dt);
	}
	else if (bHost && (ThinkT -= Dt) <= 0) { ThinkT = .25f; if (Kind == EKind::Tower) ThinkTower(); else if (Kind == EKind::Fountain) ThinkFountain(); else if (Kind == EKind::Caravan) ThinkCaravan(); else if (IsCreep()) ThinkCreep(); else if (IsMonster()) ThinkMonster(); }
	if (IsBuilding())
	{
		// a tower between the camera and a hero turns see-through
		bool bHide = false; const FVector L = GetActorLocation(); for (const AMobaUnit* H : G->Heroes) if (H && H->Alive()) { const FVector D = H->GetActorLocation() - L; bHide |= FMath::Abs(D.X) < 210 && D.Y < -30 && D.Y > -Def(Kind).Height * .75f; }
		See = FMath::FInterpTo(See, bHide ? .3f : 1.01f, Dt, 9); for (UMaterialInstanceDynamic* M : Mats) if (M) M->SetScalarParameterValue("Fade", See);
	}
	if (Kind == EKind::Fountain && FApp::CanEverRender())
	{
		const FVector P = GetActorLocation(); if (!Jewel.IsValid()) { Jewel = G->Model(TEXT("Crystal"), 3, P + FVector(0, 0, 370), 1.5f, 1e9f, FRotator::ZeroRotator, TEXT("M_Shot"), Team == ETeam::Blue ? FLinearColor(.03f, .38f, .36f) : FLinearColor(.5f, .16f, .02f)); if (Jewel.IsValid()) Jewel->Spin = 40; }
		if ((TeleDraw -= Dt) <= 0) { TeleDraw = .3f; const FLinearColor C = Team == ETeam::Blue ? FLinearColor(.15f, .9f, .85f) : FLinearColor(1, .6f, .15f); G->Burst(P + FVector(0, 0, 330), C, 6, 190, 11, 1.1f, 1.5f); G->Ring(P, 650, C, 1.4f); }
	}
	if (IsBuilding()) { if (AMobaUnit* T = bHost ? Target.Get() : nullptr; T && T->Alive() && AttackCD <= 0)
	{
		if (Kind == EKind::Tower) { StartAttack(T); if (Tier == 4) { AMobaUnit* V = nullptr; float B = 1e9f; G->Around(GetActorLocation(), Def(Kind).Range + 200, [&](AMobaUnit* U) { if (U != T && U->Team != Team && !U->IsBuilding() && !U->IsMonster() && Gap(U) <= Def(Kind).Range && Gap(U) < B) { B = Gap(U); V = U; } }); if (V) LandAttack(V); } }
		else if (Kind == EKind::Fountain) { AttackCD = .5f; T->TakeHit(150 + T->MaxHP * .05f, this); G->Zap(T->GetActorLocation()); G->Tell(EFx::Zap, T); }
	} return; }
	if (StasisT > 0) { if (bHost) Anim(TEXT("Idle"), true); return; }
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
	if (ChannelT > 0) { Anim(TEXT("Idle"), true); return; }
	if (Order == EOrder::Attack)
	{
		if (Gap(T) <= Def(Kind).Range) 
		{
			const float Left = Turn(T->GetActorLocation() - GetActorLocation(), Dt);
			if (IsHero() && FMath::Abs(Left) > 30) { Moving = Left > 0 ? TEXT("TurnRight") : TEXT("TurnLeft"); Anim(Moving, true, 1.5f); }   // face the enemy first, then strike
			else if (AttackCD <= 0) StartAttack(T); else Anim(TEXT("Idle"), true);
		}
		else if (RootT > 0) Anim(TEXT("Idle"), true); else Step(T->GetActorLocation(), Dt);
	}
	else if (Order == EOrder::Move)
	{
		if (FVector::Dist2D(Dest, GetActorLocation()) < 12) Order = EOrder::None; else if (RootT > 0) Anim(TEXT("Idle"), true); else Step(Dest, Dt);
		// no headway for a while (a crowd or a wall in the way): plan anew, then give up
		if ((StuckT += Dt) > .5f) { StuckT = 0; if (FVector2D::Distance(Spot(), LastSpot) < MoveSpeed() * .08f) { RouteTo = FVector2D(1e9, 1e9); if (++StuckN >= 3 && IsHero()) { Order = EOrder::None; StuckN = 0; } } else StuckN = 0; LastSpot = Spot(); }
	}
	else Anim(TEXT("Idle"), true);
	Separate();
}
