#pragma once
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "MobaUnit.h"
#include "MobaPlayer.generated.h"
class AMobaGame;

/** everything a key can do, in the order of the settings page; 0-3 are the skills, Item1-6 the bag */
enum EAct { SkillQ, SkillW, SkillE, SkillR, Item1, Item2, Item3, Item4, Item5, Item6, Tele, Shop, Quick, Sweep, Stop, Fortress, CartLane, Center, Follow, CamUp, CamDown, CamLeft, CamRight, Scores, Mute, ActNum };
/** numbers of the settings page, see Opts in the .cpp for names and limits */
enum EOpt { Vol, VolFx, VolUi, CamSpeed, Edge, Quality, Scale, FpsCap, ShowFps, CurSet, CurSize, OptNum };

UCLASS()
class AMobaCamera : public APawn
{
	GENERATED_BODY()
public:
	AMobaCamera();
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<class UCameraComponent> Cam;
	void Center(const FVector& P, bool bNow) { Goal = P; if (bNow) Focus = P; }
	float Zoom = 2500, Want = 2500, Trauma = 0, Lift = 0; FVector Focus = FVector(-4700, 4700, 0), Goal = FVector(-4700, 4700, 0); UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> FogMat; bool bLock = false, bTour = false;
};

UCLASS()
class AMobaPlayer : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float Dt) override;
	AMobaUnit* Pick(FVector& Ground) const;
	void Press(int32 Button);
	// orders travel to the host, news come back
	UFUNCTION(Server, Reliable) void S_Move(FVector_NetQuantize P);
	UFUNCTION(Server, Reliable) void S_Attack(AMobaUnit* U);
	UFUNCTION(Server, Reliable) void S_Stop();
	UFUNCTION(Server, Reliable) void S_Cast(uint8 Slot, FVector_NetQuantize P);
	UFUNCTION(Server, Reliable) void S_Buy(uint8 What);
	UFUNCTION(Server, Reliable) void S_Learn(uint8 Slot);
	UFUNCTION(Server, Reliable) void S_Tele(FVector_NetQuantize P);
	UFUNCTION(Server, Reliable) void S_Sweep(FVector_NetQuantize P);
	UFUNCTION(Server, Reliable) void S_Team(uint8 What, FVector_NetQuantize P);   // 0 fortress, 1 the next lane for the caravan, 2 buy out, 3 a mark for the allies
	UFUNCTION(Server, Reliable) void S_Use(uint8 Slot, FVector_NetQuantize P);
	UFUNCTION(Server, Reliable) void S_Sell(uint8 Slot);
	UFUNCTION(Server, Reliable) void S_Swap(uint8 A, uint8 B);
	UFUNCTION(Server, Reliable) void S_Bots(uint8 Level);
	UFUNCTION(Server, Reliable) void S_Seat(uint8 Hero, uint8 Side, uint8 Part, bool bPicked);
	UFUNCTION(Server, Reliable) void S_Start();
	UFUNCTION(Server, Unreliable) void S_Eye(FVector_NetQuantize P);
	UFUNCTION(Client, Reliable) void C_Say(const FString& S);
	UFUNCTION(Client, Unreliable) void C_Note(uint8 T, FVector_NetQuantize P, int32 N);
	UFUNCTION(Client, Unreliable) void C_Fx(const TArray<FFxEvent>& L);
	UFUNCTION(Client, Reliable) void C_Skill(const FFxEvent& E);   // skills must be seen even on a bad line
	FVector Eye = FVector::ZeroVector;            // host: what this person looks at
	enum EPage { Main, Lobby, Join, Settings, Help };
	int32 Page = Main; bool bMenu = false, bScore = false, bJoining = false; FString Address; TArray<FString> MyAddresses; static FString Notice;
	class AMobaSeat* Seat() const;
	void Graphics();
	FKey Keys[ActNum]; int32 Opt[OptNum]; int32 Tab = 0, Wait = -1; FString KeyNote;   // Wait: the action whose new key we are listening for
	bool bShop = false; int32 Wish = -1, Held_ = -1, Style = 0; bool bSweepAim = false; TWeakObjectPtr<AMobaUnit> Look; double PingT = -9;   // Wish: the item saved up for; Look: whose portrait is shown
	void Cursors(); void Portrait(float Dt); UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> Face; UPROPERTY() TObjectPtr<class ASceneCapture2D> FaceEye; float FaceT = 0; bool bFace = false;   // Held_: the bag slot picked up with the mouse
	void Rebind(int32 Act, const FKey& Key);
	void Defaults(int32 OfTab);
	FString Label(int32 Act) const;
	void MoveCamera(float Dt, const FVector2D& Mouse, bool bMouse);
	TWeakObjectPtr<AMobaUnit> Hover;
	UPROPERTY() TObjectPtr<class AMobaFx> Halo;   // ring under the unit the cursor would hit
	void UpdateHalo();
private:
	AMobaUnit* Mine() const; float EyeT = 0, MoveT = 0;
	void Typing();
	void SaveSettings() const; void LoadSettings(); void Listen(); void Pointer(bool bBusy);
	bool Hit(EAct A) const { return WasInputKeyJustPressed(Keys[A]); }
	bool Held(EAct A) const { return IsInputKeyDown(Keys[A]); }
	FVector2D Drag; bool bWasAlive = false;
	void InputTest(float Dt);
	void NetTest(float Dt);
	bool bNetTest = false; int32 FxN = 0; float JumpMax = 0;
	bool bInputTest = false; float TestT = 0, TestV = 0; int32 TestN = 0, PreyKiller = 0, PauseN = 0; bool bMapOk = false, bBump = false, bTrek = false; FVector TestP, TestP2 = FVector::ZeroVector; bool bBack = false, bTurned = false; TWeakObjectPtr<AMobaUnit> Prey;
};

UCLASS()
class AMobaHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	int32 ButtonAt(const FVector2D& M) const;
	bool MapAt(const FVector2D& M, FVector& World) const;
private:
	void Text(const FString& T, float X, float Y, float Size, FLinearColor C = FLinearColor::White, int32 Align = 0, bool bBold = true);
	void Icon(const FString& Name, float X, float Y, float S, float Light = 1);
	class UTexture2D* Art(const FString& Path);
	void Pic(const FString& Name, float X, float Y, float W, float H, FLinearColor C = FLinearColor::White);   // /Game/UI or /Game/Icons, with alpha
	void Fill(float X, float Y, float W, float H, float V, FLinearColor C, float Ghost = -1);              // glossy bar
	void Box(float X, float Y, float W, float H, FLinearColor C);
	void Button(int32 Id, float X, float Y, float W, float H, const FString& Key, const FString& Title, const FString& Sub, bool bOn, float Cover = 0);
	void Menu(AMobaGame* G, class AMobaPlayer* PC); void Options(AMobaGame* G, class AMobaPlayer* PC); void Store(AMobaGame* G, AMobaUnit* Me, class AMobaPlayer* PC); void Side(AMobaGame* G, AMobaUnit* Me, class AMobaPlayer* PC); void Score(AMobaGame* G, float Y);
	void Bars(AMobaGame* G, AMobaUnit* Me); void Panel(AMobaGame* G, AMobaUnit* Me); void Map(AMobaGame* G);
	UPROPERTY() TMap<FString, TObjectPtr<class UTexture2D>> Icons;
	FBox2D MapBox;
	TArray<TPair<int32, FBox2D>> Buttons; float K = 1;
};
