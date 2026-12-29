#pragma once
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "MobaUnit.h"
#include "MobaMap.h"
#include "MobaGame.generated.h"

enum class EThing : uint8;
constexpr float ForestOpens = 300, BossWakes = 480, TeamUp = 1320;   // seconds of the match
/** part of the experience each of N heroes nearby gets: alone is fastest, a pair is no punishment */
inline float ShareXP(int32 N) { static const float S[] = {0, 1, .65f, .45f, .35f, .28f}; return S[FMath::Clamp(N, 0, 5)]; }
UENUM() enum class EPhase : uint8 { Select, Play, Over };
struct FFloatText { FVector P; FString S; FLinearColor C; float T = 0, Size = 18; };

/** A person at the table: which side and hero they picked, and the hero they drive */
UCLASS()
class AMobaSeat : public APlayerState
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(Replicated) uint8 Hero = 0;
	UPROPERTY(Replicated) uint8 Side = 0;
	UPROPERTY(Replicated) uint8 Part = 2; UPROPERTY(Replicated) bool bRolePicked = false;
	UPROPERTY(Replicated) int32 Slot = -1;
	UPROPERTY(Replicated) bool bHost = false;
};

/** Server only: seats people, hands their heroes to bots when they leave */
UCLASS()
class AMobaMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMobaMode();
	virtual void PostLogin(APlayerController* PC) override;
	virtual void Logout(AController* C) override;
};

/** The match. Lives on every machine: the host runs the rules, guests receive the state and draw it. */
UCLASS()
class AMobaGame : public AGameStateBase
{
	GENERATED_BODY()
public:
	AMobaGame();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	static AMobaGame* Of(const AActor* A) { return A && A->GetWorld() ? A->GetWorld()->GetGameState<AMobaGame>() : nullptr; }
	AMobaUnit* Me() const;                         // the hero of the person at this machine
	ETeam MyTeam() const;
	class AMobaPlayer* PcOf(const AMobaUnit* H) const;   // host: who drives this hero, if anyone
	void Tell(EFx T, AMobaUnit* A, AMobaUnit* B = nullptr, uint8 P = 0, const FVector& V = FVector::ZeroVector, const FVector& D = FVector::ZeroVector);   // host: repeat this moment on the guests' screens
	void ShowDeath(AMobaUnit* Dead);
	void Note(uint8 T, const FVector& P, int32 N);  // small personal messages: gold, denies, damage, alarms
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	void StartMatch_();
	// everything within reach, found through a grid instead of the whole list
	static constexpr int32 GridN = 44; TArray<AMobaUnit*> Grid[GridN * GridN]; void Regrid();
	static int32 GridAt(double V) { return FMath::Clamp(int32((V / (2 * FMobaMap::Half) + .5) * GridN), 0, GridN - 1); }
	template <typename F> void Around(const FVector& P, float R, F&& Do) const
	{
		const float Q = R + 310; const int32 X0 = GridAt(P.X - Q), X1 = GridAt(P.X + Q), Y0 = GridAt(P.Y - Q), Y1 = GridAt(P.Y + Q); TArray<AMobaUnit*, TInlineAllocator<64>> L;
		for (int32 y = Y0; y <= Y1; ++y) for (int32 x = X0; x <= X1; ++x) for (AMobaUnit* U : Grid[y * GridN + x]) if (U && U->Alive() && FVector::Dist2D(P, U->GetActorLocation()) < R + Def(U->Kind).Radius) L.Add(U);
		for (AMobaUnit* U : L) if (U->Alive()) Do(U);
	}
	UPROPERTY() TArray<TObjectPtr<class AMobaThing>> Things; void Trim(EThing T, const AMobaUnit* By, int32 Max, bool bTeam = false);   // drops the oldest above the limit
	void Pay(AMobaUnit* H, float Gold, const FVector& At, bool bShow = true); void Zap(const FVector& P, float Width = 1.3f); void TickRunes();
	UPROPERTY(Replicated) float NightT[2] = {0, 0}; UPROPERTY(Replicated) int32 Stock[2] = {2, 2}; float StockT[2] = {0, 0}; float RuneT = 120; UPROPERTY(Replicated) uint8 BotLevel = 1; int32 Ganks = 0; TArray<TWeakObjectPtr<class AMobaFx>> Bolts;
	static FVector2D RuneAt(int32 I) { return FMobaMap::Snap(FMobaMap::Pit(I) * .52); }
	void OnDeath(AMobaUnit* Dead, AMobaUnit* Killer);
	/** the fortress button: all buildings of a side take no damage for 6 seconds, once in 5 minutes for the whole team */
	bool Fort(ETeam T); UPROPERTY(Replicated) float FortT[2] = {0, 0}; UPROPERTY(Replicated) float FortCool[2] = {0, 0}; bool bFortWas[2] = {false, false}; void DrawFort(float Dt); float FortDraw = 0;
	/** one caravan a side; Want: the lane asked for, 3 is "your choice"; Dead: seconds until a new one */
	UPROPERTY(Replicated) TObjectPtr<AMobaUnit> Carts[2]; UPROPERTY(Replicated) uint8 CartWant[2] = {3, 3}; UPROPERTY(Replicated) float CartDead[2] = {0, 0}; void NewCart(int32 T);
	int32 BarsDown(int32 T, int32 Lane) const;   // barracks a side has lost on a lane, -1 for all lanes
	void Say(const FString& S);                     // host: to everyone
	FString Big; float BigT = 0;                    // large words in the middle of the screen; a message that starts with "!" goes there too
	void Hear(const FString& Raw) { FString S = Raw; if (S.RemoveFromStart(TEXT("!"))) { Big = S; BigT = 3; Ui(TEXT("Horn"), .4f); } Feed.Insert({S, Clock}, 0); if (Feed.Num() > 5) Feed.SetNum(5); }
	void Float(const FVector& P, const FString& S, FLinearColor C, float Size = 18) { Texts.Add({P, S, C, 0, Size}); }
	void Ring(const FVector& P, float R, FLinearColor C, float Life = .45f, bool bFill = false);
	void Shot(AMobaUnit* From, FVector P, AMobaUnit* At, float Dmg, FLinearColor C, float Speed);
	class AMobaFx* Bolt(AMobaUnit* From, FVector P, FVector Dir, float Range, float Width, float Dmg, FLinearColor C);
	AMobaUnit* Spawn(EKind K, ETeam T, FVector P);
	void Sfx(const TCHAR* Name, const FVector& P, float Volume = 1, float Vary = .08f);   // in the world
	void Ui(const TCHAR* Name, float Volume = 1);                                          // flat
	void Shake(const FVector& P, float Amount);
	void Burst(const FVector& P, FLinearColor C, int32 N, float Speed, float Size, float Life = .5f, float Up = .8f, bool bBall = false);
	class AMobaFx* Effect(int32 Mode, const FVector& P, const TCHAR* Mesh, const TCHAR* Mat, FLinearColor C, FVector Scale, float Life, FRotator R = FRotator::ZeroRotator);
	void Slash(AMobaUnit* U, float Radius, FLinearColor C, float Arc, float Spin = 0, float Life = .22f);
	/** a real model as an effect: /Game/Models/Fx/SM_<Name>; Mat null keeps its own look, "M_Soft" turns it into a ghost of colour C */
	class AMobaFx* Model(const TCHAR* Name, int32 Mode, const FVector& P, float Scale, float Life, FRotator R = FRotator::ZeroRotator, const TCHAR* Mat = nullptr, FLinearColor C = FLinearColor::White);
	void Crown(const TCHAR* Name, const FVector& P, float R, int32 N, float Scale, float Life, const TCHAR* Mat = nullptr, FLinearColor C = FLinearColor::White);                                                   // a ring of models bursting out of the ground, leaning outwards
	void Orbit(AMobaUnit* U, const TCHAR* Name, int32 N, float R, float H, float Scale, float Life, float Spin, const TCHAR* Mat = nullptr, FLinearColor C = FLinearColor::White, float Pitch = 0);
	void Above(AMobaUnit* U, const TCHAR* Name, float H, float Scale, float Life, const TCHAR* Mat = nullptr, FLinearColor C = FLinearColor::White);   // hovers over a unit
	void Push(const TCHAR* Name, const FVector& P, const FVector& Dir, float Range, float Scale, float Life, const TCHAR* Mat = nullptr, FLinearColor C = FLinearColor::White);

	UPROPERTY() TArray<TObjectPtr<AMobaUnit>> Units;
	UPROPERTY(Replicated) TArray<TObjectPtr<AMobaUnit>> Heroes;   // 0-4 blue, 5-9 red
	UPROPERTY(Replicated) int32 Score[2] = {0, 0};
	// forest: one entry per camp, plus the boss
	struct FCamp { TArray<TWeakObjectPtr<AMobaUnit>> Who; float T = 0; };
	TArray<FCamp> Camps; UPROPERTY(Replicated) int32 CampMask = 0; UPROPERTY(Replicated) TObjectPtr<AMobaUnit> Boss; float BossT = BossWakes; int32 BossN = 0; int32 BossPit = 0;
	// the boss drops the trophy; whoever carries it hits harder and heals by striking, and loses it on death
	UPROPERTY(Replicated) TObjectPtr<AMobaUnit> TrophyOwner; UPROPERTY(Replicated) bool bTrophyOnGround = false; UPROPERTY(Replicated) FVector TrophyAt = FVector::ZeroVector;
	bool Sees(ETeam T, const AMobaUnit* U) const;
	bool Near(const FVector& P) const;   // worth drawing: close to what the player looks at
	UPROPERTY() TObjectPtr<class UTexture2D> FogTex; UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Warm;
	int32 WaveExtra[2][3] = {{0, 0, 0}, {0, 0, 0}}; UPROPERTY(Replicated) int32 WaveNet[6] = {0, 0, 0, 0, 0, 0};
	float Might[2] = {1, 1};   // creep strength, grows with every enemy tower destroyed
	UPROPERTY(Replicated) EPhase Phase = EPhase::Select;
	UPROPERTY(Replicated) ETeam Winner = ETeam::Blue;
	UPROPERTY(ReplicatedUsing = OnRep_Clock) float ClockNet = 0; UFUNCTION() void OnRep_Clock();
	float Clock = 0; UPROPERTY(Replicated) float WaveT = 0; UPROPERTY(Replicated) int32 Wave = 0;
	TArray<TPair<FString, float>> Feed;
	TArray<FFloatText> Texts;
	bool bMute = false;
	UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> MapShot;   // the real map from above, for the minimap
	bool bAuto = false;
	TPair<FVector, float> Ping = {FVector::ZeroVector, -9};
	void Snap(const FString& Name, float Delay) { if (bAuto && SnapT <= 0 && Snapped.FindOrAdd(Name)++ < 2) { SnapT = Delay; SnapName = FString::Printf(TEXT("fx_%s_%d.png"), *Name, Snapped[Name]); } }   // -MobaShots: picture of every spell
private:
	class USoundBase* Sound(const TCHAR* Name); float Loud(int32 Option) const;
	UPROPERTY() TMap<FName, TObjectPtr<class USoundBase>> Sounds;
	UPROPERTY() TObjectPtr<class USoundAttenuation> Falloff;
	TMap<FName, double> LastPlayed;
	void SpawnWave();
	void Siege();
	void TickForest(float Dt);
	void TickSight(float Dt);
	void TickTrophy();
	void ShowTrophy();
	void Watch();   // notices changes worth a sound on this machine
	TArray<FFxEvent> Outbox; EPhase WasPhase = EPhase::Select; int32 WasWave = 0;
	UPROPERTY() TObjectPtr<AActor> TrophyActor;
	float SightT = 0; TArray<float> Fog, FogH; TArray<uint8> FogPix; double LastTrophy = -99;
	int32 SiegeN = 0;
	void TakeMapShot();
	UPROPERTY() TObjectPtr<class ASceneCapture2D> MapEye; float MapT = 0; int32 MapN = 0; double LastAlarm = -99;
public:
	void Alarm(AMobaUnit* Building);
private:
	UPROPERTY() TArray<TObjectPtr<UObject>> Keep;   // loaded before the match, so that nothing stutters in a fight
	void Birds(float Dt); float BirdT = 6; bool bFirstBlood = false; int32 Streak[10] = {}, Multi[10] = {}; float MultiT[10] = {};
	void AutoTest(float Dt); void KitTest(float Dt); void RuleTest(); int32 KitN = -1; float KitT = 99; uint8 KitGot = 0; TObjectPtr<AMobaUnit> KitU[3];
	TMap<FString, int32> Snapped; float SnapT = 0; FString SnapName;
	double StartReal = 0; float Limit = 0; int32 Minute = 0, ShotN = 0; float NextShot = 0;
};

/** A handful of chunky particles, in the same low-poly style as the models */
UCLASS()
class AMobaBurst : public AActor
{
	GENERATED_BODY()
public:
	AMobaBurst();
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Mesh;
	struct FBit { FVector P, V; FRotator R, W; float S; };
	TArray<FBit> Bits; float Age = 0, Life = .5f;
};

/** Homing shot, piercing bolt, or a fading shape (ring, slash, shield, falling arrow) */
UCLASS()
class AMobaFx : public AActor
{
	GENERATED_BODY()
public:
	AMobaFx();
	virtual void Tick(float Dt) override;
	void Look(const TCHAR* Mesh, const TCHAR* Mat, FLinearColor C, FVector Scale);
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Mat;
	TWeakObjectPtr<AMobaUnit> From, At;
	TArray<TWeakObjectPtr<AMobaUnit>> Struck;
	uint8 Tag = 0; bool bFirst = false;   // bolts: what a hit does, stops at the first target
	int32 Mode = 0; // 0 ring, 1 homing, 2 bolt, 3 fade in place (Spin deg/s, follows From), 4 fall, 5 pillar, 6 bird, 7 bursts out of the ground, 8 circles From, 9 rope between From and Head, 10 hovers over From, 11 pushed along Dir
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Mats; TWeakObjectPtr<AMobaFx> Head; FVector Home = FVector::ZeroVector; float Turn = 0, High = 0; bool bRoll = false;
	bool Wear(const TCHAR* Name, const TCHAR* Mt, FLinearColor C, float Scale); void Fade(float K);
	float Spin = 0, TrailT = 0; FVector Base = FVector::OneVector;
	float Life = .45f, Age = 0, Dmg = 0, Speed = 0, Left = 0, Width = 0, Size = 1;
	FVector Dir = FVector::ZeroVector; FLinearColor Color;
};
