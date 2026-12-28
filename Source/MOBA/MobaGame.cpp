#include "MobaGame.h"
#include "MobaPlayer.h"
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
void AMobaSeat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const { Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AMobaSeat, Hero); DOREPLIFETIME(AMobaSeat, Side); DOREPLIFETIME(AMobaSeat, Slot); DOREPLIFETIME(AMobaSeat, bHost); }
AMobaMode::AMobaMode()
{
	GameStateClass = AMobaGame::StaticClass(); PlayerStateClass = AMobaSeat::StaticClass(); PlayerControllerClass = AMobaPlayer::StaticClass(); HUDClass = AMobaHUD::StaticClass(); DefaultPawnClass = AMobaCamera::StaticClass();
}
void AMobaMode::PostLogin(APlayerController* PC)
{
	Super::PostLogin(PC); AMobaGame* G = GetGameState<AMobaGame>(); AMobaSeat* S = PC->GetPlayerState<AMobaSeat>(); if (!G || !S) return;
	S->bHost = PC->IsLocalController(); S->SetPlayerName(S->bHost ? TEXT("Хозяин") : FString::Printf(TEXT("Гость %d"), G->PlayerArray.Num() - 1));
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
	DOREPLIFETIME(AMobaGame, WaveNet); DOREPLIFETIME(AMobaGame, Phase); DOREPLIFETIME(AMobaGame, Winner); DOREPLIFETIME(AMobaGame, ClockNet); DOREPLIFETIME(AMobaGame, WaveT); DOREPLIFETIME(AMobaGame, Wave);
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
		case 1: Ui(TEXT("Deny"), .6f); Float(P + FVector(0, 0, 130), TEXT("Денай!"), FLinearColor(.8f, .5f, 1), 22); break;
		case 2: Float(P, FString::FromInt(N), FLinearColor(1, 1, 1), 16); break;
		case 3: if (Clock - LastAlarm < 14) return; LastAlarm = Clock; Ui(TEXT("Alarm"), .5f); Hear(N ? TEXT("Трон под ударом!") : TEXT("Башню атакуют!")); Ping = {P, Clock}; break;
		case 4: Ping = {P, Clock}; if (N) Ui(TEXT("Horn"), .35f); break;
		case 5: Shake(P, FMath::Min(.45f, N / 400.f)); break;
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
			TArray<FFxEvent> L; for (const FFxEvent& E : Outbox) if (E.A && FVector::Dist2D(E.A->GetActorLocation(), PC->Eye) < 4200) { L.Add(E); if (L.Num() == 14) { PC->C_Fx(L); L.Reset(); } } if (L.Num()) PC->C_Fx(L);
		}
		Outbox.Reset();
	}
}
void AMobaGame::BeginPlay()
{
	Super::BeginPlay(); GAreScreenMessagesEnabled = false; StartReal = FPlatformTime::Seconds() - GFrameCounter / 1e3;
	bAuto = FParse::Param(FCommandLine::Get(), TEXT("MobaAuto")); FParse::Value(FCommandLine::Get(), TEXT("MobaLimit="), Limit);
	Falloff = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& A = Falloff->Attenuation; A.bAttenuate = true; A.bSpatialize = true; A.AttenuationShape = EAttenuationShape::Sphere; A.AttenuationShapeExtents = FVector(800); A.FalloffDistance = 2400;
	Ui(TEXT("Ambient"), .5f);
	Fog.Init(0, FogN * FogN); FogPix.Init(0, FogN * FogN * 4); FogTex = UTexture2D::CreateTransient(FogN, FogN, PF_B8G8R8A8); FogTex->SRGB = false; FogTex->Filter = TF_Bilinear; FogTex->AddressX = FogTex->AddressY = TA_Clamp; FogTex->UpdateResource();
	if (bAuto) { TArray<FVector2D> R; int32 Bad = 0; for (int32 i = 0; i < FMobaMap::CampNum() + 3; ++i) { const FVector2D To = i < FMobaMap::CampNum() ? FMobaMap::CampAt(i) : i == FMobaMap::CampNum() ? FMobaMap::Base(-1) : FMobaMap::Pit(i - FMobaMap::CampNum() - 1); if (!FMobaMap::Path(FMobaMap::Home(1), To, R) || !R.Num() || FVector2D::Distance(R.Last(), To) > 120) ++Bad; } UE_LOG(LogMoba, Display, TEXT("MOBA TICK paths from home to every camp, pit and enemy base: %d broken"), Bad); }
	if (bAuto) { int32 S = 0; if (FParse::Value(FCommandLine::Get(), TEXT("MobaSeed="), S)) FMath::RandInit(S); if (HasAuthority() && !FParse::Param(FCommandLine::Get(), TEXT("MobaWait"))) StartMatch_(); }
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
void AMobaGame::Burst(const FVector& P, FLinearColor C, int32 N, float Speed, float Size, float Life, float Up, bool bBall)
{
	if (!Near(P)) return;
	AMobaBurst* B = GetWorld()->SpawnActor<AMobaBurst>(P, FRotator::ZeroRotator); if (!B) return;
	B->Life = Life; B->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bBall ? Ball : Cube)); UMaterialInstanceDynamic* M = B->Mesh->CreateDynamicMaterialInstance(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Shot.M_Shot"))); M->SetVectorParameterValue("Color", C * .5f);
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
void AMobaGame::Slash(AMobaUnit* U, float R, FLinearColor C, float Arc, float Spin, float Life)
{
	if (AMobaFx* F = Effect(3, U->GetActorLocation() + FVector(0, 0, Def(U->Kind).Height * .5f), Plane, TEXT("M_Slash"), C, FVector(R / 50, R / 50, 1), Life, U->GetActorRotation())) { F->Mat->SetScalarParameterValue("Arc", Arc); F->From = U; F->Spin = Spin; }
}
void AMobaGame::StartMatch_()
{
	if (Phase != EPhase::Select || !HasAuthority()) return;
	Phase = EPhase::Play; WaveT = FirstWave;
	// five a side: people first, in the order they came, then bots fill up to two Captains and three Hunters. Duty: 0 top, 1 middle, 2 bottom, 3 forest
	const int32 Duty[5] = {1, 0, 3, 2, 2}; int32 Taken[2] = {0, 0}; EKind Kinds[10]; AMobaSeat* Seat[10] = {}; for (int32 i = 0; i < 10; ++i) { static const EKind Five[5] = {EKind::Captain, EKind::Hunter, EKind::Captain, EKind::Hunter, EKind::Hunter}; Kinds[i] = Five[i % 5]; }
	for (APlayerState* P : PlayerArray) if (AMobaSeat* S = Cast<AMobaSeat>(P)) { int32 T = S->Side & 1; if (Taken[T] >= 5) T = 1 - T; S->Side = T; const int32 I = T * 5 + Taken[T]++; S->Slot = I; Seat[I] = S; Kinds[I] = S->Hero ? EKind::Hunter : EKind::Captain; }
	if (bAuto && FParse::Param(FCommandLine::Get(), TEXT("MobaHunter"))) Kinds[0] = EKind::Hunter;
	for (int32 i = 0; i < 10; ++i)
	{
		const float S = i < 5 ? 1 : -1; const FVector2D P = FMobaMap::Home(S) + FVector2D((i % 5 - 2) * 110, (i % 5 - 2) * 110 * 1.f) * .8f;
		AMobaUnit* H = Spawn(Kinds[i], ETeam(i / 5), FVector(P, 0)); H->Gold = 250; H->bBot = !Seat[i] || bAuto; H->Who = Seat[i] && !bAuto ? Seat[i]->GetPlayerName() : FString(); H->Duty = Duty[i % 5]; Heroes[i] = H;
	}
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
	auto Range = [](const AMobaUnit* U) { return U->IsHero() ? 1450.f : U->IsBuilding() ? 1300.f : 900.f; };
	for (AMobaUnit* U : Units)
	{
		if (!U) continue; U->Seen[0] = U->Team == ETeam::Blue; U->Seen[1] = U->Team == ETeam::Red; if (U->IsBuilding()) { U->Seen[0] = U->Seen[1] = true; continue; }
		for (AMobaUnit* V : Units) if (V && V->Alive() && V->Team != ETeam::Neutral && V->Team != U->Team && !U->Seen[int32(V->Team)] && FVector::DistSquared2D(U->GetActorLocation(), V->GetActorLocation()) < FMath::Square(Range(V))) U->Seen[int32(V->Team)] = true;
	}
	if (!FApp::CanEverRender()) return;
	TArray<float> Now; Now.Init(0, FogN * FogN); const float Px = 2 * FMobaMap::Half / FogN;
	for (AMobaUnit* V : Units)
	{
		if (!V || !V->Alive() || V->Team != MyTeam()) continue; const FVector2D C = FMobaMap::ToMap(V->GetActorLocation()) * FogN; const float R = Range(V) / Px;
		for (int32 J = FMath::Max(0, int32(C.Y - R)); J <= FMath::Min(FogN - 1, int32(C.Y + R)); ++J) for (int32 I = FMath::Max(0, int32(C.X - R)); I <= FMath::Min(FogN - 1, int32(C.X + R)); ++I) { const float D = FVector2D(I + .5 - C.X, J + .5 - C.Y).Size() / R; float& N = Now[J * FogN + I]; N = FMath::Max(N, FMath::Clamp((1 - D) * 4.5f, 0.f, 1.f)); }
	}
	for (int32 i = 0; i < Now.Num(); ++i) { Fog[i] += (Now[i] - Fog[i]) * .35f; const uint8 V = uint8(Fog[i] * 255); FogPix[i * 4] = FogPix[i * 4 + 1] = FogPix[i * 4 + 2] = 0; FogPix[i * 4 + 3] = 255 - V; }
	static FUpdateTextureRegion2D Reg(0, 0, 0, 0, FogN, FogN); uint8* Copy = static_cast<uint8*>(FMemory::Malloc(FogPix.Num())); FMemory::Memcpy(Copy, FogPix.GetData(), FogPix.Num()); FogTex->UpdateTextureRegions(0, 1, &Reg, FogN * 4, 4, Copy, [](uint8* D, const FUpdateTextureRegion2D*) { FMemory::Free(D); });
}
void AMobaGame::TickForest(float Dt)
{
	for (int32 i = 0; i < Camps.Num(); ++i)
	{
		FCamp& C = Camps[i]; bool bAny = false; for (auto& W : C.Who) bAny |= W.IsValid() && W->Alive(); if (bAny) { C.T = 60; continue; }
		if ((C.T -= Dt) > 0) continue; const FVector2D P = FMobaMap::CampAt(i); bool bBusy = false; for (AMobaUnit* H : Heroes) bBusy |= H->Alive() && FVector2D::Distance(FVector2D(H->GetActorLocation()), P) < 500; if (bBusy) { C.T = 4; continue; }
		C.Who.Reset(); const int32 Sz = FMobaMap::CampSize(i); const TArray<EKind> L = Sz == 0 ? TArray<EKind>{EKind::Sprout, EKind::Sprout, EKind::Sprout} : Sz == 1 ? TArray<EKind>{EKind::Golem, EKind::Sprout, EKind::Sprout} : TArray<EKind>{EKind::Golem, EKind::Golem};
		for (int32 k = 0; k < L.Num(); ++k) { const float A = 2 * PI * k / L.Num() + i; C.Who.Add(Spawn(L[k], ETeam::Neutral, FVector(P + FVector2D(FMath::Cos(A), FMath::Sin(A)) * 120, 0))); }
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
/** from minute 24 the creeps of the leading side grow stronger every minute, so even waves cannot stall the match forever */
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
		TArray<EKind> L; L.Init(EKind::Shield, WaveExtra[i][0]); for (int32 k = 0; k < 3; ++k) L.Add(EKind::Sword);
		for (int32 k = 0; k < WaveExtra[i][2]; ++k) L.Add(EKind::Banner);
		L.Add(EKind::Mage); for (int32 k = 0; k < WaveExtra[i][1]; ++k) L.Add(EKind::Archer);
		for (int32 k = 0; k < L.Num(); ++k)
		{
			const float S0 = 1250 - 110 * (k / 3), Len = FMobaMap::LaneLen(Ln), S = i ? Len - S0 : S0; const FVector2D P = FMobaMap::LaneAt(Ln, S), D = (FMobaMap::LaneAt(Ln, S + 60) - FMobaMap::LaneAt(Ln, S - 60)).GetSafeNormal(); const float Off = (k % 3 - 1) * 130;
			AMobaUnit* U = Spawn(L[k], ETeam(i), FVector(FMobaMap::Snap(P + FVector2D(-D.Y, D.X) * Off), 0)); U->Lane = Ln; U->LaneOff = Off;
		}
	}
}
void AMobaGame::Tick(float Dt)
{
	Super::Tick(Dt);
	Watch(); ShowTrophy(); if (Phase == EPhase::Play) TickSight(Dt);
	if (MapN < 4 && FApp::CanEverRender() && (MapT += Dt) > .8f) { MapT = 0; ++MapN; TakeMapShot(); }
	for (int32 i = Texts.Num() - 1; i >= 0; --i) if ((Texts[i].T += Dt) > 1.1f) Texts.RemoveAt(i);
	if (HasAuthority() && Phase == EPhase::Play)
	{
		Clock += Dt;
		if ((WaveT -= Dt) <= 0) { WaveT += WavePeriod; SpawnWave(); }
		if (Clock > (24 + SiegeN) * 60) Siege();
		for (const auto& [At, News] : {TPair<float, const TCHAR*>(ForestOpens - 30, TEXT("Лес проснётся через 30 секунд")), {ForestOpens, TEXT("Лес проснулся: в лагерях появились монстры")}, {BossWakes - 30, TEXT("Каменный страж скоро проснётся")}}) if (Clock >= At && Clock - Dt < At) Say(News);
		TickForest(Dt); TickTrophy();
		for (AMobaUnit* H : Heroes)
		{
			if (!H) continue;
			H->Gold += Dt * 2;
			if (!H->Alive() && (H->RespawnT -= Dt) <= 0) H->Respawn();
		}
	}
	if (bAuto) AutoTest(Dt);
}
void AMobaGame::OnDeath(AMobaUnit* D, AMobaUnit* K)
{
	const FUnitDef& F = Def(D->Kind); const bool bDeny = K && K->Team == D->Team; const FVector At = D->GetActorLocation();
	// experience goes to every hero of the winning side who is close
	const int32 Win = D->Team == ETeam::Neutral ? (K && K->Team != ETeam::Neutral ? int32(K->Team) : -1) : 1 - int32(D->Team); TArray<AMobaUnit*> Close;
	if (Win >= 0) for (AMobaUnit* H : Heroes) if (H && H->Alive() && int32(H->Team) == Win && FVector::Dist2D(H->GetActorLocation(), At) < 1400) Close.Add(H);
	for (AMobaUnit* H : Close) H->AddXP((F.XP + (D->IsHero() ? D->Level * 30 : 0)) * (bDeny ? .4f : 1.f) * ShareXP(Close.Num()));
	auto Pay = [&](AMobaUnit* H, float G, bool bShow = true) { H->Gold += G; if (bShow) if (AMobaPlayer* PC = PcOf(H)) PC->C_Note(0, At, int32(G)); };
	ShowDeath(D);
	if ((D->IsCreep() || D->IsMonster()) && K && K->IsHero())
	{
		if (bDeny) { ++K->Denies; if (AMobaPlayer* PC = PcOf(K)) PC->C_Note(1, At, 0); }
		else { ++K->LastHits; Pay(K, F.Gold); }
	}
	if (D->Kind == EKind::Boss && Win >= 0)
	{
		for (AMobaUnit* H : Heroes) if (int32(H->Team) == Win) Pay(H, 200);
		BossT = 240; Say(Win == 0 ? TEXT("Застава победила стража и забирает трофей") : TEXT("Дикий Корень победил стража и забирает трофей"));
		if (!TrophyOwner && !bTrophyOnGround) { bTrophyOnGround = true; TrophyAt = At; }
	}
	if (D->IsHero())
	{
		++D->Deaths; D->RespawnT = 6 + D->Level * 2.2f; if (Win >= 0) ++Score[Win];
		AMobaUnit* By = K && K->IsHero() ? K : Close.Num() ? Close[0] : nullptr; if (By) { ++By->Kills; Pay(By, 180 + D->Level * 20); } for (AMobaUnit* H : Close) if (H != By) Pay(H, 70 + D->Level * 5);
		auto Name = [](const AMobaUnit* U) { const TCHAR* T = Def(U->Kind).Title; return U->Who.IsEmpty() ? FString::Printf(TEXT("%s %s"), T, U->Team == ETeam::Blue ? TEXT("Заставы") : TEXT("Корня")) : FString::Printf(TEXT("%s (%s)"), *U->Who, T); };
		Say(By ? FString::Printf(TEXT("%s убивает: %s"), *Name(By), *Name(D)) : FString::Printf(TEXT("%s погибает"), *Name(D)));
		if (TrophyOwner == D) { TrophyOwner = nullptr; bTrophyOnGround = true; TrophyAt = At; Say(TEXT("Трофей выпал!")); for (AMobaUnit* H : Heroes) if (AMobaPlayer* PC = PcOf(H)) PC->C_Note(4, At, 0); }
	}
	if (D->Kind == EKind::Tower)
	{
		for (AMobaUnit* H : Heroes) if (H && int32(H->Team) == Win) Pay(H, H == K ? 220 : 110); Might[Win] += .02f;
		static const TCHAR* Ln[] = {TEXT("верхней"), TEXT("средней"), TEXT("нижней")}; Say(FString::Printf(TEXT("%s: башня на %s линии разрушена"), D->Team == ETeam::Blue ? TEXT("Застава") : TEXT("Дикий Корень"), Ln[FMath::Clamp(D->Lane, 0, 2)]));
	}
	if (D->Kind == EKind::Throne) { Phase = EPhase::Over; Winner = D->Team == ETeam::Blue ? ETeam::Red : ETeam::Blue; }
}
/** what a death looks and sounds like, on whichever machine */
void AMobaGame::ShowDeath(AMobaUnit* D)
{
	const FVector At = D->GetActorLocation(); if (D->IsHero()) { Sfx(TEXT("Death"), At); Shake(At, .35f); } else if (!D->IsBuilding()) { if (Near(At)) Sfx(TEXT("CreepDeath"), At, .5f, D->IsMonster() ? .02f : .08f); }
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
	const bool bArrow = From->Kind == EKind::Hunter || From->Kind == EKind::Archer;
	F->Mode = 1; F->From = From; F->At = At; F->Dmg = Dmg; F->Speed = Speed; F->Life = 6;
	F->Look(bArrow ? TEXT("/Engine/BasicShapes/Cube.Cube") : TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Game/Materials/M_Shot.M_Shot"), C, bArrow ? FVector(.8f, .05f, .05f) : FVector(From->Kind == EKind::Tower ? .42f : .26f));
}
void AMobaGame::Bolt(AMobaUnit* From, FVector P, FVector Dir, float Range, float Width, float Dmg, FLinearColor C)
{
	AMobaFx* F = GetWorld()->SpawnActor<AMobaFx>(P, Dir.Rotation()); if (!F) return;
	F->Mode = 2; F->From = From; F->Dir = Dir; F->Left = Range; F->Width = Width; F->Dmg = Dmg; F->Speed = 2200; F->Life = 5;
	F->Look(TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Game/Materials/M_Shot.M_Shot"), C, FVector(1.7f, .11f, .11f));
}
/** -MobaAuto: bots play both heroes, progress goes to the log, the process exits when the match ends */
void AMobaGame::AutoTest(float Dt)
{
	auto Line = [&](const TCHAR* Tag)
	{
		FString S; for (int32 t = 0; t < 2; ++t) { S += t ? TEXT(" | red") : TEXT(" | blue"); for (int32 i = 0; i < 5; ++i) if (AMobaUnit* H = Heroes[t * 5 + i]) S += FString::Printf(TEXT(" %s%d:%d/%d/%d"), H->Kind == EKind::Captain ? TEXT("C") : TEXT("H"), H->Level, H->Kills, H->Deaths, H->LastHits); }
		int32 B[2] = {0, 0}, C[3] = {0, 0, 0}; for (AMobaUnit* U : Units) if (U && U->Alive()) { if (U->IsBuilding()) ++B[int32(U->Team)]; else if (!U->IsHero()) ++C[int32(U->Team)]; }
		UE_LOG(LogMoba, Display, TEXT("MOBA %s t=%.0f wave %d score %d-%d buildings %d-%d creeps %d-%d monsters %d boss %d trophy %s%s"), Tag, Clock, Wave, Score[0], Score[1], B[0], B[1], C[0], C[1], C[2], BossN, (TrophyOwner != nullptr) ? (TrophyOwner->Team == ETeam::Blue ? TEXT("blue") : TEXT("red")) : bTrophyOnGround ? TEXT("ground") : TEXT("-"), *S);
	};
	if (Phase == EPhase::Play && Clock > Minute * 60) { ++Minute; Line(TEXT("TICK")); }
	// -MobaTour: flies over the sights of the map and photographs them
	if (static const bool bTour = FParse::Param(FCommandLine::Get(), TEXT("MobaTour")); bTour && Clock > 175)
	{
		const FVector2D Spots[] = {FMobaMap::Base(1), FMobaMap::CampAt(1), FMobaMap::Pit(BossPit), FVector2D(-900, 300), FMobaMap::LaneAt(0, FMobaMap::LaneLen(0) / 2), FMobaMap::Base(-1), FMobaMap::CampAt(6), FMobaMap::CampAt(2)}; const int32 I = int32((Clock - 175) / 3); if (I >= 8) { Limit = 1; return; }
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
void AMobaFx::Tick(float Dt)
{
	Super::Tick(Dt); Age += Dt;
	if (Age > Life) { Destroy(); return; }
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
		if (D.Size() <= Speed * Dt + 20) { if (AMobaGame* G = AMobaGame::Of(this)) { G->Burst(GetActorLocation(), Color, 7, 220, 7, .32f, .7f); G->Sfx(!From.IsValid() || From->Kind == EKind::Hunter || From->Kind == EKind::Archer ? TEXT("ArrowHit") : TEXT("MagicHit"), GetActorLocation(), From.IsValid() && From->IsHero() ? .8f : .35f); } U->TakeHit(Dmg, From.Get()); Destroy(); return; }
		SetActorLocationAndRotation(GetActorLocation() + D.GetSafeNormal() * Speed * Dt, D.Rotation()); return;
	}
	const FVector A = GetActorLocation(), B = A + Dir * Speed * Dt; SetActorLocation(B);
	AMobaUnit* F = From.Get(); AMobaGame* G = AMobaGame::Of(this); if (!F || !G) { Destroy(); return; }
	for (AMobaUnit* U : TArray<AMobaUnit*>(ObjectPtrDecay(G->Units)))
		if (U && U->Alive() && U->Team != F->Team && !U->IsBuilding() && !Struck.Contains(U) && FMath::PointDistToSegment(U->GetActorLocation() * FVector(1, 1, 0), FVector(A.X, A.Y, 0), FVector(B.X, B.Y, 0)) < Width + Def(U->Kind).Radius) { Struck.Add(U); G->Burst(U->GetActorLocation() + FVector(0, 0, 80), Color, 12, 380, 10, .4f); G->Sfx(TEXT("ArrowHit"), U->GetActorLocation()); G->Shake(U->GetActorLocation(), .12f); U->TakeHit(Dmg, F); }
	if ((TrailT -= Dt) <= 0) { TrailT = .025f; G->Burst(GetActorLocation(), Color, 2, 45, 9, .35f, .3f); }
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
