#pragma once
#include "GameFramework/Actor.h"
#include "MobaUnit.generated.h"
class UAnimSequence; class USkeletalMeshComponent; class UStaticMeshComponent; class UMaterialInstanceDynamic; class AMobaGame;

UENUM(BlueprintType) enum class ETeam : uint8 { Blue, Red, Neutral };
UENUM(BlueprintType) enum class EKind : uint8 { Captain, Hunter, Gromnitsa, Lovchiy, Lekar, Rubaka, Top, Valun, Nochnitsa, Travnitsa, Sword, Mage, Shield, Archer, Banner, Sprout, Golem, Boss, Tower, Throne };
enum class EOrder : uint8 { None, Move, Attack };

constexpr int32 HeroNum = 10, ItemNum = 18;
/** roles: 0 carry, 1 middle, 2 tank, 3 support, 4 full support; also the hero's place in the team */
int32 RoleOf(EKind K); const TCHAR* RoleName(int32 R);
/** what a thrown thing does besides damage */
enum EBoltTag : uint8 { TagNone, TagHook, TagSpark, TagStone, TagRoot };
struct FItemDef { const TCHAR* Title; const TCHAR* Hint; int32 Cost; int32 A = -1, B = -1; float Dmg = 0, HP = 0, Armor = 0, Speed = 0, Haste = 0, Mana = 0, ManaReg = 0, Reg = 0, Amp = 0, Quick = 0, Steal = 0, Cool = 0; };
const FItemDef& Item(int32 I);            // 0-4 used up, 5-11 simple, 12-17 combined
const TArray<int32>& Build(int32 Part);   // what the shop advises and the bots buy
struct FStats { float Dmg = 0, HP = 0, Armor = 0, Speed = 0, Haste = 0, Mana = 0, ManaReg = 0, Reg = 0, Amp = 0, Quick = 0, Steal = 0; };

/** moments of a fight that guests replay */
enum class EFx : uint8 { Land, Exec, Swing, Start, Death, Stun, Level, Zap, Heal, Snap, Bloom };
USTRUCT() struct FFxEvent
{
	GENERATED_BODY()
	UPROPERTY() uint8 T = 0; UPROPERTY() uint8 P = 0;
	UPROPERTY() TObjectPtr<class AMobaUnit> A; UPROPERTY() TObjectPtr<class AMobaUnit> B;
	UPROPERTY() FVector_NetQuantize V = FVector::ZeroVector; UPROPERTY() FVector_NetQuantizeNormal D = FVector::ZeroVector;
};
/** where a unit stands and what it plays, packed for the wire */
USTRUCT() struct FPose
{
	GENERATED_BODY()
	UPROPERTY() int16 X = 0; UPROPERTY() int16 Y = 0; UPROPERTY() uint16 Yaw = 0; UPROPERTY() uint8 Clip = 0; UPROPERTY() uint8 Seq = 0; UPROPERTY() uint8 Rate = 32;
};

struct FUnitDef
{
	const TCHAR* Title; const TCHAR* Asset;
	float HP, HPLvl, Dmg, DmgLvl, Interval, Range, Speed, Radius, Height; int32 Gold, XP;
	float HitTime;      // seconds into the Attack animation when the blow lands
	float AnimSpeed;    // m/s at which the Run animation does not slide
	bool bRanged;
};
struct FAbilityDef
{
	const TCHAR* Title; const TCHAR* Hint; const TCHAR* Anim;
	const TCHAR* Master;   // what the last rank adds
	float Cooldown, Mana; float Range, Radius; TArray<float> Hits; bool bMobile;
};
const FUnitDef& Def(EKind K);
const FAbilityDef& Ability(EKind Hero, int32 Slot);

UCLASS()
class AMobaUnit : public AActor
{
	GENERATED_BODY()
public:
	AMobaUnit();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void Replay(const FFxEvent& E);
	UPROPERTY(EditAnywhere, Replicated, Category = MOBA) EKind Kind = EKind::Sword;
	UPROPERTY(EditAnywhere, Replicated, Category = MOBA) ETeam Team = ETeam::Blue;
	/** 0 top, 1 middle, 2 bottom; -1 for thrones */
	UPROPERTY(EditAnywhere, Replicated, Category = MOBA) int32 Lane = -1;
	/** Buildings of a lane fall in order: the lower tier first. A throne opens once any lane has lost all its towers */
	UPROPERTY(EditAnywhere, Replicated, Category = MOBA) int32 Tier = 0;

	virtual void OnConstruction(const FTransform&) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type) override;
	virtual void Tick(float Dt) override;

	// commands: used by the player and by the bot alike
	void OrderMove(const FVector& P);
	void OrderAttack(AMobaUnit* U);
	void OrderStop();
	bool Cast(int32 Slot, FVector Aim);
	bool BuyWave(int32 Slot);          // 0 shield, 1 archer, 2 banner

	void TakeHit(float Amount, AMobaUnit* From, bool bAttack = false);
	void AddXP(float X);
	void Respawn();
	void Stun(float T);

	/** Skills open and grow by themselves, in turn: each arrives with two quick ranks, then they take turns; the last rank is mastery */
	// a point per level: skills 0-3, and 4 is tempering (health and damage) for the points left over
	static constexpr int32 Growth[15] = {0, 1, 0, 1, 0, 2, 3, 0, 1, 1, 3, 2, 2, 2, 3};   // the order bots learn in
	static int32 MaxRank(int32 S) { return S > 2 ? 3 : 4; }
	static int32 LevelFor(int32 S, int32 R) { return S == 3 ? 3 + R * 4 : S == 4 ? 1 : R * 2 - 1; }   // level that opens rank R
	int32 Rank(int32 S) const { return Ranks[S]; }
	bool CanLearn(int32 S) const { return Points > 0 && S >= 0 && S < 5 && Ranks[S] < MaxRank(S) && Level >= LevelFor(S, Ranks[S] + 1); }
	bool Wears() const;               // the materials belong to this kind
	bool Learn(int32 S);
	void LearnAll();                  // bots spend everything they have
	UPROPERTY(ReplicatedUsing = OnRep_Ranks) uint8 Ranks[5] = {0, 0, 0, 0, 0}; UPROPERTY(Replicated) int32 Points = 1; uint8 Told[5] = {0, 0, 0, 0, 0};
	UFUNCTION() void OnRep_Ranks();   // announces what was learned
	bool Master(int32 S) const { return Rank(S) == MaxRank(S); }
	float CoolTime(int32 S) const;
	int32 GrownSlot = -1; double GrownT = -9;   // last skill that grew, for the HUD
	static constexpr int32 MaxLevel = 18; static float NeedXP(int32 L) { return 110 + (L - 1) * 85; }
	bool IsHero() const { return Kind <= EKind::Travnitsa; }
	bool IsBuilding() const { return Kind >= EKind::Tower; }
	bool IsMonster() const { return Kind >= EKind::Sprout && Kind <= EKind::Boss; }
	bool IsCreep() const { return !IsHero() && !IsBuilding() && !IsMonster(); }
	bool HasTrophy() const;
	FVector2D Spot() const { return FVector2D(GetActorLocation()); }
	bool Alive() const { return HP > 0; }
	bool Vulnerable() const;
	bool CanDeny(const AMobaUnit* U) const { return U->Team == Team && U->IsCreep() && U->HP < U->MaxHP * .5f; }
	float Gap(const AMobaUnit* U) const;   // edge to edge distance
	float Damage() const;
	float MoveSpeed() const;
	static int32 WaveMax(int32 Slot) { return Slot == 2 ? 1 : 2; }
	float WaveCost(int32 Slot) const;
	// bag: six slots, 0 is empty, otherwise item + 1
	UPROPERTY(ReplicatedUsing = OnRep_Bag) uint8 Bag[6] = {0, 0, 0, 0, 0, 0}; UPROPERTY(Replicated) uint8 Num[6] = {0, 0, 0, 0, 0, 0}; UPROPERTY(Replicated) float BagCool[6] = {0, 0, 0, 0, 0, 0}; UFUNCTION() void OnRep_Bag();
	FStats St; void Recalc(); int32 Find(int32 Item) const; bool AtHome() const; int32 Price(int32 Item, TArray<int32>* Used = nullptr) const; const TCHAR* Refuse(int32 Item) const;
	bool Buy(int32 Item); bool Sell(int32 Slot); void Swap(int32 A, int32 B); bool Use(int32 Slot, FVector Aim);
	// fight, shared by skills, items and things on the ground
	void Area(const FVector& P, float R, float Dmg, float StunTime = 0, float SlowTime = 0);
	void Heal(float X, bool bShow = true); void Slow(float T); void Tie(float T); void Mute(float T); void Haste(float T, float K); void Pull(const FVector& To, float T); void Curse(AMobaUnit* From, float T, float K); void TakeRune(uint8 Sub);
	void BoltHit(AMobaUnit* U, uint8 Tag, float Dmg); bool Free() const; AMobaUnit* HeroNear(const FVector& P, float R, bool bAlly) const;
	UPROPERTY(Replicated) uint8 Part = 0; UPROPERTY(Replicated) float Shield = 0; float Earned = 0;
	FVector Home() const;
	float Side() const { return Team == ETeam::Blue ? 1.f : -1.f; }

	UPROPERTY(ReplicatedUsing = OnRep_HP) float HP = 1; UPROPERTY(Replicated) float MaxHP = 1; UPROPERTY(Replicated) float Mana = 0; UPROPERTY(Replicated) float MaxMana = 0; UPROPERTY(Replicated) float Gold = 0; UPROPERTY(Replicated) float XP = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Level) int32 Level = 1; UPROPERTY(Replicated) int32 Kills = 0; UPROPERTY(Replicated) int32 Deaths = 0; UPROPERTY(Replicated) int32 LastHits = 0; UPROPERTY(Replicated) int32 Denies = 0;
	UPROPERTY(Replicated) float Cool[4] = {0, 0, 0, 0};
	UPROPERTY(Replicated) float RespawnT = 0;
	UPROPERTY(Replicated) FString Who;            // name of the person, empty for bots
	UPROPERTY(Replicated) uint16 Flags = 0;       // see FlagList in the .cpp
	UPROPERTY(ReplicatedUsing = OnRep_Pose) FPose Pose;
	UFUNCTION() void OnRep_HP(float Old); UFUNCTION() void OnRep_Level(int32 Old); UFUNCTION() void OnRep_Pose(const FPose& Old);
	float StunT = 0, SlowT = 0, GuardT = 0, FuryT = 0, AuraT = 0, RootT = 0, SilenceT = 0, WeakT = 0, VulnT = 0, HideT = 0, HasteT = 0, ShieldT = 0, EvadeT = 0, DeathlessT = 0, RageT = 0, MarkT = 0, SeerT = 0, RegenT = 0, BrewT = 0, ImmuneT = 0, BleedT = 0, PullT = 0, ChannelT = 0, CurseT = 0;
	float VulnK = 0, GuardK = .5f, HasteK = 0, BleedDps = 0, Boost = 1, LastSeenT[2] = {0, 0}; int32 BleedHits = 0, Cell = -1; bool bNightHit = false, bBarkBurst = false; FVector PullV = FVector::ZeroVector, TeleTo = FVector::ZeroVector; TWeakObjectPtr<AMobaUnit> Bleeder, Marker, Curser, Grabbed;
	float Ghost = 1;   // health bar trail
	double LastCry = -9;
	bool Seen[2] = {true, true};
	int32 Duty = 1; float LaneOff = 0;   // bots: home lane 0-2
	int32 GankLane = -1; float GankT = 0, GankWait = 0, WardT = 0;
	int32 Empowered = 0;   // stronger attacks left
	UPROPERTY(Replicated) bool bBot = false;
	TWeakObjectPtr<AMobaUnit> Target, LastAttacker, Provoker;
	float LastHitT = -99, LastHitGame = -99, ProvokeT = 0, BotT = 0;
	EOrder Order = EOrder::None;
	const TCHAR* Moving = TEXT("");   // current locomotion clip, read by the input test

private:
	void Guest(float Dt);                         // drawing on a guest machine
	void Grown(int32 Old);                        // announces what a level brought
	void Steps(float Dt);
	struct FSpot { double T; FVector2D P; float Yaw; }; TArray<FSpot> Past;
	void SetupLook();
	void ThinkCreep();
	void ThinkTower();
	void ThinkMonster();
	void ThinkBot(float Dt);
	void StartAttack(AMobaUnit* U);
	void LandAttack(AMobaUnit* U);
	void Die(AMobaUnit* Killer);
	void Execute(int32 Slot, int32 Hit);
	void Skill(int32 Slot, int32 Hit, float Power, bool bMaster); bool BotSkills(AMobaUnit* Foe, float FoeD, bool bEdge, bool bAll, float Will); bool BotErrands(float Hp, int32 Rivals, int32 Pals); void BotShop();
	void Step(const FVector& To, float Dt);
	TArray<FVector2D> Route; FVector2D RouteTo = FVector2D(1e9, 1e9), Den = FVector2D::ZeroVector, LastSpot = FVector2D::ZeroVector; float RouteT = 0, StuckT = 0, StuckN = 0;
	void Separate();
	float Turn(const FVector& Dir, float Dt, float Rate = 0);   // returns degrees still to go, + is right
	void Anim(const TCHAR* Name, bool bLoop, float Rate = 1);
	void EndAction() { bAction = false; }
	AMobaGame* Game() const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Shell;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Mats;
	UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Anims;

	FVector Dest = FVector::ZeroVector, Aim = FVector::ZeroVector, Dash = FVector::ZeroVector; float LastFlash = -1;
	FVector CastDir = FVector::ForwardVector;
	float BleedAcc = 0, See = 1.01f, PunchT = 0, StepT = 0, StarT = 0;
	float ThinkT = 0, AttackCD = 0, FlashT = 0, DeadT = 0;
	// current swing or spell
	bool bAction = false; int32 ActSlot = -1, ActHits = 0; float ActT = 0, ActLen = 0, ActRate = 1, DashT = 0;
	TWeakObjectPtr<AMobaUnit> ActTarget;
};
