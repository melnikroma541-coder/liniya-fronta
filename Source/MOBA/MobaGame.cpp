#include "MobaGame.h"
#include "MobaPlayer.h"
#include "MobaThing.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/GameSession.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "HAL/PlatformMisc.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogMoba, Log, All);
static const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube"); static const TCHAR* Ball = TEXT("/Engine/BasicShapes/Sphere.Sphere"); static const TCHAR* Plane = TEXT("/Engine/BasicShapes/Plane.Plane");
constexpr float WavePeriod = 30, FirstWave = 10; constexpr int32 FogN = 132;
static const FLinearColor Coin(1, .8f, .15f);

// ---------------------------------------------------------------- people
void AMobaSeat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const { Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AMobaSeat, Hero); DOREPLIFETIME(AMobaSeat, Side); DOREPLIFETIME(AMobaSeat, Part); DOREPLIFETIME(AMobaSeat, bRolePicked); DOREPLIFETIME(AMobaSeat, Slot); DOREPLIFETIME(AMobaSeat, bHost); }
static UStaticMesh* FxMesh(const TCHAR* Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/Fx/SM_%s.SM_%s"), Name, Name)); }
AMobaMode::AMobaMode()
{
	GameStateClass = AMobaGame::StaticClass(); PlayerStateClass = AMobaSeat::StaticClass(); PlayerControllerClass = AMobaPlayer::StaticClass(); HUDClass = AMobaHUD::StaticClass(); DefaultPawnClass = AMobaCamera::StaticClass();
}
void AMobaMode::PostLogin(APlayerController* PC)
{
	Super::PostLogin(PC); AMobaGame* G = GetGameState<AMobaGame>(); AMobaSeat* S = PC->GetPlayerState<AMobaSeat>(); if (!G || !S) return;
	S->SetNetUpdateFrequency(12); S->bHost = PC->IsLocalController(); S->SetPlayerName(S->bHost ? TEXT("Вы") : FString::Printf(TEXT("Игрок %d"), G->PlayerArray.Num() - 1));
	if (G->Phase != EPhase::Play || S->bHost) return;
	// latecomer: takes over an ally bot
	for (int32 i = 0; i < 10; ++i) if (AMobaUnit* H = G->Heroes[i]; H && H->bBot && H->Who.IsEmpty()) { H->bBot = false; H->Who = S->GetPlayerName(); H->OrderStop(); S->Side = i / 5; S->Slot = i; G->Say(FString::Printf(TEXT("%s в игре"), *H->Who)); break; }
}
void AMobaMode::Logout(AController* C)
{
	AMobaGame* G = GetGameState<AMobaGame>(); if (const AMobaSeat* S = C->GetPlayerState<AMobaSeat>(); G && S && G->Heroes.IsValidIndex(S->Slot)) if (AMobaUnit* H = G->Heroes[S->Slot]) { H->bBot = true; H->Who.Reset(); G->Say(FString::Printf(TEXT("%s вышел, героем управляет бот"), *S->GetPlayerName())); }
	Super::Logout(C);
}

AMobaGame::AMobaGame() { PrimaryActorTick.bCanEverTick = true; Heroes.SetNum(10); SetNetUpdateFrequency(10); }
void AMobaGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMobaGame, Heroes); DOREPLIFETIME(AMobaGame, Score); DOREPLIFETIME(AMobaGame, CampMask); DOREPLIFETIME(AMobaGame, Boss); DOREPLIFETIME(AMobaGame, TrophyOwner); DOREPLIFETIME(AMobaGame, bTrophyOnGround); DOREPLIFETIME(AMobaGame, TrophyAt);
	DOREPLIFETIME(AMobaGame, WaveNet); DOREPLIFETIME(AMobaGame, Phase); DOREPLIFETIME(AMobaGame, Winner); DOREPLIFETIME(AMobaGame, ClockNet); DOREPLIFETIME(AMobaGame, WaveT); DOREPLIFETIME(AMobaGame, NightT); DOREPLIFETIME(AMobaGame, Stock); DOREPLIFETIME(AMobaGame, BotLevel); DOREPLIFETIME(AMobaGame, Wave);
	DOREPLIFETIME(AMobaGame, FortT); DOREPLIFETIME(AMobaGame, FortCool); DOREPLIFETIME(AMobaGame, Carts); DOREPLIFETIME(AMobaGame, CartWant); DOREPLIFETIME(AMobaGame, CartDead);
}
void AMobaGame::OnRep_Clock() { if (FMath::Abs(Clock - ClockNet) > .3f) Clock = ClockNet; }
AMobaUnit* AMobaGame::Me() const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController(); const AMobaSeat* S = PC ? PC->GetPlayerState<AMobaSeat>() : nullptr; return S && Heroes.IsValidIndex(S->Slot) ? Heroes[S->Slot].Get() : nullptr;
}
ETeam AMobaGame::MyTeam() const { const APlayerController* PC = GetWorld()->GetFirstPlayerController(); const AMobaSeat* S = PC ? PC->GetPlayerState<AMobaSeat>() : nullptr; return S && S->Side == 1 ? ETeam::Red : ETeam::Blue; }
AMobaPlayer* AMobaGame::PcOf(const AMobaUnit* H) const
{
	if (!H || !HasAuthority()) return nullptr;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) if (AMobaPlayer* PC = Cast<AMobaPlayer>(It->Get())) if (const AMobaSeat* S = PC->GetPlayerState<AMobaSeat>()) if (Heroes.IsValidIndex(S->Slot) && Heroes[S->Slot] == H) return PC;
	return nullptr;
}
void AMobaGame::Tell(EFx T, AMobaUnit* A, AMobaUnit* B, uint8 P, const FVector& V, const FVector& D)
{
	if (!HasAuthority() || GetNetMode() == NM_Standalone) return; FFxEvent E; E.T = uint8(T); E.A = A; E.B = B; E.P = P; E.V = V; E.D = D; Outbox.Add(E);
}
void AMobaGame::Say(const FString& S) { if (HasAuthority()) for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) if (AMobaPlayer* PC = Cast<AMobaPlayer>(It->Get())) PC->C_Say(S); }
/** small personal messages, already on the right machine */
void AMobaGame::Note(uint8 T, const FVector& P, int32 N)
{
	switch (T)
	{
		case 0: Float(P + FVector(0, 0, 130), FString::Printf(TEXT("+%d"), N), Coin, 24); Burst(P + FVector(0, 0, 70), FLinearColor(1, .65f, .08f), 9, 260, 9, .6f, 1.6f); Ui(TEXT("Coin"), .7f); break;
		case 1: Ui(TEXT("Deny"), .6f); Float(P + FVector(0, 0, 130), TEXT("!"), FLinearColor(.8f, .5f, 1), 22); break;
		case 2: Float(P, FString::FromInt(N), FLinearColor(1, 1, 1), 16); break;
		case 3: if (Clock - LastAlarm < 14) return; LastAlarm = Clock; Ui(TEXT("Alarm"), .5f); Hear(N ? TEXT("Трон под ударом!") : TEXT("Постройку атакуют!")); Ping = {P, Clock}; break;
		case 4: Ping = {P, Clock}; if (N) Ui(TEXT("Horn"), .35f); break;
		case 5: Shake(P, FMath::Min(.45f, N / 400.f)); break;
		case 8: Ping = {P, Clock}; Ring(P, 130, FLinearColor(1, .85f, .2f), 1.1f, true); Ring(P, 60, FLinearColor(1, .85f, .2f), .7f); Ui(TEXT("Ping"), .6f); break;
	}
}
/** sounds that follow from the state itself */
void AMobaGame::Watch()
{
	if (Wave == 1 && WasWave == 0) Ui(TEXT("Horn"), .7f); WasWave = Wave;
	if (Phase == EPhase::Over && WasPhase == EPhase::Play) Ui(Winner == MyTeam() ? TEXT("Victory") : TEXT("Defeat")); WasPhase = Phase;
	if (!HasAuthority()) { for (int32 i = 0; i < 6; ++i) WaveExtra[i / 3][i % 3] = WaveNet[i]; if (Phase == EPhase::Play) { Clock += GetWorld()->GetDeltaSeconds(); WaveT = FMath::Max(0.f, WaveT - GetWorld()->GetDeltaSeconds()); } return; }
	for (int32 i = 0; i < 6; ++i) WaveNet[i] = WaveExtra[i / 3][i % 3]; ClockNet = Clock;
	int32 M = 0; for (int32 i = 0; i < Camps.Num(); ++i) for (auto& W : Camps[i].Who) if (W.IsValid() && W->Alive()) M |= 1 << i; CampMask = M;
	if (Outbox.Num())
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) if (AMobaPlayer* PC = Cast<AMobaPlayer>(It->Get()); PC && !PC->IsLocalController())
		{
			TArray<FFxEvent> L; for (const FFxEvent& E : Outbox) if (E.A && FVector::Dist2D(E.A->GetActorLocation(), PC->Eye) < 4200) { if (E.T == uint8(EFx::Exec)) { PC->C_Skill(E); continue; } L.Add(E); if (L.Num() == 14) { PC->C_Fx(L); L.Reset(); } } if (L.Num()) PC->C_Fx(L);
		}
		Outbox.Reset();
	}
}
void AMobaGame::BeginPlay()
{
	Super::BeginPlay(); GAreScreenMessagesEnabled = false; StartReal = FPlatformTime::Seconds() - GFrameCounter / 1e3;
	bAuto = FParse::Param(FCommandLine::Get(), TEXT("MobaAuto")); FParse::Value(FCommandLine::Get(), TEXT("MobaLimit="), Limit);
	if (FApp::CanEverRender()) for (const TCHAR* N : {TEXT("Chip"), TEXT("Spark"), TEXT("Drop"), TEXT("Leaf"), TEXT("Petal"), TEXT("Plume"), TEXT("Orb"), TEXT("Zap"), TEXT("Volt"), TEXT("Bird"), TEXT("Crystal"), TEXT("Arrow"), TEXT("Sabre"), TEXT("Rope"), TEXT("Hook"), TEXT("Boulder"), TEXT("Spikes"), TEXT("Roots"), TEXT("Flask"), TEXT("Trap"), TEXT("Bloom"), TEXT("Owl"), TEXT("Wolf"), TEXT("Cloud"), TEXT("Skull"), TEXT("Vines"), TEXT("Shrooms"), TEXT("Moon"), TEXT("Lantern"), TEXT("Ward"), TEXT("Rune"), TEXT("Sapling"), TEXT("Bark"), TEXT("Banner"), TEXT("Hammer"), TEXT("Shield"), TEXT("Feather")}) Warm.Add(FxMesh(N));   // the first cast must not stutter
	Falloff = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& A = Falloff->Attenuation; A.bAttenuate = true; A.bSpatialize = true; A.AttenuationShape = EAttenuationShape::Sphere; A.AttenuationShapeExtents = FVector(800); A.FalloffDistance = 2400;
	for (const TCHAR* N : {TEXT("Ward"), TEXT("Trap"), TEXT("Flower"), TEXT("Owl"), TEXT("Rune")}) Keep.Add(LoadObject<UObject>(nullptr, *FString::Printf(TEXT("/Game/Models/Static/SM_%s.SM_%s"), N, N)));
	for (const TCHAR* N : {TEXT("M_Crack"), TEXT("M_Soft"), TEXT("M_Shot"), TEXT("M_Ring"), TEXT("M_Slash")}) Keep.Add(LoadObject<UObject>(nullptr, *FString::Printf(TEXT("/Game/Materials/%s.%s"), N, N)));
	for (const TCHAR* N : {TEXT("Horn"), TEXT("MagicShot"), TEXT("MagicHit"), TEXT("WarCry"), TEXT("Rain"), TEXT("SwingHeavy"), TEXT("LevelUp"), TEXT("Zap"), TEXT("Gromnitsa_1b"), TEXT("Lovchiy_1b"), TEXT("Valun_2b"), TEXT("Travnitsa_2b"), TEXT("Tele"), TEXT("TeleDone"), TEXT("Fort"), TEXT("Blink"), TEXT("Smoke"), TEXT("Amber"), TEXT("Drum"), TEXT("Greed"), TEXT("Sun"), TEXT("Sands"), TEXT("Revive")}) Sound(N);
	for (int32 i = 0; i < 40; ++i) Sound(*FString::Printf(TEXT("%s_%d"), Def(EKind(i / 4)).Asset, i % 4));
	if (FApp::CanEverRender()) for (const TCHAR* N : {TEXT("Cart"), TEXT("Barrack"), TEXT("Fountain")}) Warm.Add(FxMesh(N));
	if (FApp::CanEverRender()) for (int32 i = 0; i <= int32(EKind::Boss); ++i) { const TCHAR* N = Def(EKind(i)).Asset; Keep.Add(LoadObject<UObject>(nullptr, *FString::Printf(TEXT("/Game/Models/%s/SK_%s.SK_%s"), N, N, N))); }   // read from disk behind the loading screen, not when the first one walks in
	Ui(TEXT("Ambient"), .5f);
	Fog.Init(0, FogN * FogN); FogPix.Init(0, FogN * FogN * 4); FogTex = UTexture2D::CreateTransient(FogN, FogN, PF_B8G8R8A8); FogTex->SRGB = false; FogTex->Filter = TF_Bilinear; FogTex->AddressX = FogTex->AddressY = TA_Clamp; FogTex->UpdateResource();
	if (bAuto) { TArray<FVector2D> R; int32 Bad = 0; for (int32 i = 0; i < FMobaMap::CampNum() + 3; ++i) { const FVector2D To = i < FMobaMap::CampNum() ? FMobaMap::CampAt(i) : i == FMobaMap::CampNum() ? FMobaMap::Base(-1) : FMobaMap::Pit(i - FMobaMap::CampNum() - 1); if (!FMobaMap::Path(FMobaMap::Home(1), To, R) || !R.Num() || FVector2D::Distance(R.Last(), To) > 120) ++Bad; } UE_LOG(LogMoba, Display, TEXT("MOBA TICK paths from home to every camp, pit and enemy base: %d broken"), Bad); }
	if (bAuto) { int32 S = 0; if (FParse::Value(FCommandLine::Get(), TEXT("MobaSeed="), S)) { FMath::RandInit(S * 7919 + 13); for (int32 i = 0; i < 20; ++i) (void)FMath::Rand(); } if (HasAuthority() && !FParse::Param(FCommandLine::Get(), TEXT("MobaWait"))) StartMatch_(); }
}
int32 AMobaGame::BarsDown(int32 T, int32 Ln) const
{
	int32 N = 0; for (const AMobaUnit* U : Units) N += U && U->Alive() && U->Kind == EKind::Barrack && int32(U->Team) == T && (Ln < 0 || U->Lane == Ln); return (Ln < 0 ? 6 : 2) - N;
}
void AMobaGame::NewCart(int32 T)
{
	const float S = T ? -1 : 1; AMobaUnit* C = Spawn(EKind::Caravan, ETeam(T), FVector(FMobaMap::Snap(FMobaMap::Home(S) + (FMobaMap::Base(S) - FMobaMap::Home(S)).GetSafeNormal() * 260), 0)); C->HP = C->MaxHP = 1100 + Clock * .8f; C->Lane = T ? 0 : 2; Carts[T] = C; CartWant[T] = 3;
}
bool AMobaGame::Fort(ETeam T)
{
	const int32 t = int32(T); if (!HasAuthority() || t > 1 || Phase != EPhase::Play || FortCool[t] > 0) return false; FortT[t] = 6; FortCool[t] = 300; Say(FString::Printf(TEXT("!%s поднимает крепость"), t ? TEXT("Дикий Корень") : TEXT("Застава"))); return true;
}
/** golden domes over the buildings while the fortress stands */
void AMobaGame::DrawFort(float Dt)
{
	FortDraw -= Dt; const bool bBeat = FortDraw <= 0; if (bBeat) FortDraw = .55f;
	for (int32 t = 0; t < 2; ++t)
	{
		const bool bOn = FortT[t] > 0, bNew = bOn && !bFortWas[t]; bFortWas[t] = bOn; if (bNew) Ui(TEXT("Fort"), .7f); if (!bOn || !(bBeat || bNew)) continue;
		for (AMobaUnit* U : Units) if (U && U->Alive() && U->IsBuilding() && U->Kind != EKind::Fountain && int32(U->Team) == t && Near(U->GetActorLocation())) { const float R = Def(U->Kind).Radius + 60; Effect(3, U->GetActorLocation() + FVector(0, 0, 60), Ball, TEXT("M_Soft"), FLinearColor(1, .75f, .2f), FVector(R / 50, R / 50, Def(U->Kind).Height / 60), .7f); Ring(U->GetActorLocation(), R + 30, FLinearColor(1, .75f, .2f), .6f); }
	}
}
AMobaUnit* AMobaGame::Spawn(EKind K, ETeam T, FVector P)
{
	const FTransform X(FRotator(0, T == ETeam::Blue ? -45 : 135, 0), FMobaMap::Ground(FVector2D(P)));
	AMobaUnit* U = GetWorld()->SpawnActorDeferred<AMobaUnit>(AMobaUnit::StaticClass(), X, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	U->Kind = K; U->Team = T; U->FinishSpawning(X); return U;
}
/** how loud the player on this machine wants the battle or the menus */
float AMobaGame::Loud(int32 O) const { const AMobaPlayer* PC = Cast<AMobaPlayer>(GetWorld()->GetFirstPlayerController()); return PC && PC->IsLocalController() ? PC->Opt[O] / 10.f : 1; }
USoundBase* AMobaGame::Sound(const TCHAR* N)
{
	TObjectPtr<USoundBase>& S = Sounds.FindOrAdd(N); if (!S) S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Sounds/S_%s.S_%s"), N, N)); return S;
}
void AMobaGame::Sfx(const TCHAR* N, const FVector& P, float V, float Vary)
{
	double& L = LastPlayed.FindOrAdd(N); const double Now = GetWorld()->GetTimeSeconds(); if (bMute || Now - L < .05) return; L = Now;   // ten creeps striking at once must not add up
	// frequent sounds have three recordings each
	static const TSet<FString> Many = {TEXT("Swing"), TEXT("HitFlesh"), TEXT("HitMetal"), TEXT("HitBlade"), TEXT("Bow"), TEXT("ArrowHit"), TEXT("Step"), TEXT("CreepDeath"), TEXT("Hurt")};
	const int32 Pick = Many.Contains(N) ? FMath::RandRange(1, 3) : 1; const FString Full = Pick > 1 ? FString::Printf(TEXT("%s_%d"), N, Pick) : FString(N);
	if (USoundBase* S = Sound(*Full)) UGameplayStatics::PlaySoundAtLocation(this, S, P, V * Loud(VolFx), FMath::FRandRange(1 - Vary, 1 + Vary), 0, Falloff);
}
void AMobaGame::Alarm(AMobaUnit* B) { for (AMobaUnit* H : Heroes) if (H && H->Team == B->Team) if (AMobaPlayer* PC = PcOf(H)) PC->C_Note(3, B->GetActorLocation(), B->Kind == EKind::Throne); }
/** photographs the level from above; done a few times while textures and grass stream in */
void AMobaGame::TakeMapShot()
{
	if (!MapEye)
	{
		MapShot = UKismetRenderingLibrary::CreateRenderTarget2D(this, 768, 768, RTF_RGBA8_SRGB); MapEye = GetWorld()->SpawnActor<ASceneCapture2D>(FVector(0, 0, 9000), FRotator(-90, -90, 0)); USceneCaptureComponent2D* C = MapEye->GetCaptureComponent2D();
		C->ProjectionType = ECameraProjectionMode::Orthographic; C->OrthoWidth = 2 * FMobaMap::Half; C->TextureTarget = MapShot; C->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR; C->bCaptureEveryFrame = false; C->bCaptureOnMovement = false; C->ShowFlags.SetFog(false); C->ShowFlags.SetVolumetricFog(false); C->ShowFlags.SetVignette(false); C->ShowFlags.SetBloom(false); C->LODDistanceFactor = .2f;
	}
	for (AMobaUnit* U : Units) MapEye->GetCaptureComponent2D()->HiddenActors.AddUnique(U);
	MapEye->GetCaptureComponent2D()->CaptureScene();
}
void AMobaGame::Ui(const TCHAR* N, float V) { if (!bMute) if (USoundBase* S = Sound(N)) UGameplayStatics::PlaySound2D(this, S, V * Loud(FCString::Strcmp(N, TEXT("Ambient")) ? VolUi : VolFx)); }
void AMobaGame::Shake(const FVector& P, float X)
{
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (AMobaCamera* C = Cast<AMobaCamera>(PC->GetPawn())) C->Trauma = FMath::Min(1.f, C->Trauma + X * FMath::Clamp(1.3f - FVector::Dist2D(P, C->Focus) / 1800, 0.f, 1.f));
}
/** what flies about when something of this colour bursts: chips of stone, sparks, drops, leaves, petals, feathers */
static const TCHAR* BitOf(const FLinearColor& C, bool& bLit)
{
	const float Hi = C.GetMax(), Lo = C.GetMin(); bLit = false;
	if (Hi < .6f && C.R >= C.G && C.G >= C.B) { bLit = true; return TEXT("Chip"); }
	if (C.B >= Hi) return C.R > C.G ? (C.R > .55f ? TEXT("Drop") : TEXT("Plume")) : TEXT("Spark");
	if (C.G >= Hi) return C.B < .15f && C.R > .3f ? TEXT("Drop") : TEXT("Leaf");
	if (C.G < .2f) return TEXT("Drop");
	return C.B > .6f && Lo > .4f && C.G < .6f ? TEXT("Petal") : TEXT("Spark");
}
void AMobaGame::Burst(const FVector& P, FLinearColor C, int32 N, float Speed, float Size, float Life, float Up, bool bBall)
{
	if (!Near(P)) return;
	AMobaBurst* B = GetWorld()->SpawnActor<AMobaBurst>(P, FRotator::ZeroRotator); if (!B) return;
	bool bLit = false; const TCHAR* Bit = bBall ? nullptr : BitOf(C, bLit); UStaticMesh* Sm = Bit ? FxMesh(Bit) : nullptr; if (Sm) Size *= 1.7f;
	B->Life = Life; B->Mesh->SetStaticMesh(Sm ? Sm : LoadObject<UStaticMesh>(nullptr, bBall ? Ball : Cube)); UMaterialInstanceDynamic* M = B->Mesh->CreateDynamicMaterialInstance(0, LoadObject<UMaterialInterface>(nullptr, bLit ? TEXT("/Game/Materials/M_Bit.M_Bit") : TEXT("/Game/Materials/M_Shot.M_Shot"))); M->SetVectorParameterValue("Color", bLit ? C : C * .5f);
	for (int32 i = 0; i < N; ++i)
	{
		FVector V = FMath::VRand(); V.Z = FMath::Abs(V.Z) * Up + Up * .4f; AMobaBurst::FBit Q{FVector::ZeroVector, V * Speed * FMath::FRandRange(.5f, 1.2f), FRotator(FMath::FRand() * 360, FMath::FRand() * 360, 0), FRotator(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 0), Size * FMath::FRandRange(.5f, 1.3f) / 100};
		B->Bits.Add(Q); B->Mesh->AddInstance(FTransform(Q.R, Q.P, FVector(Q.S)));
	}
}
AMobaFx* AMobaGame::Effect(int32 Mode, const FVector& P, const TCHAR* Mesh, const TCHAR* Mat, FLinearColor C, FVector Scale, float Life, FRotator R)
{
	if (!Near(P) && Life < 1e6f) return nullptr;
	AMobaFx* F = GetWorld()->SpawnActor<AMobaFx>(P, R); if (!F) return nullptr;
	F->Mode = Mode; F->Life = Life; F->Base = Scale; F->Look(Mesh, *FString::Printf(TEXT("/Game/Materials/%s.%s"), Mat, Mat), C, Scale); return F;
}
AMobaFx* AMobaGame::Model(const TCHAR* Name, int32 Mode, const FVector& P, float Scale, float Life, FRotator R, const TCHAR* Mat, FLinearColor C)
{
	if (!Near(P)) return nullptr; AMobaFx* F = GetWorld()->SpawnActor<AMobaFx>(P, R); if (!F) return nullptr;
	F->Mode = Mode; F->Life = Life; F->Home = P; F->Base = FVector(Scale); if (!F->Wear(Name, Mat, C, Mode == 7 ? .01f : Scale)) { F->Destroy(); return nullptr; }
	return F;
}
void AMobaGame::Crown(const TCHAR* Name, const FVector& P, float R, int32 N, float Scale, float Life, const TCHAR* Mat, FLinearColor C)
{
	const float A0 = FMath::FRand() * 360;
	for (int32 i = 0; i < N; ++i)
	{
		const float A = A0 + 360.f * i / N + FMath::FRandRange(-9.f, 9.f); const FVector D = FRotator(0, A, 0).Vector(); const FVector Q = FMobaMap::Ground(FVector2D(P + D * R * FMath::FRandRange(.88f, 1.08f)));
		if (AMobaFx* F = Model(Name, 7, Q, Scale * FMath::FRandRange(.8f, 1.2f), Life * FMath::FRandRange(.9f, 1.1f), FRotationMatrix::MakeFromXZ(FRotator(0, FMath::FRand() * 360, 0).Vector(), FVector(D.X * .32f, D.Y * .32f, 1)).Rotator(), Mat, C)) F->Age = -.03f * (i % 4);
	}
}
void AMobaGame::Orbit(AMobaUnit* U, const TCHAR* Name, int32 N, float R, float H, float Scale, float Life, float Spin, const TCHAR* Mat, FLinearColor C, float Pitch)
{
	for (int32 i = 0; i < N; ++i) if (AMobaFx* F = Model(Name, 8, U->GetActorLocation(), Scale, Life, FRotator(Pitch, 0, 0), Mat, C)) { F->From = U; F->Size = R; F->High = H; F->Spin = Spin; F->Turn = 360.f * i / N; F->Tick(0); }
}
void AMobaGame::Above(AMobaUnit* U, const TCHAR* Name, float H, float Scale, float Life, const TCHAR* Mat, FLinearColor C) { if (AMobaFx* F = Model(Name, 10, U->GetActorLocation() + FVector(0, 0, H), Scale, Life, FRotator(0, 180, 0), Mat, C)) { F->From = U; F->High = H; } }
void AMobaGame::Push(const TCHAR* Name, const FVector& P, const FVector& Dir, float Range, float Scale, float Life, const TCHAR* Mat, FLinearColor C) { if (AMobaFx* F = Model(Name, 11, P, Scale, Life, Dir.Rotation(), Mat, C)) { F->Dir = Dir; F->Speed = Range / Life; } }
void AMobaGame::Slash(AMobaUnit* U, float R, FLinearColor C, float Arc, float Spin, float Life)
{
	if (AMobaFx* F = Effect(3, U->GetActorLocation() + FVector(0, 0, Def(U->Kind).Height * .5f), Plane, TEXT("M_Slash"), C, FVector(R / 50, R / 50, 1), Life, U->GetActorRotation())) { F->Mat->SetScalarParameterValue("Arc", Arc); F->From = U; F->Spin = Spin; }
}
void AMobaGame::StartMatch_()
{
	if (Phase != EPhase::Select || !HasAuthority()) return;
	Phase = EPhase::Play; WaveT = FirstWave;
	// five a side, one hero per role: people first, in the order they came, then bots. The place in the team is the role
	EKind Kinds[10]; AMobaSeat* Seat[10] = {}; TSet<EKind> Used[2]; static const int32 Lane[5] = {2, 1, 0, 0, 2}; int32 Forced = -1; if (bAuto) FParse::Value(FCommandLine::Get(), TEXT("MobaHero="), Forced); if (FParse::Param(FCommandLine::Get(), TEXT("MobaHunter"))) Forced = 1;
	auto Pick = [&](int32 T, int32 R) { TArray<EKind> L; for (int32 k = 0; k < HeroNum; ++k) if (RoleOf(EKind(k)) == R && !Used[T].Contains(EKind(k))) L.Add(EKind(k)); if (!L.Num()) for (int32 k = 0; k < HeroNum; ++k) if (!Used[T].Contains(EKind(k))) L.Add(EKind(k)); return L[FMath::RandRange(0, L.Num() - 1)]; };
	for (APlayerState* P : PlayerArray) if (AMobaSeat* S = Cast<AMobaSeat>(P))
	{
		if (bAuto && Forced < 0) { S->Part = FMath::RandRange(0, 4); S->Hero = uint8(Pick(0, S->Part)); }   // bots alone: nobody has a favourite
		if (Forced >= 0 && Forced < HeroNum) { S->Hero = Forced; S->Part = RoleOf(EKind(Forced)); } int32 T = S->Side & 1, N[2] = {0, 0}; for (int32 i = 0; i < 10; ++i) N[i / 5] += Seat[i] != nullptr; if (N[T] >= 5) T = 1 - T; if (N[T] >= 5) break;
		int32 R = S->Part % 5; while (Seat[T * 5 + R]) R = (R + 1) % 5; EKind K = EKind(S->Hero % HeroNum); if (Used[T].Contains(K)) K = Pick(T, R); Used[T].Add(K); S->Side = T; S->Part = R; S->Hero = uint8(K); S->Slot = T * 5 + R; Seat[S->Slot] = S; Kinds[S->Slot] = K;
	}
	for (int32 i = 0; i < 10; ++i) if (!Seat[i]) { Kinds[i] = Pick(i / 5, i % 5); Used[i / 5].Add(Kinds[i]); }
	for (int32 i = 0; i < 10; ++i)
	{
		const float S = i < 5 ? 1 : -1; const FVector2D P = FMobaMap::Home(S) + FVector2D((i % 5 - 2) * 110, (i % 5 - 2) * 110 * 1.f) * .8f;
		AMobaUnit* H = Spawn(Kinds[i], ETeam(i / 5), FVector(P, 0)); H->Gold = 250; H->bBot = !Seat[i] || bAuto; H->Who = Seat[i] && !bAuto ? Seat[i]->GetPlayerName() : FString(); H->Duty = Lane[i % 5]; H->Part = i % 5; H->Style = FMath::RandRange(0, 2); Heroes[i] = H;
	}
	NewCart(0); NewCart(1);
	Camps.SetNum(FMobaMap::CampNum()); static const bool bEarly = FParse::Param(FCommandLine::Get(), TEXT("MobaNet")); for (FCamp& C : Camps) C.T = bEarly ? 20 : ForestOpens;   // the network test cannot wait five minutes
	BossPit = FMath::RandRange(0, 1); Say(TEXT("Крипы выйдут через 10 секунд"));
}
bool AMobaGame::Near(const FVector& P) const
{
	if (!FApp::CanEverRender()) return false;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController(); const AMobaCamera* C = PC ? Cast<AMobaCamera>(PC->GetPawn()) : nullptr; if (!C) return true;
	if (FVector::Dist2D(P, C->Focus) > C->Zoom * 1.35f) return false;
	if (Fog.Num() && Phase == EPhase::Play) { const FVector2D U = FMobaMap::ToMap(P) * FogN; const int32 I = FMath::Clamp(int32(U.X), 0, FogN - 1), J = FMath::Clamp(int32(U.Y), 0, FogN - 1); return Fog[J * FogN + I] > .35f; }
	return true;
}
bool AMobaGame::Sees(ETeam T, const AMobaUnit* U) const { static const bool bTour = FParse::Param(FCommandLine::Get(), TEXT("MobaTour")); return bTour || T == ETeam::Neutral || U->Team == T || U->IsBuilding() || (T != ETeam::Neutral && U->Seen[int32(T)]); }
/** who sees whom, and the fog picture for the player's side */
void AMobaGame::TickSight(float Dt)
{
	if ((SightT -= Dt) > 0) return; SightT = .15f;
	auto Range = [this](const AMobaUnit* U) { return U->IsHero() ? (U->Team != ETeam::Neutral && NightT[int32(U->Team)] > 0 ? 600.f : 1450.f) : U->IsBuilding() ? 1300.f : 900.f; };
	for (AMobaUnit* U : Units)
	{
		if (!U) continue; U->Seen[0] = U->Team == ETeam::Blue; U->Seen[1] = U->Team == ETeam::Red; if (U->IsBuilding()) { U->Seen[0] = U->Seen[1] = true; continue; }
		const FVector L = U->GetActorLocation(); const bool bHid = U->HideT > 0;
		Around(L, 1450, [&](AMobaUnit* V) { if (V->Team == ETeam::Neutral || V->Team == U->Team || (!V->IsBuilding() && L.Z - V->GetActorLocation().Z > 75)) return; bool& See = U->Seen[int32(V->Team)]; if (!See && (bHid ? V->Kind == EKind::Tower && FVector::Dist2D(L, V->GetActorLocation()) < 700 : FVector::DistSquared2D(L, V->GetActorLocation()) < FMath::Square(Range(V)))) See = true; });
		for (AMobaThing* H : Things) if (H && H->Sight() > 0 && H->Team != U->Team && H->Team != ETeam::Neutral && !bHid && FVector::Dist2D(L, H->GetActorLocation()) < H->Sight() && (H->Type == EThing::Owl || L.Z - H->GetActorLocation().Z < 75)) U->Seen[int32(H->Team)] = true;
		if (U->MarkT > 0 && U->Team != ETeam::Neutral) U->Seen[1 - int32(U->Team)] = true;
		for (int32 t = 0; t < 2; ++t) if (U->Seen[t]) U->LastSeenT[t] = Clock;
	}
	// wards and traps: their own side, a hero with the seeing stone, or an owl
	for (AMobaThing* H : Things) if (H) for (int32 t = 0; t < 2; ++t) { bool bSee = int32(H->Team) == t; if (!bSee) for (const AMobaUnit* V : Heroes) bSee |= V && V->Alive() && int32(V->Team) == t && V->SeerT > 0 && FVector::Dist2D(V->GetActorLocation(), H->GetActorLocation()) < 850; if (!bSee) for (const AMobaThing* O : Things) bSee |= O && O->Type == EThing::Owl && int32(O->Team) == t && FVector::Dist2D(O->GetActorLocation(), H->GetActorLocation()) < O->Radius; H->Shown[t] = bSee; }
	if (!FApp::CanEverRender()) return;
	TArray<float> Now; Now.Init(0, FogN * FogN); const float Px = 2 * FMobaMap::Half / FogN;
	if (!FogH.Num()) { FogH.SetNum(FogN * FogN); for (int32 J = 0; J < FogN; ++J) for (int32 I = 0; I < FogN; ++I) FogH[J * FogN + I] = FMobaMap::FromMap(FVector2D(I + .5, J + .5) / FogN).Z; }
	const ETeam Mine = MyTeam(); auto Light = [&](const FVector& At, float Reach, bool bHigh = false)
	{
		const FVector2D C = FMobaMap::ToMap(At) * FogN; const float R = Reach / Px;
		for (int32 J = FMath::Max(0, int32(C.Y - R)); J <= FMath::Min(FogN - 1, int32(C.Y + R)); ++J) for (int32 I = FMath::Max(0, int32(C.X - R)); I <= FMath::Min(FogN - 1, int32(C.X + R)); ++I) { const float D = FVector2D(I + .5 - C.X, J + .5 - C.Y).Size() / R; float& N = Now[J * FogN + I]; if (!bHigh && FogH[J * FogN + I] - At.Z > 75) continue; N = FMath::Max(N, FMath::Clamp((1 - D) * 4.5f, 0.f, 1.f)); }
	};
	for (AMobaUnit* V : Units) if (V && V->Alive() && V->Team == Mine) Light(V->GetActorLocation(), Range(V), V->IsBuilding()); for (const AMobaThing* H : Things) if (H && H->Team == Mine && H->Sight() > 0) Light(H->GetActorLocation(), H->Sight(), H->Type == EThing::Owl);
	for (int32 i = 0; i < Now.Num(); ++i) { Fog[i] += (Now[i] - Fog[i]) * .35f; const uint8 V = uint8(Fog[i] * 255); FogPix[i * 4] = FogPix[i * 4 + 1] = FogPix[i * 4 + 2] = 0; FogPix[i * 4 + 3] = 255 - V; }
	static FUpdateTextureRegion2D Reg(0, 0, 0, 0, FogN, FogN); uint8* Copy = static_cast<uint8*>(FMemory::Malloc(FogPix.Num())); FMemory::Memcpy(Copy, FogPix.GetData(), FogPix.Num()); FogTex->UpdateTextureRegions(0, 1, &Reg, FogN * 4, 4, Copy, [](uint8* D, const FUpdateTextureRegion2D*) { FMemory::Free(D); });
}
void AMobaGame::TickForest(float Dt)
{
	for (int32 i = 0; i < Camps.Num(); ++i)
	{
		FCamp& C = Camps[i]; bool bAny = false; for (auto& W : C.Who) bAny |= W.IsValid() && W->Alive(); if (bAny) { C.T = 60; continue; }
		if ((C.T -= Dt) > 0) continue; const FVector2D P = FMobaMap::CampAt(i); bool bBusy = false; for (AMobaUnit* H : Heroes) bBusy |= H->Alive() && FVector2D::Distance(FVector2D(H->GetActorLocation()), P) < 500; if (bBusy) { C.T = 4; continue; }
		C.Who.Reset(); const int32 Sz = FMobaMap::CampSize(i); const TArray<EKind> L = Sz == 0 ? TArray<EKind>{EKind::Sprout, EKind::Sprout, EKind::Sprout} : Sz == 1 ? TArray<EKind>{EKind::Golem, EKind::Sprout, EKind::Sprout} : TArray<EKind>{EKind::Golem, EKind::Golem};   // the ancient camp: the same pair, twice as strong
		for (int32 k = 0; k < L.Num(); ++k) { const float A = 2 * PI * k / L.Num() + i; C.Who.Add(Spawn(L[k], ETeam::Neutral, FVector(P + FVector2D(FMath::Cos(A), FMath::Sin(A)) * 120, 0))); if (Sz == 3) { AMobaUnit* U = C.Who.Last().Get(); U->Vet = 1.9f; U->HP = U->MaxHP *= 1.9f; } }
	}
	if (!IsValid(Boss) || !Boss->Alive()) if ((BossT -= Dt) <= 0) { BossPit = 1 - BossPit; ++BossN; Boss = Spawn(EKind::Boss, ETeam::Neutral, FVector(FMobaMap::Pit(BossPit), 0)); BossT = 1e9f; Say(BossPit ? TEXT("Каменный страж проснулся в нижней реке") : TEXT("Каменный страж проснулся в верхней реке")); for (AMobaUnit* H : Heroes) if (AMobaPlayer* PC = PcOf(H)) PC->C_Note(4, Boss->GetActorLocation(), 1); }
}
void AMobaGame::TickTrophy()
{
	if (bTrophyOnGround) for (AMobaUnit* H : Heroes) if (H->Alive() && FVector::Dist2D(H->GetActorLocation(), TrophyAt) < 130)
	{
		TrophyOwner = H; bTrophyOnGround = false; Say(FString::Printf(TEXT("%s: трофей у героя %s"), H->Team == ETeam::Blue ? TEXT("Застава") : TEXT("Дикий Корень"), Def(H->Kind).Title)); return;
	}
}
void AMobaGame::ShowTrophy()
{
	if (!FApp::CanEverRender()) return;
	if (!bTrophyOnGround) { if (TrophyActor) { TrophyActor->Destroy(); TrophyActor = nullptr; Ring(TrophyAt, 260, FLinearColor(1, .5f, .08f), .8f, true); Sfx(TEXT("LevelUp"), TrophyAt); } return; }
	if (!TrophyActor) if (AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(TrophyAt, FRotator::ZeroRotator)) { A->SetMobility(EComponentMobility::Movable); A->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Models/Static/SM_Trophy.SM_Trophy"))); A->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); A->SetActorScale3D(FVector(1.3f)); TrophyActor = A; }
	if (TrophyActor) { TrophyActor->SetActorLocation(TrophyAt + FVector(0, 0, 70 + 14 * FMath::Sin(Clock * 2.4f))); TrophyActor->SetActorRotation(FRotator(0, Clock * 80, 0)); if (Clock - LastTrophy > .5) { LastTrophy = Clock; Burst(TrophyAt + FVector(0, 0, 60), FLinearColor(1, .5f, .08f), 3, 110, 8, .8f, 1.6f); } }
}
/** from minute 28 the creeps of the leading side grow stronger every minute, so even waves cannot stall the match forever */
void AMobaGame::Siege()
{
	++SiegeN; int32 B[2] = {0, 0}; for (AMobaUnit* U : Units) if (U && U->Alive() && U->IsBuilding()) ++B[int32(U->Team)];
	const int32 Lead = B[0] != B[1] ? (B[0] > B[1] ? 0 : 1) : Score[0] != Score[1] ? (Score[0] > Score[1] ? 0 : 1) : SiegeN % 2;
	Might[Lead] += .1f; if (SiegeN == 1) Say(Lead == 0 ? TEXT("Осада: крипы Заставы крепнут") : TEXT("Осада: крипы Дикого Корня крепнут"));
}
void AMobaGame::SpawnWave()
{
	++Wave;
	for (int32 i = 0; i < 2; ++i) for (int32 Ln = 0; Ln < 3; ++Ln)
	{
		const int32 Lost = BarsDown(1 - i, -1); TArray<EKind> L; L.Init(EKind::Shield, WaveExtra[i][0]); for (int32 k = 0; k < 4; ++k) L.Add(EKind::Sword); if (Wave % 5 == 0) { L.Add(EKind::Shield); L.Add(EKind::Banner); }   // every fifth wave is a strong one
		for (int32 k = 0; k < WaveExtra[i][2]; ++k) L.Add(EKind::Banner);
		L.Add(EKind::Mage); L.Add(EKind::Mage); for (int32 k = 0; k < WaveExtra[i][1]; ++k) L.Add(EKind::Archer);
		for (int32 k = 0; k < L.Num(); ++k)
		{
			const float S0 = 1250 - 110 * (k / 3), Len = FMobaMap::LaneLen(Ln), S = i ? Len - S0 : S0; const FVector2D P = FMobaMap::LaneAt(Ln, S), D = (FMobaMap::LaneAt(Ln, S + 60) - FMobaMap::LaneAt(Ln, S - 60)).GetSafeNormal(); const float Off = (k % 3 - 1) * 130;
			AMobaUnit* U = Spawn(L[k], ETeam(i), FVector(FMobaMap::Snap(P + FVector2D(-D.Y, D.X) * Off), 0)); U->Lane = Ln; U->LaneOff = Off;
			// barracks lost by the other side make our creeps there stronger; all six gone, and the giants walk every lane
			if (const float Vt = Lost == 6 ? 2.1f : 1 + .3f * BarsDown(1 - i, Ln); Vt > 1) { U->Vet = Vt; U->HP = U->MaxHP *= Vt; }
		}
	}
}
void AMobaGame::Tick(float Dt)
{
	Super::Tick(Dt); Regrid(); for (float& N : NightT) N = FMath::Max(0.f, N - Dt);
	Watch(); ShowTrophy(); BigT -= Dt; if (Phase == EPhase::Play) DrawFort(Dt); if (Phase == EPhase::Play) Birds(Dt); if (Phase == EPhase::Play) TickSight(Dt);
	if (MapN < 4 && FApp::CanEverRender() && (MapT += Dt) > .8f) { MapT = 0; ++MapN; TakeMapShot(); }
	for (int32 i = Texts.Num() - 1; i >= 0; --i) if ((Texts[i].T += Dt) > 1.1f) Texts.RemoveAt(i);
	if (HasAuthority() && Phase == EPhase::Play)
	{
		Clock += Dt;
		if ((WaveT -= Dt) <= 0) { WaveT += WavePeriod; SpawnWave(); }
		if (Clock > (28 + SiegeN) * 60) Siege();
		for (const auto& [At, News] : {TPair<float, const TCHAR*>(ForestOpens - 30, TEXT("Лес проснётся через 30 секунд")), {ForestOpens, TEXT("Лес проснулся: в лагерях появились монстры")}, {BossWakes - 30, TEXT("Каменный страж скоро проснётся")}}) if (Clock >= At && Clock - Dt < At) Say(News);
		TickForest(Dt); TickTrophy(); TickRunes();
		for (int32 t = 0; t < 2; ++t) { FortT[t] = FMath::Max(0.f, FortT[t] - Dt); FortCool[t] = FMath::Max(0.f, FortCool[t] - Dt); if (CartDead[t] > 0 && (CartDead[t] -= Dt) <= 0) { CartDead[t] = 0; NewCart(t); } }
		for (int32 t = 0; t < 2; ++t) if (Stock[t] < 2 && (StockT[t] += Dt) > 120) { StockT[t] = 0; ++Stock[t]; }
		for (AMobaUnit* H : Heroes)
		{
			if (!H) continue;
			bool bPoor = true; for (const AMobaUnit* V : Heroes) if (V && V != H && V->Team == H->Team && V->Earned < H->Earned) bPoor = false;
			const float Wage = Dt * (bPoor ? 3 : 2); H->Gold += Wage; H->Earned += Wage;   // the poorest of the team gets a little more
			if (!H->Alive() && (H->RespawnT -= Dt) <= 0) H->Respawn();
		}
	}
	if (bAuto) { static const bool bKit = FParse::Param(FCommandLine::Get(), TEXT("MobaKit")); if (bKit && Phase == EPhase::Play) KitTest(Dt); else AutoTest(Dt); }
}
void AMobaGame::Pay(AMobaUnit* H, float Q, const FVector& At, bool bShow) { if (!H) return; H->Gold += Q; H->Earned += Q; if (bShow) if (AMobaPlayer* PC = PcOf(H)) PC->C_Note(0, At, int32(Q)); }
void AMobaGame::Regrid()
{
	for (auto& C : Grid) C.Reset();
	for (AMobaUnit* U : Units) if (U) { const FVector L = U->GetActorLocation(); U->Cell = GridAt(L.Y) * GridN + GridAt(L.X); Grid[U->Cell].Add(U); }
}
void AMobaGame::Trim(EThing T, const AMobaUnit* By, int32 Max, bool bTeam)
{
	TArray<AMobaThing*> L; for (AMobaThing* H : Things) if (H && H->Type == T && (bTeam ? H->Team == By->Team : H->By == By)) L.Add(H); L.Sort([](const AMobaThing& A, const AMobaThing& B) { return A.Age > B.Age; }); for (int32 i = 0; i + Max <= L.Num(); ++i) L[i]->Destroy();
}
/** a bolt from the sky */
void AMobaGame::Zap(const FVector& P, float W)
{
	if (!Near(P)) return; const FLinearColor C(.35f, .7f, 1); for (int32 i = 0; i < 2; ++i) if (AMobaFx* F = Effect(5, P, TEXT("/Game/Models/Fx/SM_Zap.SM_Zap"), TEXT("M_Shot"), i ? FLinearColor(.8f, .92f, 1) : C, FVector(W * (i ? .5f : 1.f), W * (i ? .5f : 1.f), 1), i ? .2f : .3f, FRotator(0, FMath::FRand() * 360, 0))) F->Spin = 0; Burst(P + FVector(0, 0, 40), C, 12, 380, 8, .4f); Sfx(TEXT("Zap"), P, .6f);
}
/** birds leave the trees when a hero runs past; a keen eye notices an ambush */
void AMobaGame::Birds(float Dt)
{
	if (!FApp::CanEverRender() || (BirdT -= Dt) > 0) return; BirdT = .8f;
	for (const AMobaUnit* H : Heroes)
	{
		if (!H || !H->Alive() || H->HideT > 0 || FMath::FRand() > .12f) continue; const FVector2D P = H->Spot() + FMath::RandPointInCircle(420); if (FMobaMap::Walk(P) || FMath::Abs(P.X) > FMobaMap::Half || FMath::Abs(P.Y) > FMobaMap::Half) continue;
		const FVector At = FMobaMap::Ground(P, 330), Away = (At - H->GetActorLocation()).GetSafeNormal2D();
		for (int32 i = 0; i < 6; ++i) if (AMobaFx* B = Effect(6, At + FMath::VRand() * 70, TEXT("/Game/Models/Fx/SM_Bird.SM_Bird"), TEXT("M_Shot"), FLinearColor(.02f, .02f, .025f), FVector(.4f), 3.2f, Away.Rotation())) { B->Dir = (Away + FMath::VRand() * .45f + FVector(0, 0, .55f)).GetSafeNormal(); B->Speed = FMath::FRandRange(420.f, 640.f); B->Spin = FMath::FRand() * 6; }
		Sfx(TEXT("Rain"), At, .18f, .3f); BirdT = 9; return;
	}
}
/** one rune at a time, on either bank of the middle river, every two minutes */
void AMobaGame::TickRunes()
{
	if (Clock < RuneT) return; RuneT += 120; for (AMobaThing* H : TArray<AMobaThing*>(ObjectPtrDecay(Things))) if (H && H->Type == EThing::Rune) H->Destroy();
	static const TCHAR* N[] = {TEXT("Скорости"), TEXT("Ярости"), TEXT("Источника"), TEXT("Тени")}; const uint8 S = FMath::RandRange(0, 3); AMobaThing::PutRune(this, S, FVector(RuneAt(FMath::RandRange(0, 1)), 0)); Say(FString::Printf(TEXT("В реке руна %s"), N[S]));
}
void AMobaGame::OnDeath(AMobaUnit* D, AMobaUnit* K)
{
	const FUnitDef& F = Def(D->Kind); const bool bDeny = K && K->Team == D->Team; const FVector At = D->GetActorLocation();
	// experience goes to every hero of the winning side who is close
	const int32 Win = D->Team == ETeam::Neutral ? (K && K->Team != ETeam::Neutral ? int32(K->Team) : -1) : 1 - int32(D->Team); TArray<AMobaUnit*> Close;
	if (Win >= 0) for (AMobaUnit* H : Heroes) if (H && H->Alive() && int32(H->Team) == Win && FVector::Dist2D(H->GetActorLocation(), At) < 1400) Close.Add(H);
	for (AMobaUnit* H : Close) H->AddXP((F.XP * (D->IsMonster() ? D->Vet : 1) + (D->IsHero() ? D->Level * 30 : 0)) * (bDeny ? .4f : 1.f) * ShareXP(Close.Num()));
	auto Pay = [&](AMobaUnit* H, float Q) { this->Pay(H, Q, At); };
	ShowDeath(D);
	if ((D->IsCreep() || D->IsMonster()) && K && K->IsHero())
	{
		if (bDeny) { ++K->Denies; if (AMobaPlayer* PC = PcOf(K)) PC->C_Note(1, At, 0); }
		else { ++K->LastHits; Pay(K, F.Gold * (D->IsMonster() ? D->Vet : 1)); }
	}
	if (D->Kind == EKind::Boss && Win >= 0)
	{
		for (AMobaUnit* H : Heroes) if (int32(H->Team) == Win) Pay(H, 200);
		BossT = 240; Say(Win == 0 ? TEXT("Застава победила стража и забирает трофей") : TEXT("Дикий Корень победил стража и забирает трофей"));
		if (!TrophyOwner && !bTrophyOnGround) { bTrophyOnGround = true; TrophyAt = At; }
	}
	if (D->IsHero())
	{
		// words for the big moments, and a price on the head of whoever is on a streak
		const int32 Di = Heroes.IndexOfByKey(D), Ki = K && K->IsHero() ? Heroes.IndexOfByKey(K) : -1; const FString Dn = D->Who.IsEmpty() ? FString(F.Title) : D->Who, Kn = Ki >= 0 ? (K->Who.IsEmpty() ? FString(Def(K->Kind).Title) : K->Who) : FString();
		if (Ki >= 0 && Di >= 0 && K->Team != D->Team)
		{
			if (Clock - MultiT[Ki] > 10) Multi[Ki] = 0; MultiT[Ki] = Clock; ++Multi[Ki]; ++Streak[Ki];
			if (!bFirstBlood) { bFirstBlood = true; Say(FString::Printf(TEXT("!Первая кровь: %s"), *Kn)); this->Pay(K, 100, At); }
			else if (Multi[Ki] == 2) Say(FString::Printf(TEXT("!Двойное убийство: %s"), *Kn)); else if (Multi[Ki] == 3) Say(FString::Printf(TEXT("!Тройное убийство: %s"), *Kn)); else if (Multi[Ki] > 3) Say(FString::Printf(TEXT("!%s неудержим"), *Kn));
			else if (Streak[Di] >= 3) Say(FString::Printf(TEXT("!%s прерывает серию: %s"), *Kn, *Dn)); if (Streak[Di] >= 3) this->Pay(K, Streak[Di] >= 5 ? 200 : 100, At);
		}
		if (Di >= 0) Streak[Di] = 0;
		++D->Deaths; D->RespawnT = 6 + D->Level * 2.2f; if (Win >= 0) ++Score[Win];
		AMobaUnit* By = K && K->IsHero() ? K : Close.Num() ? Close[0] : nullptr; if (By) { ++By->Kills; Pay(By, 180 + D->Level * 20); } for (AMobaUnit* H : Close) if (H != By) Pay(H, 70 + D->Level * 5);
		auto Name = [](const AMobaUnit* U) { const TCHAR* T = Def(U->Kind).Title; return U->Who.IsEmpty() ? FString::Printf(TEXT("%s %s"), T, U->Team == ETeam::Blue ? TEXT("Заставы") : TEXT("Корня")) : FString::Printf(TEXT("%s (%s)"), *U->Who, T); };
		Say(By ? FString::Printf(TEXT("%s убивает: %s"), *Name(By), *Name(D)) : FString::Printf(TEXT("%s погибает"), *Name(D)));
		if (TrophyOwner == D) { TrophyOwner = nullptr; bTrophyOnGround = true; TrophyAt = At; Say(TEXT("Трофей выпал!")); for (AMobaUnit* H : Heroes) if (AMobaPlayer* PC = PcOf(H)) PC->C_Note(4, At, 0); }
	}
	if (D->Kind == EKind::Tower)
	{
		for (AMobaUnit* H : Heroes) if (H && int32(H->Team) == Win) Pay(H, H == K ? 220 : 110); Might[Win] += .02f;
		static const TCHAR* Ln[] = {TEXT("верхней"), TEXT("средней"), TEXT("нижней")}; if (D->Lane < 0) Say(FString::Printf(TEXT("%s: башня у трона разрушена"), D->Team == ETeam::Blue ? TEXT("Застава") : TEXT("Дикий Корень"))); else Say(FString::Printf(TEXT("%s: башня на %s линии разрушена"), D->Team == ETeam::Blue ? TEXT("Застава") : TEXT("Дикий Корень"), Ln[FMath::Clamp(D->Lane, 0, 2)]));
	}
	if (D->Kind == EKind::Barrack)
	{
		for (AMobaUnit* H : Heroes) if (H && int32(H->Team) == Win) Pay(H, H == K ? 160 : 80); const int32 Lost = BarsDown(int32(D->Team), -1);
		Say(Lost == 6 ? FString::Printf(TEXT("!%s: пали все казармы, идут мега-крипы"), D->Team == ETeam::Blue ? TEXT("Застава") : TEXT("Дикий Корень")) : FString::Printf(TEXT("%s: казарма разрушена, вражеские крипы на этой линии сильнее"), D->Team == ETeam::Blue ? TEXT("Застава") : TEXT("Дикий Корень")));
	}
	if (D->Kind == EKind::Caravan)
	{
		const int32 t = int32(D->Team); Carts[t] = nullptr; CartDead[t] = 120; for (AMobaUnit* H : Heroes) if (H && H->Team == D->Team) for (uint8& On : H->CrateOn) On = 0;   // the goods return to the base
		if (K && K->IsHero() && K->Team != D->Team) Pay(K, F.Gold); Say(FString::Printf(TEXT("%s: Караван разграблен, новый выйдет через 2 минуты"), t ? TEXT("Дикий Корень") : TEXT("Застава")));
	}
	if (D->Kind == EKind::Throne) { Phase = EPhase::Over; Winner = D->Team == ETeam::Blue ? ETeam::Red : ETeam::Blue; }
}
/** what a death looks and sounds like, on whichever machine */
void AMobaGame::ShowDeath(AMobaUnit* D)
{
	const FVector At = D->GetActorLocation(); if (D->IsHero()) { Sfx(TEXT("Death"), At); Shake(At, .35f); } else if (!D->IsBuilding()) { if (Near(At)) { Sfx(TEXT("CreepDeath"), At, .5f, D->IsMonster() ? .02f : .08f); if (FMath::FRand() < .5f) Effect(3, FMobaMap::Ground(FVector2D(At), 3), TEXT("/Engine/BasicShapes/Plane.Plane"), TEXT("M_Crack"), FLinearColor(.02f, .015f, .01f), FVector(FMath::FRandRange(1.f, 1.9f), FMath::FRandRange(1.f, 1.9f), 1), 22, FRotator(0, FMath::FRand() * 360, 0)); } }   // the ground remembers the fight for a while
	else { Sfx(TEXT("TowerFall"), At, 1.3f); Shake(At, .9f); Ring(At, 500, FLinearColor(1, .6f, .2f), 1, true); Burst(At + FVector(0, 0, 200), FLinearColor(.45f, .38f, .32f), 60, 750, 42, 1.4f, 1.1f); Burst(At + FVector(0, 0, 420), D->Team == ETeam::Blue ? FLinearColor(.1f, .8f, 1) : FLinearColor(1, .3f, .08f), 24, 620, 20, 1.1f); }
}
void AMobaGame::Ring(const FVector& P, float R, FLinearColor C, float Life, bool bFill)
{
	if (!Near(P)) return;
	AMobaFx* F = GetWorld()->SpawnActor<AMobaFx>(P + FVector(0, 0, 6), FRotator::ZeroRotator); if (!F) return;
	F->Life = Life; F->Size = R / 50; F->Look(TEXT("/Engine/BasicShapes/Plane.Plane"), TEXT("/Game/Materials/M_Ring.M_Ring"), C, FVector(.1f)); F->Mat->SetScalarParameterValue("Fill", bFill ? .35f : 0.f);
}
void AMobaGame::Shot(AMobaUnit* From, FVector P, AMobaUnit* At, float Dmg, FLinearColor C, float Speed)
{
	AMobaFx* F = GetWorld()->SpawnActor<AMobaFx>(P, FRotator::ZeroRotator); if (!F) return;
	const bool bArrow = From->Kind == EKind::Hunter || From->Kind == EKind::Nochnitsa || From->Kind == EKind::Archer;
	F->Mode = 1; F->From = From; F->At = At; F->Dmg = Dmg; F->Speed = Speed; F->Life = 6;
	const EKind K = From->Kind; const bool bOwn = bArrow || K == EKind::Tower; const float S = K == EKind::Tower ? .55f : bArrow ? (From->IsHero() ? 1.1f : .8f) : .34f; F->bRoll = !bArrow;
	if (F->Wear(bArrow ? TEXT("Arrow") : K == EKind::Tower ? TEXT("Crystal") : K == EKind::Top ? TEXT("Drop") : K == EKind::Travnitsa ? TEXT("Petal") : TEXT("Orb"), bOwn && bArrow ? nullptr : TEXT("M_Shot"), C, S)) return;
	F->Look(bArrow ? TEXT("/Engine/BasicShapes/Cube.Cube") : TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Game/Materials/M_Shot.M_Shot"), C, bArrow ? FVector(.8f, .05f, .05f) : FVector(From->Kind == EKind::Tower ? .42f : .26f));
}
AMobaFx* AMobaGame::Bolt(AMobaUnit* From, FVector P, FVector Dir, float Range, float Width, float Dmg, FLinearColor C)
{
	AMobaFx* F = GetWorld()->SpawnActor<AMobaFx>(P, Dir.Rotation()); if (!F) return nullptr;
	F->Mode = 2; F->From = From; F->Dir = Dir; F->Left = Range; F->Width = Width; F->Dmg = Dmg; F->Speed = 2200; F->Life = 5;
	const EKind K = From->Kind; F->bRoll = K == EKind::Valun; F->Color = C;
	if (K == EKind::Travnitsa) F->SetActorHiddenInGame(true);   // roots come out of the ground along its way instead
	else if (!F->Wear(K == EKind::Lovchiy ? TEXT("Hook") : K == EKind::Valun ? TEXT("Boulder") : K == EKind::Gromnitsa ? TEXT("Volt") : TEXT("Arrow"), K == EKind::Gromnitsa ? TEXT("M_Shot") : nullptr, C, K == EKind::Hunter ? 2.4f : K == EKind::Valun ? .9f : 1.1f)) F->Look(TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Game/Materials/M_Shot.M_Shot"), C, FVector(1.7f, .11f, .11f));
	if (K == EKind::Lovchiy) if (AMobaFx* Rp = Model(TEXT("Rope"), 9, P, .05f, 3)) { Rp->From = From; Rp->Head = F; }
	Bolts.RemoveAll([](const TWeakObjectPtr<AMobaFx>& W) { return !W.IsValid(); }); Bolts.Add(F); return F;
}
/** after the skills: every item that can be pressed, goods by caravan, the journey home, and the order in which a base falls */
void AMobaGame::RuleTest()
{
	auto Say_ = [](const FString& N, bool b) { UE_LOG(LogMoba, Display, TEXT("MOBA TICK rule %s %s"), *N, b ? TEXT("OK") : TEXT("FAIL")); };
	for (auto& U : KitU) if (IsValid(U)) U->Destroy(); for (auto& H : Heroes) H = nullptr; const FVector From = FMobaMap::Ground(FMobaMap::LaneAt(1, FMobaMap::LaneLen(1) * .44f)), D = (FVector(FMobaMap::Base(-1), 0) - From).GetSafeNormal2D();
	for (int32 I = 0; I < ItemNum; ++I)
	{
		if (!IsUsedUp(I) && (Item(I).Cool <= 0 || I == Spark2)) continue;
		AMobaUnit *A = Spawn(EKind::Captain, ETeam::Blue, From), *F = Spawn(EKind::Lekar, ETeam::Blue, From - D * 160), *E = Spawn(EKind::Hunter, ETeam::Red, From + D * 220), *C = Spawn(EKind::Sword, ETeam::Red, From + D * 400); Heroes[0] = A; Heroes[1] = F; Heroes[5] = E; Regrid();
		E->Seen[0] = C->Seen[0] = true; A->HP = A->MaxHP * .5f; F->HP = F->MaxHP * .4f; A->Mana = 10; A->Cool[0] = 9; A->Bag[0] = I + 1; A->Num[0] = 1; A->Recalc(); const FVector P0 = A->GetActorLocation(); const float Hp0 = E->HP, Hf = F->HP, G0 = A->Gold; const FVector To = I == Greed ? C->GetActorLocation() : I == Shroud ? F->GetActorLocation() : E->GetActorLocation();
		if (I == Shroud) F->StunT = 2; const int32 Th = Things.Num(); const bool bUsed = A->Use(0, To); bool b = bUsed;
		switch (I)
		{
			case Smoke: b &= A->HideT > 0 && F->HideT > 0; break; case WatchBoots: case Fang: b &= FVector::Dist2D(P0, A->GetActorLocation()) > 100; break; case UnionFlag: b &= A->Shield > 0 && F->Shield > 0; break; case Greed: b &= !C->Alive() && A->Gold > G0 + 140; break;
			case Shroud: b &= F->Shield > 0 && F->StunT <= 0; break; case Cross: b &= F->HP > Hf + 200; break; case Cradle: b &= E->StasisT > 0 && !E->Vulnerable(); break; case WindStaff: b &= E->PullT > 0; break; case MistCloak: b &= A->HideT > 0; break; case Drum: b &= A->HasteT > 0 && F->FuryT > 0; break;
			case Claw: b &= E->SlowT > 0 && E->HP < Hp0; break; case Will: b &= A->WillT > 0 && !A->Free(); break; case Spikes_: b &= A->SpikeT > 0; break; case SilentEye: b &= E->SilenceT > 0; break; case SunStaff: b &= E->HP < Hp0 - 200; break; case Sands: b &= A->Cool[0] <= 0; break; case WardStone: b &= Things.Num() > Th; break; default: break;
		}
		if (I >= WatchBoots) b &= A->BagCool[0] > 0 || I == WatchBoots; Say_(FString::Printf(TEXT("item %d %s"), I, Item(I).Title), b); for (AMobaUnit* U : {A, F, E, C}) U->Destroy();
	}
	AMobaUnit* A = Spawn(EKind::Captain, ETeam::Blue, From); Heroes[0] = A; Heroes[1] = nullptr; Heroes[5] = nullptr; Regrid(); A->Bag[0] = Spark2 + 1; A->Num[0] = 1; A->Recalc(); AMobaUnit* E = Spawn(EKind::Hunter, ETeam::Red, From + D * 200); Heroes[5] = E;
	A->TakeHit(99999, E); Say_(TEXT("second spark revives once"), A->Alive() && A->BagCool[0] > 200); A->StasisT = 0;
	// far from home: paid now, the part stays promised, the caravan brings the whole
	A->Bag[0] = 5 + 1; A->BagCool[0] = 0; A->Recalc(); A->Gold = 5000; const bool bBought = A->Buy(Reaper); Say_(TEXT("bought far from home, waits at the base"), bBought && A->Crate[0] == Reaper + 1 && A->Bag[0] == 6 && FMath::Abs(A->Gold - 3400) < 1 && A->Reserved() == 1 && A->Refuse(Reaper) != nullptr);
	A->CrateOn[0] = 1; Say_(TEXT("the caravan hands it over, the part is used"), A->Receive(0) && A->Find(Reaper) >= 0 && A->Find(5) < 0 && !A->Crate[0]);
	A->TpCool = 0; Say_(TEXT("journey home starts, once"), A->Teleport(A->Home()) && A->ChannelT > 2.9f && !A->Teleport(A->Home()) && FVector::Dist2D(A->TeleTo, A->Home()) < 1700);
	// a siege: nothing falls without creeps, and nothing out of turn
	auto Find_ = [&](EKind K, int32 Ln, int32 Tr) { AMobaUnit* B = nullptr; for (AMobaUnit* U : Units) if (U && U->Alive() && U->Kind == K && U->Team == ETeam::Red && U->Lane == Ln && (Tr < 0 || U->Tier == Tr)) B = U; return B; };
	AMobaUnit *T1 = Find_(EKind::Tower, 1, 0), *T2 = Find_(EKind::Tower, 1, 1), *T4 = Find_(EKind::Tower, -1, 4), *Th = Find_(EKind::Throne, -1, -1), *Br = Find_(EKind::Barrack, 1, -1); if (!T1 || !T2 || !T4 || !Th || !Br) { Say_(TEXT("all kinds of buildings stand"), false); return; }
	const float Was = T1->HP; T1->TakeHit(100, A); const bool bNo = T1->HP == Was; AMobaUnit* Cr = Spawn(EKind::Sword, ETeam::Blue, T1->GetActorLocation() + FVector(-300, 300, 0)); Regrid(); T1->TakeHit(100, A); Say_(TEXT("a hero alone does not scratch a tower, with a creep he does"), bNo && T1->HP < Was);
	Say_(TEXT("order of the siege"), T1->Vulnerable() && !T2->Vulnerable() && !Br->Vulnerable() && !T4->Vulnerable() && !Th->Vulnerable());
	Fort(ETeam::Red); Say_(TEXT("the fortress protects"), !T1->Vulnerable() && !Fort(ETeam::Red)); FortT[1] = 0;
	for (int32 k = 0; k < 3; ++k) if (AMobaUnit* U = Find_(EKind::Tower, 1, k)) U->TakeHit(99999, nullptr); const bool bBars = Br->Vulnerable() && !T4->Vulnerable(); for (int32 k = 0; k < 2; ++k) if (AMobaUnit* U = Find_(EKind::Barrack, 1, -1)) U->TakeHit(99999, nullptr);
	const bool bPair = T4->Vulnerable() && !Th->Vulnerable() && BarsDown(1, 1) == 2; for (int32 k = 0; k < 2; ++k) if (AMobaUnit* U = Find_(EKind::Tower, -1, 4)) U->TakeHit(99999, nullptr); Say_(TEXT("barracks, then the pair, then the throne"), bBars && bPair && Th->Vulnerable());
	// high ground
	const FVector Top = FMobaMap::Ground(FMobaMap::Base(1)), Low = FMobaMap::Ground(FMobaMap::LaneAt(1, 2700)); Say_(FString::Printf(TEXT("the base stands %.0f above the lane"), Top.Z - Low.Z), Top.Z - Low.Z > 100);
}
/** -MobaKit: every skill of the newer heroes is cast once at a dummy with a wounded ally near; logs what it did and photographs it with -MobaShots */
void AMobaGame::KitTest(float Dt)
{
	// 1 enemy hurt, 2 enemy held, slowed, cursed or silenced, 4 ally or self helped, 8 something on the ground, 16 moved
	static const uint8 Want[10][4] = {{3, 3, 4, 1}, {1, 3, 16, 1}, {1, 3, 16, 9}, {3, 8, 4, 2}, {4, 11, 4, 4}, {17, 1, 4, 4}, {9, 2, 4, 11}, {3, 4, 3, 3}, {19, 3, 8, 4}, {3, 4, 8, 12}};
	if (KitN < 0) { for (AMobaUnit* U : TArray<AMobaUnit*>(ObjectPtrDecay(Units))) if (!U->IsBuilding()) U->Destroy(); for (auto& H : Heroes) H = nullptr; WaveT = 1e9f; RuneT = 1e9f; Camps.Reset(); KitN = 0; KitT = 99; }
	const int32 K = KitN / 4, S = KitN % 4; if (K >= 10) { RuleTest(); FPlatformMisc::RequestExit(false); return; }
	static FVector From; static int32 Things0; const float Was = KitT; KitT += Dt;
	if (Was >= 99)
	{
		for (auto& U : KitU) if (IsValid(U)) U->Destroy(); for (AMobaThing* H : TArray<AMobaThing*>(ObjectPtrDecay(Things))) H->Destroy(); NightT[0] = NightT[1] = 0;
		From = FVector(FMobaMap::LaneAt(1, FMobaMap::LaneLen(1) * .44f), 0); const FVector D = (FVector(FMobaMap::LaneAt(1, FMobaMap::LaneLen(1) * .44f + 200), 0) - From).GetSafeNormal2D(); const EKind Who = EKind(K); const bool bClose = (Who == EKind::Valun && S == 2) || (Who == EKind::Captain && (S == 0 || S == 3));
		KitU[0] = Spawn(Who, ETeam::Blue, From); KitU[1] = Spawn(EKind::Captain, ETeam::Red, From + D * (bClose ? 130 : 300)); KitU[2] = Spawn(EKind::Hunter, ETeam::Blue, From - D * 170); for (int32 i = 0; i < 3; ++i) Heroes[i == 1 ? 5 : i] = KitU[i]; KitT = -.4f; KitGot = 0;
		KitU[0]->Points = 40; KitU[0]->Level = 18; for (int32 i = 0; i < 4; ++i) while (KitU[0]->Learn(i)) {} KitU[0]->Mana = KitU[0]->MaxMana = 2000; if (AMobaCamera* C = Cast<AMobaCamera>(GetWorld()->GetFirstPlayerController()->GetPawn())) { C->bTour = true; C->Center(From + D * 150, true); C->Want = 1300; } return;
	}
	AMobaUnit *A = KitU[0], *E = KitU[1], *F = KitU[2]; if (Was < 0) { if (KitT >= 0) { E->HP = E->MaxHP; A->HP = A->MaxHP * .7f; F->HP = F->MaxHP * .5f; if (S == 1 && A->Kind == EKind::Rubaka) A->OrderAttack(E); From = A->GetActorLocation(); Things0 = Things.Num(); const bool bAlly = (Want[K][S] & 4) && !(Want[K][S] & 1); if (!A->Cast(S, bAlly ? F->GetActorLocation() : E->GetActorLocation())) KitGot = 128; if (S == 1 && A->Kind == EKind::Rubaka) A->OrderAttack(E); if (S == 2 && A->Kind == EKind::Travnitsa) KitT = 0; } return; }
	if (E->HP < E->MaxHP - 8) KitGot |= 1; if (E->StunT > 0 || E->SlowT > 0 || E->RootT > 0 || E->SilenceT > 0 || E->VulnT > 0 || E->MarkT > 0) KitGot |= 2; if (Things.Num() > Things0) KitGot |= 8; if (FVector::Dist2D(From, A->GetActorLocation()) > 90) KitGot |= 16;
	for (AMobaUnit* U : {A, F}) if (U->HasteT > 0 || U->Shield > 0 || U->GuardT > 0 || U->EvadeT > 0 || U->HideT > 0 || U->DeathlessT > 0 || U->RageT > 0 || (U == F && U->HP > U->MaxHP * .56f)) KitGot |= 4;
	static const bool bShots = FParse::Param(FCommandLine::Get(), TEXT("MobaShots")); static const float At[] = {.45f, .7f, 1.f, 1.5f}; for (int32 i = 0; i < 4; ++i) if (Was < At[i] && KitT >= At[i] && bShots) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("kit_%s_%d%c.png"), Def(A->Kind).Asset, S, TEXT('a') + i), true, false);
	if (KitT > 2.4f) { UE_LOG(LogMoba, Display, TEXT("MOBA TICK kit %s %d %s: did %d, wanted %d %s"), Def(A->Kind).Asset, S, Ability(A->Kind, S).Title, KitGot, Want[K][S], (KitGot & Want[K][S]) == Want[K][S] ? TEXT("OK") : TEXT("FAIL")); ++KitN; KitT = 99; }
}
/** -MobaAuto: bots play both heroes, progress goes to the log, the process exits when the match ends */
void AMobaGame::AutoTest(float Dt)
{
	auto Line = [&](const TCHAR* Tag)
	{
		FString S; for (int32 t = 0; t < 2; ++t) { S += t ? TEXT(" | red") : TEXT(" | blue"); for (int32 i = 0; i < 5; ++i) if (AMobaUnit* H = Heroes[t * 5 + i]) S += FString::Printf(TEXT(" %s%d:%d/%d/%d"), *FString(Def(H->Kind).Asset).Left(3), H->Level, H->Kills, H->Deaths, H->LastHits); }
		int32 B[2] = {0, 0}, C[3] = {0, 0, 0}; for (AMobaUnit* U : Units) if (U && U->Alive()) { if (U->IsBuilding()) ++B[int32(U->Team)]; else if (!U->IsHero()) ++C[int32(U->Team)]; }
		UE_LOG(LogMoba, Display, TEXT("MOBA %s t=%.0f ganks %d wave %d score %d-%d buildings %d-%d creeps %d-%d monsters %d boss %d trophy %s%s"), Tag, Clock, Ganks, Wave, Score[0], Score[1], B[0], B[1], C[0], C[1], C[2], BossN, (TrophyOwner != nullptr) ? (TrophyOwner->Team == ETeam::Blue ? TEXT("blue") : TEXT("red")) : bTrophyOnGround ? TEXT("ground") : TEXT("-"), *S);
	};
	if (Phase == EPhase::Play && Clock > Minute * 60) { ++Minute; Line(TEXT("TICK")); }
	// -MobaTour: flies over the sights of the map and photographs them
	if (static const bool bTour = FParse::Param(FCommandLine::Get(), TEXT("MobaTour")); bTour && Clock > 175)
	{
		const FVector2D Spots[] = {FMobaMap::Base(1), FMobaMap::CampAt(1), FMobaMap::Pit(BossPit), FVector2D(-900, 300), FMobaMap::LaneAt(0, FMobaMap::LaneLen(0) / 2), FMobaMap::Base(-1), FMobaMap::CampAt(5), FMobaMap::LaneAt(1, 1700)}; const int32 I = FMath::Min(int32((Clock - 175) / 3), 7); if (Clock > 200) Limit = 1;
		if (AMobaCamera* C = Cast<AMobaCamera>(GetWorld()->GetFirstPlayerController()->GetPawn())) { C->bTour = true; C->Center(FVector(Spots[I], 0), true); C->Want = 2700; }
		if (I == ShotN && Clock > 177 + I * 3) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("tour_%d.png"), ShotN++), true, false);
	}
	const bool bShots = FParse::Param(FCommandLine::Get(), TEXT("MobaShots")); if (SnapT > 0 && (SnapT -= Dt) <= 0 && bShots) FScreenshotRequest::RequestScreenshot(SnapName, true, false);
	if (bShots && Clock > NextShot) { NextShot = Clock + 7; FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("moba_%02d.png"), ShotN++), true, false); }
	if (Phase == EPhase::Over || (Limit > 0 && Clock > Limit))
	{
		Line(Phase == EPhase::Over ? (Winner == ETeam::Blue ? TEXT("END blue wins") : TEXT("END red wins")) : TEXT("END time limit"));
		UE_LOG(LogMoba, Display, TEXT("MOBA TICK average fps %.0f"), GFrameCounter / FMath::Max(1.0, FPlatformTime::Seconds() - StartReal));
		bAuto = false; FPlatformMisc::RequestExit(false);
	}
}

AMobaFx::AMobaFx()
{
	PrimaryActorTick.bCanEverTick = true; Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh"); RootComponent = Mesh;
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
}
void AMobaFx::Look(const TCHAR* M, const TCHAR* Mt, FLinearColor C, FVector Scale)
{
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, M)); Mat = Mesh->CreateDynamicMaterialInstance(0, LoadObject<UMaterialInterface>(nullptr, Mt));
	Color = C; Mat->SetVectorParameterValue("Color", C); SetActorScale3D(Scale);
}
bool AMobaFx::Wear(const TCHAR* Name, const TCHAR* Mt, FLinearColor C, float Scale)
{
	UStaticMesh* S = FxMesh(Name); if (!S) return false;
	Mesh->SetStaticMesh(S); Color = C; SetActorScale3D(FVector(Scale)); UMaterialInterface* M = Mt ? LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materials/%s.%s"), Mt, Mt)) : nullptr;
	for (int32 i = 0; i < Mesh->GetNumMaterials(); ++i) if (UMaterialInstanceDynamic* D = Mesh->CreateDynamicMaterialInstance(i, M ? M : Mesh->GetMaterial(i))) { D->SetVectorParameterValue("Color", C); Mats.Add(D); }
	Mat = Mats.Num() ? Mats[0] : nullptr; Mesh->SetCastShadow(!Mt); return true;
}
void AMobaFx::Fade(float K) { for (UMaterialInstanceDynamic* D : Mats) if (D) D->SetScalarParameterValue("Fade", K); }
void AMobaFx::Tick(float Dt)
{
	Super::Tick(Dt); Age += Dt;
	if (Age > Life) { Destroy(); return; }
	if (Mode >= 7)
	{
		const float Out = FMath::Clamp((Life - Age) / FMath::Min(.35f, Life * .4f), 0.f, 1.f), In = FMath::Clamp(Age / .16f, 0.f, 1.f); AMobaUnit* U = From.Get();
		if (Mode == 7) { const float K = Age <= 0 ? .01f : In < 1 ? FMath::Max(.01f, 1.12f * FMath::Sin(In * 1.9f)) : 1.06f - .06f * FMath::Min(1.f, (Age - .16f) * 8); SetActorScale3D(Base * FVector(.55f + .45f * K, .55f + .45f * K, FMath::Max(.01f, K)) * (Age <= 0 ? .01f : 1.f)); SetActorLocation(Home - FVector(0, 0, (1 - Out) * 90 * Base.Z)); Fade(Out * 1.01f); return; }
		if (Mode == 9) { AMobaFx* H = Head.Get(); if (!U || !H) { Destroy(); return; } const FVector A = U->GetActorLocation() + FVector(0, 0, 110), B = H->GetActorLocation(), D = B - A; SetActorLocationAndRotation(A, D.Rotation()); SetActorScale3D(FVector(FMath::Max(.05f, D.Size() / 100), 1, 1)); return; }
		if ((Mode == 8 || Mode == 10) && (!U || !U->Alive())) { Destroy(); return; }
		Fade(FMath::Min(In, Out) * 1.01f);
		if (Mode == 8) { Turn += Spin * Dt; const FVector D = FRotator(0, Turn, 0).Vector(); SetActorLocationAndRotation(U->GetActorLocation() + D * Size * (.4f + .6f * In) + FVector(0, 0, High + 8 * FMath::Sin(Age * 3 + Turn * .0175f)), FRotator(GetActorRotation().Pitch, Turn, 0)); SetActorScale3D(Base * (.3f + .7f * In)); return; }
		if (Mode == 10) { SetActorLocation(U->GetActorLocation() + FVector(0, 0, High + 10 * FMath::Sin(Age * 3))); if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager) SetActorRotation(FRotator(30, PC->PlayerCameraManager->GetCameraRotation().Yaw + 180, 0)); SetActorScale3D(Base * (.4f + .6f * In)); return; }   // looks at the player
		SetActorLocation(GetActorLocation() + Dir * Speed * Dt * 1.6f * (1 - Age / Life)); return;
	}
	if (Mode == 6)   // a bird: flaps, climbs away and thins out
	{
		SetActorLocation(GetActorLocation() + Dir * Speed * Dt); SetActorRotation(FRotator(0, Dir.Rotation().Yaw, FMath::Sin((Age + Spin) * 26) * 48)); SetActorScale3D(Base * FMath::Clamp((Life - Age) * 1.5f, .05f, 1.f)); return;
	}
	if (Mode >= 3)
	{
		const float K = Age / Life;
		if (Mode == 3 || Mode == 5) { if (From.IsValid()) SetActorLocation(FVector(From->GetActorLocation().X, From->GetActorLocation().Y, GetActorLocation().Z)); AddActorWorldRotation(FRotator(0, Spin * Dt, 0)); }
		if (Mode == 5) SetActorScale3D(Base * FVector(1 - K * .5f, 1 - K * .5f, 1 + K * .4f));
		if (Mode == 4) { FVector L = GetActorLocation() + Dir * Speed * Dt; if (const float Gz = FMobaMap::Height(L.X, L.Y) + 35; L.Z < Gz) { L.Z = Gz; if (Speed > 0) { Speed = 0; Age = FMath::Max(Age, Life - .35f); } } SetActorLocation(L); }
		else Mat->SetScalarParameterValue("Fade", FMath::Min(1.f, (1 - K) * (Life > 2 ? 8 : 1.6f)));
		return;
	}
	if (Mode == 0) { const float K = Age / Life; SetActorScale3D(FVector(Size * FMath::InterpEaseOut(.35f, 1.f, K, 3.f), Size * FMath::InterpEaseOut(.35f, 1.f, K, 3.f), 1)); Mat->SetScalarParameterValue("Fade", 1 - K); return; }
	if (Mode == 1)
	{
		AMobaUnit* U = At.Get(); if (!U || !U->Alive()) { Destroy(); return; }
		const FVector To = U->GetActorLocation() + FVector(0, 0, Def(U->Kind).Height * .55f), D = To - GetActorLocation();
		if (D.Size() <= Speed * Dt + 20) { if (AMobaGame* G = AMobaGame::Of(this)) { G->Burst(GetActorLocation(), Color, 7, 220, 7, .32f, .7f); G->Sfx(!From.IsValid() || From->Kind == EKind::Hunter || From->Kind == EKind::Archer || From->Kind == EKind::Nochnitsa ? TEXT("ArrowHit") : TEXT("MagicHit"), GetActorLocation(), From.IsValid() && From->IsHero() ? .8f : .35f); } U->TakeHit(Dmg, From.Get(), true); Destroy(); return; }
		SetActorLocationAndRotation(GetActorLocation() + D.GetSafeNormal() * Speed * Dt, D.Rotation()); return;
	}
	const FVector A = GetActorLocation(), B = A + Dir * Speed * Dt; SetActorLocation(B);
	AMobaUnit* F = From.Get(); AMobaGame* G = AMobaGame::Of(this); if (!F || !G) { Destroy(); return; }
	for (AMobaUnit* U : TArray<AMobaUnit*>(ObjectPtrDecay(G->Units)))
		if (U && U->Alive() && U->Team != F->Team && !U->IsBuilding() && !Struck.Contains(U) && FMath::PointDistToSegment(U->GetActorLocation() * FVector(1, 1, 0), FVector(A.X, A.Y, 0), FVector(B.X, B.Y, 0)) < Width + Def(U->Kind).Radius) { Struck.Add(U); G->Burst(U->GetActorLocation() + FVector(0, 0, 80), Color, 12, 380, 10, .4f); G->Sfx(TEXT("ArrowHit"), U->GetActorLocation()); G->Shake(U->GetActorLocation(), .12f); if (Tag) F->BoltHit(U, Tag, Dmg); U->TakeHit(Dmg, F); if (bFirst) { Destroy(); return; } }
	if (bRoll) Mesh->AddLocalRotation(FRotator(-720 * Dt, 0, 0));
	if ((TrailT -= Dt) <= 0)
	{
		if (F->Kind == EKind::Travnitsa) { TrailT = .045f; const FVector2D Q = FVector2D(B) + FMath::RandPointInCircle(Width * .4f); G->Model(TEXT("Roots"), 7, FMobaMap::Ground(Q), FMath::FRandRange(.75f, 1.1f), FMath::FRandRange(.8f, 1.2f), FRotator(0, FMath::FRand() * 360, 0)); G->Burst(FMobaMap::Ground(Q), FLinearColor(.4f, .26f, .14f), 3, 220, 9, .5f); }
		else { TrailT = .025f; G->Burst(GetActorLocation(), Color, 2, 45, 9, .35f, .3f); }
	}
	if ((Left -= Speed * Dt) <= 0) Destroy();
}

AMobaBurst::AMobaBurst()
{
	PrimaryActorTick.bCanEverTick = true; Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>("Mesh"); RootComponent = Mesh; Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
}
void AMobaBurst::Tick(float Dt)
{
	Super::Tick(Dt); if ((Age += Dt) > Life) { Destroy(); return; }
	const float K = 1 - FMath::Square(Age / Life), Floor = FMobaMap::Height(GetActorLocation().X, GetActorLocation().Y) + 5 - GetActorLocation().Z;
	for (int32 i = 0; i < Bits.Num(); ++i)
	{
		FBit& B = Bits[i]; B.V.Z -= 1300 * Dt; B.P += B.V * Dt; B.R += B.W * Dt; if (B.P.Z < Floor) { B.P.Z = Floor; B.V *= FVector(.5f, .5f, -.35f); }
		Mesh->UpdateInstanceTransform(i, FTransform(B.R, B.P, FVector(B.S * K)), false, i == Bits.Num() - 1, true);
	}
}
