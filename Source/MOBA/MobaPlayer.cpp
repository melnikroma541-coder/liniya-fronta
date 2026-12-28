#include "MobaPlayer.h"
#include "MobaGame.h"
#include "MobaThing.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Font.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformApplicationMisc.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "UnrealClient.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Fonts/CompositeFont.h"

// button ids: 0-3 spells, 10-15 bag, 16 teleport, 20-22 wave, 24 shop, 25 fortress, 26 caravan, 27 buy out, 28 the wish, 30-39 hero choice, 40 restart, 50 resume, 51 quit, 53 main menu, 56 window, 60-64 learn, 70-72 way of building; 101 solo, 102 host, 103 join, 104 settings, 105 back, 106 help, 107 connect, 110-111 side, 112 start, 113-117 role, 118 bots, 120-122 settings tab, 123 defaults, 130+ options, 200+ keys, 300+ goods
struct FActDef { const TCHAR* Id; const TCHAR* Title; FKey Key; };
static const FActDef& Act(int32 I)
{
	static const FActDef A[ActNum] = {
		{TEXT("SkillQ"), TEXT("Навык 1"), EKeys::Q}, {TEXT("SkillW"), TEXT("Навык 2"), EKeys::W}, {TEXT("SkillE"), TEXT("Навык 3"), EKeys::E}, {TEXT("SkillR"), TEXT("Ультимейт"), EKeys::R},
		{TEXT("Item1"), TEXT("Предмет 1"), EKeys::One}, {TEXT("Item2"), TEXT("Предмет 2"), EKeys::Two}, {TEXT("Item3"), TEXT("Предмет 3"), EKeys::Three}, {TEXT("Item4"), TEXT("Предмет 4"), EKeys::Four}, {TEXT("Item5"), TEXT("Предмет 5"), EKeys::Five}, {TEXT("Item6"), TEXT("Предмет 6"), EKeys::Six}, {TEXT("Tele"), TEXT("Телепорт"), EKeys::T}, {TEXT("Shop"), TEXT("Магазин"), EKeys::B}, {TEXT("Quick"), TEXT("Купить желаемое"), EKeys::V},
		{TEXT("Sweep"), TEXT("Идти и атаковать"), EKeys::A}, {TEXT("Stop"), TEXT("Стоять"), EKeys::S}, {TEXT("Fortress"), TEXT("Крепость"), EKeys::G}, {TEXT("CartLane"), TEXT("Линия Каравана"), EKeys::C}, {TEXT("Center"), TEXT("Камера к герою"), EKeys::SpaceBar}, {TEXT("Follow"), TEXT("Следовать за героем"), EKeys::Y}, {TEXT("CamUp"), TEXT("Камера вверх"), EKeys::Up}, {TEXT("CamDown"), TEXT("Камера вниз"), EKeys::Down}, {TEXT("CamLeft"), TEXT("Камера влево"), EKeys::Left}, {TEXT("CamRight"), TEXT("Камера вправо"), EKeys::Right},
		{TEXT("Scores"), TEXT("Таблица счёта"), EKeys::Tab}, {TEXT("Mute"), TEXT("Звук вкл / выкл"), EKeys::M}};
	return A[I];
}
struct FOptDef { const TCHAR* Id; const TCHAR* Title; int32 Def, Max, Tab; };   // from 0 to Max; Max 1 is a switch
static const FOptDef Opts[OptNum] = {
	{TEXT("Volume"), TEXT("Общая громкость"), 8, 10, 2}, {TEXT("VolFx"), TEXT("Бой и природа"), 10, 10, 2}, {TEXT("VolUi"), TEXT("Меню и сигналы"), 10, 10, 2},
	{TEXT("CamSpeed"), TEXT("Скорость камеры"), 5, 10, 0}, {TEXT("Edge"), TEXT("Камера у края экрана"), 1, 1, 0},
	{TEXT("Look"), TEXT("Качество"), 3, 4, 1}, {TEXT("Scale"), TEXT("Чёткость"), 7, 13, 1}, {TEXT("FpsCap"), TEXT("Предел кадров"), 0, 4, 1}, {TEXT("ShowFps"), TEXT("Показывать FPS"), 0, 1, 1}, {TEXT("CurSet"), TEXT("Курсор"), 0, 5, 1}, {TEXT("CurSize"), TEXT("Размер курсора"), 1, 2, 1}};
static const TCHAR* const CurName[6] = {TEXT("наконечник"), TEXT("перчатка"), TEXT("меч"), TEXT("коготь"), TEXT("руна"), TEXT("простой яркий")}; static const TCHAR* const CurFile[6] = {TEXT("Arrow"), TEXT("Glove"), TEXT("Sword"), TEXT("Claw"), TEXT("Rune"), TEXT("Plain")}; static const TCHAR* const CurBig[3] = {TEXT("маленький"), TEXT("обычный"), TEXT("большой")};
static const int32 Caps[5] = {0, 60, 90, 120, 144}, ScaleOf[5] = {2, 4, 6, 7, 10};   // picture sharpness that suits each quality
static int32 Percent(int32 Scale) { return FMath::Min(100, 50 + Scale * 4); }
static AMobaGame* GameOf(const AActor* A) { return AMobaGame::Of(A); }

AMobaCamera::AMobaCamera() { PrimaryActorTick.bCanEverTick = true; SetReplicateMovement(false); Cam = CreateDefaultSubobject<UCameraComponent>("Cam"); RootComponent = Cam; Cam->SetFieldOfView(50); }
void AMobaCamera::Tick(float Dt)
{
	Super::Tick(Dt); AMobaGame* G = GameOf(this); if (!G || !IsLocallyControlled()) return;
	const float B = FMobaMap::Half - 500; Goal.X = FMath::Clamp(Goal.X, -B, B); Goal.Y = FMath::Clamp(Goal.Y, -B, B + 200); Goal.Z = 0;
	Focus = FMath::VInterpTo(Focus, Goal, Dt, 16); Zoom = FMath::FInterpTo(Zoom, Want, Dt, 8); Trauma = FMath::Max(0.f, Trauma - Dt * 1.7f); Lift = FMath::FInterpTo(Lift, FMobaMap::Height(Focus.X, Focus.Y), Dt, 4);
	// fog of war over the picture
	if (G->FogTex && !FogMat) if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Fog.M_Fog"))) { FogMat = UMaterialInstanceDynamic::Create(M, this); FogMat->SetTextureParameterValue("Fog", G->FogTex); Cam->PostProcessSettings.AddBlendable(FogMat, 1); }
	if (FogMat) FogMat->SetScalarParameterValue("On", G->Phase == EPhase::Play && !bTour ? 1 : 0);
	const float T = GetWorld()->GetTimeSeconds() * 24, S = Trauma * Trauma; const FVector Off(FMath::PerlinNoise1D(T) * 48 * S, FMath::PerlinNoise1D(T + 50) * 48 * S, 0);
	const FRotator R(-58, -90, 0); SetActorLocationAndRotation(Focus + Off + FVector(0, 0, Lift) - R.Vector() * Zoom, FRotator(R.Pitch, R.Yaw, FMath::PerlinNoise1D(T + 99) * 1.2f * S));
	if (APlayerController* PC = Cast<APlayerController>(GetController())) PC->SetAudioListenerOverride(nullptr, Focus + FVector(0, 0, 250), FRotator(0, -90, 0));
}

void AMobaPlayer::BeginPlay()
{
	Super::BeginPlay(); bShowMouseCursor = true; FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); M.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways); bShouldPerformFullTickWhenPaused = true; SetInputMode(M);
	if (!IsLocalController()) return;
	bInputTest = FParse::Param(FCommandLine::Get(), TEXT("MobaInput")); bNetTest = FParse::Param(FCommandLine::Get(), TEXT("MobaNet")); LoadSettings();
	if (FParse::Param(FCommandLine::Get(), TEXT("MobaFast"))) { Opt[Quality] = 0; Opt[Scale] = ScaleOf[0]; }
	if (int32 Q; FParse::Value(FCommandLine::Get(), TEXT("MobaLook="), Q)) { Opt[Quality] = FMath::Clamp(Q, 0, 4); Opt[Scale] = ScaleOf[Opt[Quality]]; } Graphics();
	Cursors();
	 if (GetNetMode() != NM_Standalone) Page = Lobby;
	static bool bBound = false; if (!bBound && GEngine)
	{
		bBound = true;
		GEngine->OnTravelFailure().AddLambda([](UWorld*, ETravelFailure::Type, const FString&) { Notice = TEXT("Не получилось подключиться. Проверь адрес и что друг создал игру."); });
		GEngine->OnNetworkFailure().AddLambda([](UWorld*, UNetDriver*, ENetworkFailure::Type T, const FString&) { Notice = T == ENetworkFailure::ConnectionLost || T == ENetworkFailure::ConnectionTimeout ? TEXT("Связь с хозяином потеряна или он не ответил.") : TEXT("Не получилось подключиться. Проверь адрес и что у вас одна версия игры."); });
	}
	if (GetNetMode() == NM_ListenServer) { TArray<TSharedPtr<FInternetAddr>> L; if (ISocketSubsystem* S = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)) if (S->GetLocalAdapterAddresses(L)) for (const auto& A : L) { const FString T = A->ToString(false); if (T.Contains(TEXT(".")) && !T.StartsWith(TEXT("169.")) && T != TEXT("127.0.0.1")) MyAddresses.AddUnique(T); } }
}
void AMobaPlayer::Cursors()
{
	UGameViewportClient* V = GetWorld()->GetGameViewport(); if (!V || !FApp::CanEverRender()) return; static const int32 Px[3] = {32, 48, 64}; const FString D = FString::Printf(TEXT("Cursors/%s/%d/"), CurFile[Opt[CurSet]], Px[Opt[CurSize]]);
	for (const auto& [Shape, File] : {TPair<EMouseCursor::Type, const TCHAR*>(EMouseCursor::Default, TEXT("Normal")), {EMouseCursor::Crosshairs, TEXT("Attack")}, {EMouseCursor::Hand, TEXT("Ally")}, {EMouseCursor::GrabHand, TEXT("Deny")}, {EMouseCursor::SlashedCircle, TEXT("No")}}) V->SetHardwareCursor(Shape, FName(*(D + File)), Opt[CurSet] == 4 ? FVector2D(.5f, .5f) : FVector2D(3 / 48.f));
}
/** the hero himself, filmed from the front thirty times a second into a small picture */
void AMobaPlayer::Portrait(float Dt)
{
	AMobaGame* G = GameOf(this); AMobaUnit* H = Look.IsValid() && Look->Alive() && G->Sees(G->MyTeam(), Look.Get()) ? Look.Get() : G->Me(); bFace = false; if (!H || !FApp::CanEverRender() || Opt[Quality] == 0) return;
	if (H->IsHidden()) return; bFace = true; if ((FaceT -= Dt) > 0 && FaceEye) return; FaceT = Opt[Quality] > 2 ? 1 / 30.f : 1 / 20.f;
	if (!FaceEye)
	{
		Face = UKismetRenderingLibrary::CreateRenderTarget2D(this, 200, 200, RTF_RGBA8_SRGB); FaceEye = GetWorld()->SpawnActor<ASceneCapture2D>(); if (!FaceEye) { bFace = false; return; } USceneCaptureComponent2D* C = FaceEye->GetCaptureComponent2D();
		C->TextureTarget = Face; C->FOVAngle = 30; C->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR; C->bCaptureEveryFrame = false; C->bCaptureOnMovement = false; C->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		FEngineShowFlags& F = C->ShowFlags; F.SetFog(false); F.SetVolumetricFog(false); F.SetAtmosphere(false); F.SetCloud(false); F.SetBloom(false); F.SetVignette(false); F.SetMotionBlur(false); F.SetDynamicShadows(false); F.SetAmbientOcclusion(false); F.SetLumenGlobalIllumination(false); F.SetLumenReflections(false); F.SetScreenSpaceReflections(false); F.SetTemporalAA(false);
		FPostProcessSettings& Q = C->PostProcessSettings; Q.bOverride_AutoExposureMethod = Q.bOverride_AutoExposureBias = Q.bOverride_AutoExposureApplyPhysicalCameraExposure = true; Q.AutoExposureMethod = AEM_Manual; Q.AutoExposureApplyPhysicalCameraExposure = false; Q.AutoExposureBias = -1.1f; C->PostProcessBlendWeight = 1;
	}
	USceneCaptureComponent2D* C = FaceEye->GetCaptureComponent2D(); if (!C->ShowOnlyActors.Contains(H)) { C->ShowOnlyActors.Reset(); C->ShowOnlyActors.Add(H); H->AlwaysMove(); }
	const float Ht = Def(H->Kind).Height, R = H->Kind == EKind::Valun ? 1.5f : 1; const FVector F = H->GetActorForwardVector(), Eyes = H->GetActorLocation() + FVector(0, 0, Ht * (H->Kind == EKind::Valun ? .72f : .8f)) + F * 8, At = Eyes + F * 215 * R + H->GetActorRightVector() * -70 * R + FVector(0, 0, 22);
	FaceEye->SetActorLocationAndRotation(At, (Eyes - At).Rotation()); C->CaptureScene();
}
// ---------------------------------------------------------------- the wire
FString AMobaPlayer::Notice;
AMobaSeat* AMobaPlayer::Seat() const { return GetPlayerState<AMobaSeat>(); }
AMobaUnit* AMobaPlayer::Mine() const { const AMobaGame* G = GameOf(this); const AMobaSeat* S = Seat(); AMobaUnit* H = G && S && G->Heroes.IsValidIndex(S->Slot) ? G->Heroes[S->Slot].Get() : nullptr; return H && !H->bBot && G->Phase == EPhase::Play ? H : nullptr; }
void AMobaPlayer::S_Move_Implementation(FVector_NetQuantize P) { if (AMobaUnit* H = Mine()) H->OrderMove(P); }
void AMobaPlayer::S_Attack_Implementation(AMobaUnit* U) { if (AMobaUnit* H = Mine()) if (IsValid(U)) H->OrderAttack(U); }
void AMobaPlayer::S_Stop_Implementation() { if (AMobaUnit* H = Mine()) H->OrderStop(); }
void AMobaPlayer::S_Cast_Implementation(uint8 S, FVector_NetQuantize P) { if (AMobaUnit* H = Mine()) if (S < 4 && !H->Cast(S, P)) C_Note(7, P, 0); }
void AMobaPlayer::S_Buy_Implementation(uint8 B) { AMobaUnit* H = Mine(); if (!H) return; const bool bOk = B >= 20 && B < 23 ? H->BuyWave(B - 20) : B >= 100 && H->Buy(B - 100); C_Note(bOk ? 6 : 7, FVector::ZeroVector, 0); }
void AMobaPlayer::S_Use_Implementation(uint8 Slot, FVector_NetQuantize P) { if (AMobaUnit* H = Mine()) C_Note(H->Use(Slot, P) ? 6 : 7, FVector::ZeroVector, 0); }
void AMobaPlayer::S_Sell_Implementation(uint8 Slot) { if (AMobaUnit* H = Mine()) C_Note(H->Sell(Slot) ? 6 : 7, FVector::ZeroVector, 0); }
void AMobaPlayer::S_Swap_Implementation(uint8 A, uint8 B) { if (AMobaUnit* H = Mine()) H->Swap(A, B); }
void AMobaPlayer::S_Bots_Implementation(uint8 L) { AMobaGame* G = GameOf(this); if (const AMobaSeat* S = Seat(); S && S->bHost && G) G->BotLevel = L % 3; }
void AMobaPlayer::S_Tele_Implementation(FVector_NetQuantize P) { if (AMobaUnit* H = Mine()) C_Note(H->Teleport(P) ? 9 : 7, FVector::ZeroVector, 0); }
void AMobaPlayer::S_Sweep_Implementation(FVector_NetQuantize P) { if (AMobaUnit* H = Mine()) H->OrderSweep(P); }
void AMobaPlayer::S_Team_Implementation(uint8 What, FVector_NetQuantize P)
{
	AMobaUnit* H = Mine(); AMobaGame* G = GameOf(this); if (!H || !G) return; const int32 t = int32(H->Team);
	if (What == 0) { if (!G->Fort(H->Team)) C_Note(7, P, 0); }
	else if (What == 1) { static const TCHAR* N[] = {TEXT("верхнюю"), TEXT("среднюю"), TEXT("нижнюю")}; const int32 L = G->CartWant[t] > 2 ? (IsValid(G->Carts[t]) ? (G->Carts[t]->Lane + 1) % 3 : 0) : (G->CartWant[t] + 1) % 3; G->CartWant[t] = L; for (AMobaUnit* U : G->Heroes) if (U && U->Team == H->Team) if (AMobaPlayer* PC = G->PcOf(U)) PC->C_Say(FString::Printf(TEXT("Караван поедет на %s линию"), N[L])); }
	else if (What == 2) C_Note(H->Buyout() ? 6 : 7, P, 0);
	else if (What == 3 && G->Clock - PingT > .4f) { PingT = G->Clock; for (AMobaUnit* U : G->Heroes) if (U && U->Team == H->Team) if (AMobaPlayer* PC = G->PcOf(U)) PC->C_Note(8, P, 0); }
}
void AMobaPlayer::S_Learn_Implementation(uint8 S) { if (AMobaUnit* H = Mine()) if (!H->Learn(S)) C_Note(7, FVector::ZeroVector, 0); }
void AMobaPlayer::S_Seat_Implementation(uint8 Hero, uint8 Side, uint8 Part, bool bPicked) { AMobaGame* G = GameOf(this); if (AMobaSeat* S = Seat(); S && G && G->Phase == EPhase::Select) { S->Hero = Hero % HeroNum; S->Side = Side & 1; S->Part = Part % 5; S->bRolePicked = bPicked; S->ForceNetUpdate(); } }
void AMobaPlayer::S_Start_Implementation() { AMobaGame* G = GameOf(this); if (const AMobaSeat* S = Seat(); S && S->bHost && G) G->StartMatch_(); }
void AMobaPlayer::S_Eye_Implementation(FVector_NetQuantize P) { Eye = P; }
void AMobaPlayer::C_Say_Implementation(const FString& S) { if (AMobaGame* G = GameOf(this)) G->Hear(S); }
void AMobaPlayer::C_Note_Implementation(uint8 T, FVector_NetQuantize P, int32 N) { if (AMobaGame* G = GameOf(this)) { if (T == 6) G->Ui(TEXT("Buy"), .6f); else if (T == 7) G->Ui(TEXT("Error"), .5f); else if (T == 9) {} else G->Note(T, P, N); } }
void AMobaPlayer::C_Skill_Implementation(const FFxEvent& E) { ++FxN; if (IsValid(E.A)) E.A->Replay(E); }
void AMobaPlayer::C_Fx_Implementation(const TArray<FFxEvent>& L) { FxN += L.Num(); for (const FFxEvent& E : L) if (IsValid(E.A)) E.A->Replay(E); }
void AMobaPlayer::SaveSettings() const
{
	if (bNetTest || bInputTest) return;
	for (int32 i = 0; i < ActNum; ++i) GConfig->SetString(TEXT("MobaKeys"), Act(i).Id, *Keys[i].ToString(), GGameUserSettingsIni);
	for (int32 i = 0; i < OptNum; ++i) GConfig->SetInt(TEXT("Moba"), Opts[i].Id, Opt[i], GGameUserSettingsIni);
	GConfig->SetString(TEXT("Moba"), TEXT("Address"), *Address, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni);
}
void AMobaPlayer::LoadSettings()
{
	for (int32 t = 0; t < 3; ++t) Defaults(t);
	GConfig->GetString(TEXT("Moba"), TEXT("Address"), Address, GGameUserSettingsIni); if (bNetTest) Opt[Edge] = 0;   // no hand on that mouse: the camera must not drift away
	if (bNetTest || bInputTest) return;   // tests play with the standard keys
	for (int32 i = 0; i < OptNum; ++i) if (int32 V; GConfig->GetInt(TEXT("Moba"), Opts[i].Id, V, GGameUserSettingsIni)) Opt[i] = FMath::Clamp(V, 0, Opts[i].Max);
	for (int32 i = 0; i < ActNum; ++i) if (FString S; GConfig->GetString(TEXT("MobaKeys"), Act(i).Id, S, GGameUserSettingsIni)) if (const FKey L(*S); L.IsValid()) Keys[i] = L;
}
void AMobaPlayer::Defaults(int32 T)
{
	for (int32 i = 0; i < OptNum; ++i) if (Opts[i].Tab == T) Opt[i] = Opts[i].Def;
	if (T == 0) for (int32 i = 0; i < ActNum; ++i) Keys[i] = Act(i).Key;
}
/** a key serves one action: if it was taken, the two actions trade keys and the player is told */
void AMobaPlayer::Rebind(int32 A, const FKey& New)
{
	KeyNote.Reset(); for (int32 i = 0; i < ActNum; ++i) if (i != A && Keys[i] == New) { Keys[i] = Keys[A]; KeyNote = FString::Printf(TEXT("Клавиша была занята: «%s» теперь на %s"), Act(i).Title, *Label(i)); }
	Keys[A] = New;
}
FString AMobaPlayer::Label(int32 A) const
{
	static const TMap<FKey, FString> Short = {{EKeys::SpaceBar, TEXT("Пробел")}, {EKeys::Up, TEXT("Вверх")}, {EKeys::Down, TEXT("Вниз")}, {EKeys::Left, TEXT("Влево")}, {EKeys::Right, TEXT("Вправо")}, {EKeys::MiddleMouseButton, TEXT("Мышь 3")}, {EKeys::ThumbMouseButton, TEXT("Мышь 4")}, {EKeys::ThumbMouseButton2, TEXT("Мышь 5")}};
	const FString* S = Short.Find(Keys[A]); return S ? *S : Keys[A].GetDisplayName(false).ToString();
}
/** the settings page waits for a key; Esc keeps the old one */
void AMobaPlayer::Listen()
{
	if (WasInputKeyJustPressed(EKeys::Escape)) { Wait = -1; return; }
	static const TArray<FKey> All = [] { TArray<FKey> L; EKeys::GetAllKeys(L); return L.FilterByPredicate([](const FKey& Q) { return !Q.IsAxis1D() && !Q.IsAxis2D() && !Q.IsAxis3D() && !Q.IsGamepadKey() && !Q.IsTouch() && !Q.IsGesture() && Q.IsBindableInBlueprints() && Q != EKeys::AnyKey && Q != EKeys::LeftMouseButton && Q != EKeys::RightMouseButton && Q != EKeys::MiddleMouseButton && Q != EKeys::MouseScrollUp && Q != EKeys::MouseScrollDown; }); }();
	for (const FKey& Q : All) if (WasInputKeyJustPressed(Q)) { Rebind(Wait, Q); Wait = -1; SaveSettings(); return; }
}
/** the arrowhead tells what a right click would do */
void AMobaPlayer::Pointer(bool bBusy)
{
	const AMobaGame* G = GameOf(this); const AMobaUnit *H = G->Me(), *U = bBusy ? nullptr : Hover.Get();
	CurrentMouseCursor = bSweepAim && !bBusy ? EMouseCursor::Crosshairs : !U || !H || !U->Alive() ? EMouseCursor::Default : U->Team != H->Team ? (U->Exposed() ? EMouseCursor::Crosshairs : EMouseCursor::SlashedCircle) : H->CanDeny(U) ? EMouseCursor::GrabHand : EMouseCursor::Hand;
}
/** the address box */
void AMobaPlayer::Typing()
{
	static const FKey Digit[10] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine}; static const FKey Pad[10] = {EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine};
	const bool bCtrl = IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl);
	if (bCtrl && WasInputKeyJustPressed(EKeys::V)) { FString S; FPlatformApplicationMisc::ClipboardPaste(S); Address.Reset(); for (TCHAR C : S.TrimStartAndEnd()) if (FChar::IsDigit(C) || C == '.' || C == ':') Address.AppendChar(C); Address.LeftInline(21); }
	if (Address.Len() < 21 && !bCtrl) { for (int32 i = 0; i < 10; ++i) if (WasInputKeyJustPressed(Digit[i]) || WasInputKeyJustPressed(Pad[i])) Address.AppendInt(i); if (WasInputKeyJustPressed(EKeys::Period) || WasInputKeyJustPressed(EKeys::Decimal) || WasInputKeyJustPressed(EKeys::Slash) || WasInputKeyJustPressed(EKeys::Comma)) Address += TEXT("."); if (WasInputKeyJustPressed(EKeys::Semicolon)) Address += TEXT(":"); }
	if (WasInputKeyJustPressed(EKeys::BackSpace)) Address.LeftChopInline(1); if (WasInputKeyJustPressed(EKeys::Delete)) Address.Reset(); if (WasInputKeyJustPressed(EKeys::Enter)) Press(107);
}
/** -MobaInput: plays the opening through real key and mouse events and logs whether each one worked */
void AMobaPlayer::InputTest(float Dt)
{
	AMobaGame* G = GameOf(this); AMobaUnit* H = G->Me(); TestT += Dt;
	static bool bReplayed = false;   // survives the level reload
	if (bReplayed && TestN == 0) { UE_LOG(LogTemp, Display, TEXT("INPUT R restarts the match %s"), G->Phase == EPhase::Select && !H && G->Units.Num() == 38 ? TEXT("OK") : TEXT("FAIL")); FPlatformMisc::RequestExit(false); TestN = 99; return; }
	auto Key = [&](FKey K, bool bDown) { InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); };
	auto Say = [&](const TCHAR* N, bool b) { UE_LOG(LogTemp, Display, TEXT("INPUT %s %s"), N, b ? TEXT("OK") : TEXT("FAIL")); ++TestN; };
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
	static bool bKeysTried = false; if (!bKeysTried)
	{
		bKeysTried = true; Rebind(SkillQ, EKeys::W); const bool bSwap = Keys[SkillQ] == EKeys::W && Keys[SkillW] == EKeys::Q && !KeyNote.IsEmpty(); Rebind(SkillQ, EKeys::F); const bool bFree = Keys[SkillQ] == EKeys::F && Keys[SkillW] == EKeys::Q && KeyNote.IsEmpty();
		Defaults(0); UE_LOG(LogTemp, Display, TEXT("INPUT keys can be changed, taken ones trade places, defaults come back %s"), bSwap && bFree && Keys[SkillQ] == EKeys::Q && Keys[SkillW] == EKeys::W ? TEXT("OK") : TEXT("FAIL"));
	}
	auto MouseTo = [&](const FVector& W) { FVector2D S; ProjectWorldLocationToScreen(W, S); SetMouseLocation(S.X, S.Y); };
	switch (TestN)
	{
		case 0: { static const TCHAR* Pages[] = {TEXT("input_menu.png"), TEXT("input_lobby.png"), TEXT("input_join.png"), TEXT("input_settings.png"), TEXT("input_help.png")};   // a picture of every page
			if (TestT > 5 + PreyKiller * .5f) { if (PreyKiller < 5) { Page = PreyKiller; } if (TestT > 5.25f + PreyKiller * .5f) { if (PreyKiller < 5) Shot(Pages[PreyKiller++]); else { PreyKiller = 0; Page = Main; TestT = 2; ++TestN; } } } } break;
		case 1: if (TestT > 3) { Press(101); Key(EKeys::One, true); ++TestN; } break;
		case 2: if (TestT > 3.5f) { Key(EKeys::One, false); if (G->Phase == EPhase::Select) { Press(112); break; } Say(TEXT("key 1 picks Captain"), H && H->Kind == EKind::Captain); } break;
		case 3: if (TestT > 5) { TestP = H->GetActorLocation() + FVector(420, -260, 0);
			 MouseTo(TestP); ++TestN; } break;
		case 4: if (TestT > 5.2f) { FVector Q; const AMobaUnit* V = Pick(Q); FVector2D Ms; GetMousePosition(Ms.X, Ms.Y); UE_LOG(LogTemp, Display, TEXT("INPUT mouse %s is over %s, unit %s, button %d"), *Ms.ToString(), *Q.ToString(), V ? Def(V->Kind).Asset : TEXT("-"), CastChecked<AMobaHUD>(GetHUD())->ButtonAt(Ms)); Key(EKeys::RightMouseButton, true); ++TestN; } break;
		case 5: if (TestT > 5.3f) { Key(EKeys::RightMouseButton, false); ++TestN; } break;
		case 6: if (TestT > 7.5f) { UE_LOG(LogTemp, Display, TEXT("INPUT hero %s wanted %s"), *H->GetActorLocation().ToString(), *TestP.ToString()); Say(TEXT("right click moves"), FVector::Dist2D(H->GetActorLocation(), TestP) < 60); } break;
		case 7: { if (!bMapOk) { bMapOk = true; const FVector T = FMobaMap::Ground(FVector2D(2600, -150)); UE_LOG(LogTemp, Display, TEXT("INPUT minimap maps both ways %s"), FMobaMap::FromMap(FMobaMap::ToMap(T)).Equals(T, 1) && FMobaMap::ToMap(H->Home()).X < .2 && FMobaMap::ToMap(H->Home()).Y > .8 ? TEXT("OK") : TEXT("FAIL")); }
			AMobaCamera* C = Cast<AMobaCamera>(GetPawn()); if (TestP2.IsZero()) { TestP2 = C->Goal; SetMouseLocation(1599, 450); } else if (TestT > 8) { Say(TEXT("screen edge moves the camera"), C->Goal.X > TestP2.X + 400); Key(EKeys::SpaceBar, true); } } break;
		case 8: if (TestT > 8.6f) { Key(EKeys::SpaceBar, false); Say(TEXT("Space returns to the hero"), FVector::Dist2D(Cast<AMobaCamera>(GetPawn())->Focus, H->GetActorLocation()) < 60); MouseTo(H->GetActorLocation() + FVector(300, 0, 0)); TestT = 7; Shot(TEXT("input_learn.png")); } break;
		case 9:
			if (TestT < 7.2f) break; if (H->Rank(0) == 0) { static int32 Tap = 0; if (Tap == 0) { Key(EKeys::LeftControl, true); Key(EKeys::Q, true); } else if (Tap == 3) { Key(EKeys::Q, false); Key(EKeys::LeftControl, false); } if (++Tap > 90) Say(TEXT("Ctrl+Q learns a skill"), false); TestT = 7.4f; }
			else if (TestT > 7.6f) { UE_LOG(LogTemp, Display, TEXT("INPUT Ctrl+Q learns a skill %s"), H->Rank(0) == 1 && H->Points == 0 && H->Cool[0] <= 0 ? TEXT("OK") : TEXT("FAIL")); Key(EKeys::Q, false); Key(EKeys::LeftControl, false); TestV = H->Mana; TestT = 7.5f; ++TestN; } break;
		case 10: if (TestT < 7.6f) Key(EKeys::Q, true); if (TestT > 7.8f) { Key(EKeys::Q, false); Say(TEXT("Q casts"), H->Cool[0] > 0 && H->Mana < TestV); H->Gold = 1000; } break;
		case 11: Key(EKeys::B, true); ++TestN; break;
		case 12: { static int32 St_ = 0; if (St_ == 0 && TestT > 8.1f) { Key(EKeys::B, false); Press(305); Press(300); H->HP = 300; St_ = 1; } else if (St_ == 1 && TestT > 8.3f) { Shot(TEXT("input_shop.png")); Key(EKeys::Two, true); St_ = 2; } else if (St_ == 2 && TestT > 8.6f) { Key(EKeys::Two, false); const bool bOk = bShop && H->Find(5) == 0 && H->RegenT > 0 && H->Find(0) < 0; bShop = false; H->HP = H->MaxHP; H->Gold = 5000; H->Buy(8); const bool bMix = H->Buy(12) && H->Find(12) >= 0 && H->Find(5) < 0 && H->Find(8) < 0 && FMath::Abs(H->Gold - (5000 - 350 - 750)) < 60; H->Sell(H->Find(12)); H->Gold = 1000; UE_LOG(LogTemp, Display, TEXT("INPUT parts combine into an artefact %s"), bMix ? TEXT("OK") : TEXT("FAIL")); Say(TEXT("shop opens, sells a blade, a flask heals"), bOk); } } break;
		case 13:
			if (PauseN < 4)
			{
				if (PauseN == 0) { Key(EKeys::Escape, true); PauseN = 1; TestT = 60; }
				else if (PauseN == 1 && TestT > 60.3f) { Key(EKeys::Escape, false); UE_LOG(LogTemp, Display, TEXT("INPUT Esc pauses %s"), bMenu ? TEXT("OK") : TEXT("FAIL")); Shot(TEXT("input_pause.png")); PauseN = 2; }
				else if (PauseN == 2 && TestT > 60.8f) { Key(EKeys::Escape, true); PauseN = 3; }
				else if (PauseN == 3 && TestT > 61) { Key(EKeys::Escape, false); UE_LOG(LogTemp, Display, TEXT("INPUT Esc resumes %s"), bMenu ? TEXT("FAIL") : TEXT("OK")); PauseN = 4; }
				break;
			}
			for (AMobaUnit* U : TArray<AMobaUnit*>(ObjectPtrDecay(G->Units))) if (U->IsCreep()) U->Destroy();   // nobody else may take the last hit
			for (int32 i = 0; i < 5; ++i) if (G->Heroes[i] != H) { G->Heroes[i]->bBot = false; G->Heroes[i]->OrderStop(); G->Heroes[i]->SetActorLocation(FMobaMap::Ground(FMobaMap::CampAt(i + 6))); }
			{ AMobaUnit* U = G->Spawn(EKind::Sword, ETeam::Red, H->GetActorLocation() + FVector(-250, -400, 0)); U->HP = 60; U->StunT = 5; Prey = U; ++TestN; TestT = 20; } break;
		case 14: if (Prey.IsValid()) MouseTo(Prey->GetActorLocation() + FVector(0, 0, 60)); if (TestT > 20.15f) { TestV = H->LastHits; Key(EKeys::RightMouseButton, true); ++TestN; } break;
		case 15: if (TestT > 20.3f) { Key(EKeys::RightMouseButton, false); ++TestN; UE_LOG(LogTemp, Display, TEXT("INPUT after click: prey %s hp %.0f, order %d, target is prey %d"), Prey.IsValid() ? TEXT("exists") : TEXT("gone"), Prey.IsValid() ? Prey->HP : -1.f, int32(H->Order), H->Target == Prey); } break;
		case 16: if (Prey.IsValid() && !Prey->Alive() && PreyKiller == 0) { PreyKiller = 1; UE_LOG(LogTemp, Display, TEXT("INPUT prey killed by %s"), Prey->LastAttacker.IsValid() ? Def(Prey->LastAttacker->Kind).Asset : TEXT("?")); }
			 if (TestT > 23) { Say(TEXT("right click on creep attacks and pays gold"), H->LastHits > TestV); Shot(TEXT("input_play.png")); } break;
		case 17: { AMobaUnit* F = G->Heroes[5]; if (!bTurned) { bTurned = true; TestT = 40; F->bBot = false; F->OrderStop(); F->HP = F->MaxHP; F->SetActorLocation(H->GetActorLocation() - H->GetActorForwardVector() * 190); F->Seen[0] = true; H->OrderAttack(F); }
			if (FCString::Strncmp(H->Moving, TEXT("Turn"), 4) == 0) bBack = true;
			if (F->HP < F->MaxHP - 5 && F->LastAttacker != H) F->HP = F->MaxHP;   // the fountain bites too
			if (F->HP < F->MaxHP - 5) { Say(TEXT("turns on the spot before striking behind"), bBack); bBack = false; H->OrderMove(H->GetActorLocation() + (H->GetActorLocation() - F->GetActorLocation()) * 4); TestT = 40; } } break;
		case 18: { if (TestT > 40.35f) { const FVector V = (H->GetActorLocation() - G->Heroes[5]->GetActorLocation()).GetSafeNormal2D(); if (FVector::DotProduct(H->GetActorForwardVector(), V) < .8f) bBack = true; } if (TestT > 41) { Say(TEXT("runs facing its way after a blow"), !bBack && H->Order == EOrder::Move); bool bOk = !H->CanLearn(3) && !H->CanLearn(0);   // nothing to spend yet
			while (H->Level < 18) { H->AddXP(AMobaUnit::NeedXP(H->Level) + 1 - H->XP); if (H->Level == 2) bOk &= !H->CanLearn(0) && H->CanLearn(1) && !H->CanLearn(3); if (H->Level == 7) bOk &= H->CanLearn(3); } H->LearnAll(); for (int32 i = 0; i < 5; ++i) bOk &= H->Rank(i) == AMobaUnit::MaxRank(i); bOk &= H->Points == 0 && ShareXP(1) == 1 && 2 * ShareXP(2) > 1; UE_LOG(LogTemp, Display, TEXT("INPUT all skills reach mastery %s"), bOk ? TEXT("OK") : TEXT("FAIL")); } } break;
		case 19:
			if (!bBump) { bBump = true; TestT = 50; G->Heroes[5]->SetActorLocation(G->Heroes[5]->Home()); H->HP = H->MaxHP; AMobaUnit* B = nullptr; for (AMobaUnit* U : G->Units) if (U->Kind == EKind::Throne && U->Team == ETeam::Blue) B = U; H->SetActorLocation(FMobaMap::Ground(B->Spot() + FVector2D(700, 260))); H->OrderMove(B->GetActorLocation()); }
			else if (TestT > 54) Say(TEXT("a click on an own building stops beside it"), H->Order == EOrder::None); break;
		case 20:
			if (!bTrek) { bTrek = true; TestT = 60; TestP = FMobaMap::Ground(FMobaMap::CampAt(1)); H->OrderMove(TestP); }
			else if (TestT > 85 || FVector::Dist2D(H->GetActorLocation(), TestP) < 60) Say(TEXT("finds the way through the forest to a camp"), FVector::Dist2D(H->GetActorLocation(), TestP) < 60); break;
		case 21: for (AMobaUnit* U : TArray<AMobaUnit*>(ObjectPtrDecay(G->Units))) if (U->IsBuilding() && U->Team == ETeam::Red && U->Vulnerable()) { U->TakeHit(99999, nullptr); break; } if (G->Phase == EPhase::Over) { Say(TEXT("throne falls last, match won"), G->Winner == ETeam::Blue); TestT = 30; } break;
		case 22: if (TestT > 31) { Shot(TEXT("input_win.png")); ++TestN; } break;
		case 23: if (TestT > 32) { bReplayed = true; ++TestN; Key(EKeys::R, true); } break;
	}
}
/** -MobaNet on two machines (or two processes): the pair plays a short match, restarts it, then the guest leaves */
void AMobaPlayer::NetTest(float Dt)
{
	static bool bAgain = false; AMobaGame* G = GameOf(this); AMobaUnit* H = G->Me(); const bool bHost = HasAuthority(); TestT += Dt; 
	if (GetNetMode() == NM_Standalone)   // the same menu buttons a person presses
	{
		if (bAgain || TestT > 60) FPlatformMisc::RequestExit(false);
		else if (TestN == 0 && TestT > 3) { ++TestN; if (FParse::Param(FCommandLine::Get(), TEXT("MobaHost"))) Press(102); else { Address = TEXT("127.0.0.1"); Press(107); } }
		return;
	}
	auto Say = [&](const TCHAR* N, bool b) { UE_LOG(LogTemp, Display, TEXT("NET %s: %s %s"), bHost ? TEXT("host") : TEXT("guest"), N, b ? TEXT("OK") : TEXT("FAIL")); ++TestN; TestT = 0;
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("%s: %s %s\n"), bHost ? TEXT("host") : TEXT("guest"), N, b ? TEXT("OK") : TEXT("FAIL")), *(FPaths::ProjectSavedDir() / (bHost ? TEXT("net_host.txt") : TEXT("net_guest.txt"))), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append); };
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
	if (H && int32(G->Clock) / 6 != PauseN) { PauseN = int32(G->Clock) / 6; int32 M = 0, C = 0; for (const AMobaUnit* U : G->Units) if (U) { M += U->IsMonster(); C += U->IsCreep(); } UE_LOG(LogTemp, Display, TEXT("NET %s: clock %.1f units %d creeps %d monsters %d camps %x hero0 %s hero5 %s gold %.0f fx %d jump %.0f"), bHost ? TEXT("host") : TEXT("guest"), G->Clock, G->Units.Num(), C, M, G->CampMask, *G->Heroes[0]->Spot().ToString(), *G->Heroes[5]->Spot().ToString(), H->Gold, FxN, JumpMax); JumpMax = 0; }
	if (bHost)
	{
		AMobaSeat* Guest = nullptr; for (APlayerState* P : G->PlayerArray) if (AMobaSeat* S = Cast<AMobaSeat>(P); S && !S->bHost) Guest = S;
		if (bAgain) switch (TestN)
		{
			case 0: if (Guest && TestT > 4) { Say(TEXT("guest followed the restart"), G->Phase == EPhase::Select); Guest->Side = 1; Press(112); } else if (TestT > 60) { Say(TEXT("guest followed the restart"), false); FPlatformMisc::RequestExit(false); } break;
			case 1: if (!Guest || TestT > 40) { Say(TEXT("a bot replaced the guest who left"), !Guest && G->Heroes[5] && !G->Heroes.ContainsByPredicate([&](const TObjectPtr<AMobaUnit>& V) { return V && V->Team == ETeam::Red && (!V->bBot || !V->Who.IsEmpty()); })); } break;
			case 2: if (TestT > 3) FPlatformMisc::RequestExit(false); break;
		}
		else switch (TestN)
		{
			case 0: if (Guest && Guest->Side == 1 && TestT > 6) { Say(TEXT("guest in the lobby, enemy side, hunter"), Guest->Hero == 1); Press(112); } break;
			case 1: if (H && G->Clock > 4) { TestP = H->GetActorLocation(); S_Move(FMobaMap::Ground(H->Spot() + FVector2D(500, -500))); ++TestN; TestT = 0; } break;
			case 2: if (TestT > 3) Say(TEXT("host moves"), FVector::Dist2D(TestP, H->GetActorLocation()) > 400); break;
			case 3: if (G->Clock > 24) { S_Stop(); for (AMobaUnit* U : G->Units) if (U && U->Kind == EKind::Golem && U->Alive()) { Prey = U; break; } if (!Prey.IsValid()) { Say(TEXT("monsters are there"), false); Say(TEXT("skip"), false); break; } H->HP = H->MaxHP; H->SetActorLocation(FMobaMap::Ground(FMobaMap::Snap(Prey->Spot() + FVector2D(90, 90)))); TestP = Prey->GetActorLocation(); TestV = H->HP; ++TestN; TestT = 0; } break;
			case 4: if (TestT > 3 && H->Order != EOrder::Move && MoveT <= 0) { MoveT = 99; H->OrderMove(FMobaMap::Ground(FMobaMap::LaneAt(0, 3000))); } if (TestT > 7) { UE_LOG(LogTemp, Display, TEXT("NET host: monster ran %.0f, hero lost %.0f"), Prey.IsValid() ? FVector::Dist2D(TestP, Prey->GetActorLocation()) : -1.f, TestV - H->HP); Say(TEXT("forest monster chases and bites"), Prey.IsValid() && FVector::Dist2D(TestP, Prey->GetActorLocation()) > 120 && H->HP < TestV - 15); } break;
			case 5: if (G->Clock > 50) for (AMobaUnit* U : TArray<AMobaUnit*>(ObjectPtrDecay(G->Units))) if (U && U->IsBuilding() && U->Team == ETeam::Red && U->Alive() && U->Vulnerable()) { U->TakeHit(99999, nullptr); break; } if (G->Phase == EPhase::Over) { Say(TEXT("match won"), G->Winner == ETeam::Blue); } break;
			case 6: if (TestT > 6) { bAgain = true; ++TestN; Press(40); } break;
		}
		return;
	}
	if (H) { const float J = TestP2.IsZero() ? 0 : FVector::Dist2D(TestP2, H->GetActorLocation()); JumpMax = FMath::Max(JumpMax, J); TestP2 = H->GetActorLocation(); }
	if (bAgain) { if (H && G->Phase == EPhase::Play && G->Clock > 6 && G->Clock < 40) FPlatformMisc::RequestExit(false); return; }
	switch (TestN)
	{
		case 0: if (Seat() && TestT > 1) { S_Seat(1, 1, 0, true); ++TestN; TestT = 0; } break;
		case 1: if ((TestT > 1 && Seat()->Side == 1) || TestT > 8) { UE_LOG(LogTemp, Display, TEXT("NET guest seat: side %d hero %d role %d page %d"), Seat()->Side, Seat()->Hero, Seat()->Part, Page); Say(TEXT("seat reached the host and came back"), Seat()->Side == 1 && Seat()->Hero == 1 && Page == Lobby); Shot(TEXT("net_lobby.png")); } break;
		case 2: if (H && G->Clock > 4) { Say(TEXT("got a red hunter"), H->Team == ETeam::Red && H->Kind == EKind::Hunter && !H->bBot && G->MyTeam() == ETeam::Red && G->Units.Num() >= 30); TestP = H->GetActorLocation(); S_Move(FMobaMap::Ground(H->Spot() + FVector2D(-500, 500))); } break;
		case 3: if (TestT > 3) { Say(TEXT("own order moves the hero"), FVector::Dist2D(TestP, H->GetActorLocation()) > 400); TestV = H->Mana; Eye = H->GetActorLocation(); S_Learn(0); S_Learn(1); S_Cast(0, H->GetActorLocation() + FVector(-400, 0, 0)); S_Buy(107); } break;
		case 4: if ((TestT > 1 && H->Cool[0] > 0 && FxN > 0) || TestT > 5) { UE_LOG(LogTemp, Display, TEXT("NET guest: cool %.1f mana %.0f to %.0f boots %d gold %.0f"), H->Cool[0], TestV, H->Mana, H->Find(7) >= 0, H->Gold); UE_LOG(LogTemp, Display, TEXT("NET guest: rank %d %d points %d effects %d after %.1f s"), H->Rank(0), H->Rank(1), H->Points, FxN, TestT); Say(TEXT("learns one skill, casts, effects arrive"), H->Rank(0) == 1 && H->Rank(1) == 0 && H->Points == 0 && H->Cool[0] > 0 && H->Mana < TestV && FxN > 0); } break;
		case 5: if (G->Clock > 20) { int32 C = 0; for (const AMobaUnit* U : G->Units) C += U && U->IsCreep(); { int32 Bad = 0; for (const AMobaUnit* U : G->Units) if (U && !U->Wears()) ++Bad; UE_LOG(LogTemp, Display, TEXT("NET guest: everyone wears their own skin %s"), Bad ? TEXT("FAIL") : TEXT("OK")); } Say(TEXT("creeps are here and the fog hides the enemy"), C > 20 && !G->Sees(ETeam::Red, G->Heroes[0]) && G->Heroes[0]->IsHidden()); Shot(TEXT("net_play.png")); } break;
		case 6: if (G->Phase == EPhase::Over) { Say(TEXT("sees the end"), G->Winner == ETeam::Blue); } break;
		case 7: if (TestT > 1) { Shot(TEXT("net_over.png")); bAgain = true; ++TestN; } break;
	}
}
AMobaUnit* AMobaPlayer::Pick(FVector& P) const
{
	FVector O, D; if (!DeprojectMousePositionToWorld(O, D) || D.Z >= -.01f) return nullptr;
	P = O + D * (-O.Z / D.Z); for (int32 i = 0; i < 5; ++i) P = O + D * ((FMobaMap::Height(P.X, P.Y) - O.Z) / D.Z);   // meet the uneven ground
	AMobaUnit* Best = nullptr; float BestD = 1e9f;
	for (AMobaUnit* U : GameOf(this)->Units)
	{
		if (!U || !U->Alive() || U == GameOf(this)->Me() || !GameOf(this)->Sees(GameOf(this)->MyTeam(), U)) continue;
		FVector A, B; const FVector L = U->GetActorLocation(); FMath::SegmentDistToSegmentSafe(O, O + D * 9000, L, L + FVector(0, 0, Def(U->Kind).Height), A, B);
		const float Q = FVector::Dist(A, B) / (Def(U->Kind).Radius + (U->IsHero() ? 52 : U->IsBuilding() ? 24 : 38)); if (Q < 1 && Q < BestD) { BestD = Q; Best = U; }
	}
	return Best;
}
/** light, shadows and effects follow the quality; the picture is drawn smaller and upscaled */
void AMobaPlayer::Graphics()
{
	const int32 Q = Opt[Quality]; const bool bBest = Q == 4;   // seen from above, traced light looks the same as plain light and costs a third of the frame: only the best level pays for it
	for (const TCHAR* C : {TEXT("sg.GlobalIlluminationQuality"), TEXT("sg.ReflectionQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.EffectsQuality")}) ConsoleCommand(FString::Printf(TEXT("%s %d"), C, FMath::Min(Q, 3)));
	struct FVar { const TCHAR* Name; int32 V; };
	for (const FVar& V : {FVar{TEXT("r.DynamicGlobalIlluminationMethod"), bBest ? 1 : 0}, {TEXT("r.ReflectionMethod"), bBest ? 1 : Q == 3 ? 2 : 0}, {TEXT("r.DistanceFieldShadowing"), bBest}, {TEXT("r.VolumetricFog"), Q > 0}, {TEXT("r.VolumetricFog.GridPixelSize"), bBest ? 8 : 16}, {TEXT("r.VolumetricFog.GridSizeZ"), bBest ? 128 : 64},
		{TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"), bBest ? 8 : Q > 1 ? 4 : 0}, {TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"), bBest ? 4 : 2}, {TEXT("r.AntiAliasingMethod"), Q > 1 ? 4 : 2}, {TEXT("r.TSR.History.ScreenPercentage"), bBest ? 200 : 100}, {TEXT("r.TSR.History.UpdateQuality"), bBest ? 3 : 1}, {TEXT("r.TSR.RejectionAntiAliasingQuality"), bBest ? 2 : 1}, {TEXT("r.TSR.ShadingRejection.Flickering"), bBest}, {TEXT("r.TSR.Resurrection"), bBest}})
		ConsoleCommand(FString::Printf(TEXT("%s %d"), V.Name, V.V));
	ConsoleCommand(FString::Printf(TEXT("r.ScreenPercentage %d"), Percent(Opt[Scale]))); ConsoleCommand(FString::Printf(TEXT("t.MaxFPS %d"), Caps[Opt[FpsCap]]));
}
void AMobaPlayer::Press(int32 B)
{
	AMobaGame* G = GameOf(this); AMobaUnit* H = G->Me();
	const FString Map = TEXT("/Game/Maps/Lane"); AMobaSeat* S = Seat(); if (B >= 30) G->Ui(TEXT("Click"));
	if (B >= 30 && B < 30 + HeroNum) { if (S) S_Seat(B - 30, S->Side, S->bRolePicked ? S->Part : RoleOf(EKind(B - 30)), S->bRolePicked); return; }
	if (B >= 300) { if (H && G->Phase == EPhase::Play) S_Buy(100 + B - 300); return; }
	if (B >= 200) { Wait = B - 200; KeyNote.Reset(); return; }
	if (B >= 130)
	{
		const int32 O = (B - 130) / 2, Up = (B & 1) ? 1 : -1; if (O >= OptNum) return; Opt[O] = Opts[O].Max == 1 ? 1 - Opt[O] : FMath::Clamp(Opt[O] + Up, 0, Opts[O].Max);
		if (O == Quality) Opt[Scale] = ScaleOf[Opt[O]]; if (O == CurSet || O == CurSize) Cursors(); else if (Opts[O].Tab == 1) Graphics(); SaveSettings(); return;
	}
	switch (B)
	{
		case 120: case 121: case 122: Tab = B - 120; KeyNote.Reset(); return;
		case 123: Defaults(Tab); KeyNote.Reset(); Graphics(); Cursors(); SaveSettings(); return;
		case 110: case 111: if (S) S_Seat(S->Hero, B - 110, S->Part, S->bRolePicked); return;
		case 113: case 114: case 115: case 116: case 117: if (S) S_Seat(S->Hero, S->Side, B - 113, true); return;
		case 118: S_Bots((G->BotLevel + 1) % 3); return;
		case 112: S_Start(); return;
		case 40: if (GetNetMode() == NM_ListenServer) GetWorld()->ServerTravel(Map + TEXT("?listen")); else if (GetNetMode() == NM_Standalone) UGameplayStatics::OpenLevel(this, FName(*Map)); return;
		case 50: bMenu = false; if (GetNetMode() == NM_Standalone) UGameplayStatics::SetGamePaused(this, false); return;
		case 51: FPlatformMisc::RequestExit(false); return;
		case 53: UGameplayStatics::OpenLevel(this, FName(*Map)); return;
		case 56: if (UGameUserSettings* U = GEngine->GetGameUserSettings()) { const bool bFull = U->GetFullscreenMode() != EWindowMode::Windowed; U->SetFullscreenMode(bFull ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen); U->SetScreenResolution(bFull ? U->GetDesktopResolution() * 3 / 4 : U->GetDesktopResolution()); U->ApplyResolutionSettings(false); U->SaveSettings(); } return;
		case 101: Notice.Reset(); Page = Lobby; return;
		case 102: Notice.Reset(); UGameplayStatics::OpenLevel(this, FName(*Map), true, TEXT("listen")); return;
		case 103: Notice.Reset(); Page = Join; return;
		case 104: Page = Settings; return;
		case 105: if (GetNetMode() != NM_Standalone && G->Phase == EPhase::Select && Page == Lobby) UGameplayStatics::OpenLevel(this, FName(*Map)); else Page = GetNetMode() == NM_Standalone ? Main : Lobby; bJoining = false; return;
		case 106: Page = Help; return;
		case 107: if (Address.Len() > 6) { SaveSettings(); Notice.Reset(); bJoining = true; ClientTravel(Address, TRAVEL_Absolute); } return;
	}
	if (!H || G->Phase != EPhase::Play) return;
	if (B >= 60 && B < 65) { S_Learn(B - 60); return; }
	if (B < 4) { FVector P = H->GetActorLocation(); Pick(P); S_Cast(B, P); }
	else if (B >= 10 && B < 16) { FVector P = H->GetActorLocation(); if (!Pick(P)) { FVector Q; if (GetHUD()) { FVector2D M; if (GetMousePosition(M.X, M.Y) && CastChecked<AMobaHUD>(GetHUD())->MapAt(M, Q)) P = Q; } } S_Use(B - 10, P); }
	else if (B == 16) { FVector P = H->Home(), Q; Pick(P); FVector2D M; if (GetHUD() && GetMousePosition(M.X, M.Y)) { if (CastChecked<AMobaHUD>(GetHUD())->MapAt(M, Q)) P = Q; else if (CastChecked<AMobaHUD>(GetHUD())->ButtonAt(M) >= 0) P = H->Home(); } S_Tele(P); }
	else if (B == 24) { bShop = !bShop; Held_ = -1; }
	else if (B == 25) S_Team(0, FVector::ZeroVector); else if (B == 26) S_Team(1, FVector::ZeroVector); else if (B == 27) S_Team(2, FVector::ZeroVector);
	else if (B == 28)
	{
		// the item saved up for, or a part of it that is affordable now
		if (Wish < 0) { bShop = true; return; } if (!H->Refuse(Wish)) { S_Buy(100 + Wish); Wish = -1; return; }
		for (int32 Q : {Item(Wish).A, Item(Wish).B}) if (Q >= 0 && H->Find(Q) < 0 && !H->Refuse(Q)) { S_Buy(100 + Q); return; } G->Ui(TEXT("Error"), .5f);
	}
	else if (B >= 70 && B < 73) Style = B - 70;
	else if (B >= 20 && B < 23) S_Buy(B);
}
void AMobaPlayer::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt); AMobaGame* G = GameOf(this); if (!G) return;
	if (bInputTest) InputTest(Dt); if (bNetTest) NetTest(Dt);
	if (FApp::HasFocus()) FApp::SetVolumeMultiplier(Opt[Vol] / 10.f);
	if (Wait >= 0) { Pointer(true); Listen(); return; }
	if (Hit(Mute)) { G->bMute = !G->bMute; G->Hear(G->bMute ? TEXT("Звук выключен") : TEXT("Звук включён")); }
	if (WasInputKeyJustPressed(EKeys::Escape) && bShop) { bShop = false; Held_ = -1; } else if (WasInputKeyJustPressed(EKeys::Escape)) { if (G->Phase != EPhase::Select) { bMenu = !bMenu; Page = Main; if (GetNetMode() == NM_Standalone) UGameplayStatics::SetGamePaused(this, bMenu); } else if (Page != Main) Press(105); }
	bScore = Held(Scores); if (G->Phase == EPhase::Play) Portrait(Dt); else bFace = false;
	if (const AMobaCamera* C = Cast<AMobaCamera>(GetPawn()); C && GetNetMode() == NM_Client && (EyeT -= Dt) <= 0) { EyeT = .25f; S_Eye(C->Focus); }
	FVector2D M; float X = 0, Y = 0; const bool bMouse = GetMousePosition(X, Y); M = FVector2D(X, Y); const int32 Over = GetHUD() ? CastChecked<AMobaHUD>(GetHUD())->ButtonAt(M) : -1;
	Pointer(bMenu || G->Phase != EPhase::Play || Over >= 0);
	if (Over >= 10 && Over < 16 && G->Phase == EPhase::Play && G->Me())
	{
		// the bag: with the shop open the left button carries things between slots and the right one sells
		const int32 Slot = Over - 10; if (bShop && WasInputKeyJustPressed(EKeys::RightMouseButton)) { S_Sell(Slot); return; }
		if (bShop && WasInputKeyJustPressed(EKeys::LeftMouseButton)) { if (Held_ < 0) Held_ = G->Me()->Bag[Slot] ? Slot : -1; else { S_Swap(Held_, Slot); Held_ = -1; } return; }
	}
	if (Over >= 300 && WasInputKeyJustPressed(EKeys::RightMouseButton)) { Wish = Wish == Over - 300 ? -1 : Over - 300; G->Ui(TEXT("Click")); return; }   // right click: save up for it
	if (WasInputKeyJustPressed(EKeys::LeftMouseButton) && Over >= 0) { if (Over != 99) Press(Over); return; }
	if (bMenu) return;
	if (G->Phase == EPhase::Play) MoveCamera(Dt, M, bMouse);
	if (G->Phase == EPhase::Select && Page == Join) { Typing(); return; }
	if (G->Phase == EPhase::Select) { if (Page != Lobby) return; if (WasInputKeyJustPressed(EKeys::One)) Press(30); if (WasInputKeyJustPressed(EKeys::Two)) Press(31); return; }
	if (G->Phase == EPhase::Over) { if (WasInputKeyJustPressed(EKeys::R)) Press(40); return; }
	MoveT -= Dt;
	AMobaUnit* H = G->Me(); FVector P = FVector::ZeroVector; AMobaUnit* U = Pick(P); Hover = Over < 0 ? U : nullptr; UpdateHalo(); if (!H || H->bBot) return; if (!H->Alive() && Look == H) Look = nullptr;
	const bool bAlt = IsInputKeyDown(EKeys::LeftAlt) || IsInputKeyDown(EKeys::RightAlt); FVector MapP; const bool bMap = GetHUD() && CastChecked<AMobaHUD>(GetHUD())->MapAt(M, MapP);
	if (WasInputKeyJustPressed(EKeys::RightMouseButton)) bSweepAim = false;
	if (WasInputKeyJustPressed(EKeys::LeftMouseButton) && Over < 0)
	{
		if (bAlt) { S_Team(3, bMap ? MapP : P); return; }
		if (bSweepAim) { bSweepAim = false; if (!bMap && U && U->Team != H->Team && U->Exposed()) S_Attack(U); else S_Sweep(bMap ? MapP : P); G->Ring(bMap ? MapP : P, 45, FLinearColor(1, .35f, .1f), .4f); return; }
		if (!bMap) Look = U && U->IsHero() ? U : nullptr;   // whose portrait to show
	}
	if (Hit(EAct::Sweep)) bSweepAim = true;
	if (Hit(EAct::Tele)) Press(16); if (Hit(EAct::Quick)) Press(28); if (Hit(EAct::Fortress)) Press(25); if (Hit(EAct::CartLane)) Press(26);
	if (bMap) { if (WasInputKeyJustPressed(EKeys::RightMouseButton)) { S_Move(MapP); G->Ping = {MapP, G->Clock}; } }
	else if (WasInputKeyJustPressed(EKeys::RightMouseButton) && Over < 0)
	{
		if (U && (U->Team != H->Team ? U->Exposed() : H->CanDeny(U))) { S_Attack(U); G->Ring(U->GetActorLocation(), Def(U->Kind).Radius + 25, FLinearColor(1, .2f, .1f), .35f); }
		else { S_Move(P); MoveT = .12f; G->Ring(P, 45, FLinearColor(.3f, 1, .4f), .35f); }
	}
	else if (IsInputKeyDown(EKeys::RightMouseButton) && Over < 0 && !U && MoveT <= 0 && GetInputKeyTimeDown(EKeys::RightMouseButton) > .25f) { MoveT = .12f; S_Move(P); }
	if (Hit(EAct::Stop)) S_Stop();
	const bool bCtrl = IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl);   // with Ctrl a skill key learns instead of casting
	for (int32 i = 0; i < 4; ++i) if (Hit(EAct(SkillQ + i))) Press(bCtrl ? 60 + i : i);
	for (int32 i = 0; i < 6; ++i) if (Hit(EAct(Item1 + i))) Press(10 + i);
	if (Hit(EAct::Shop)) { bShop = !bShop; Held_ = -1; G->Ui(TEXT("Click")); }
}

void AMobaPlayer::UpdateHalo()
{
	AMobaUnit* U = Hover.Get(); AMobaGame* G = GameOf(this); const AMobaUnit* H = G->Me();
	if (!Halo) { Halo = G->Effect(3, FVector::ZeroVector, TEXT("/Engine/BasicShapes/Plane.Plane"), TEXT("M_Ring"), FLinearColor::White, FVector(1), 1e9f); if (!Halo) return; }
	const bool bShow = U && U->Alive() && H; Halo->SetActorHiddenInGame(!bShow); if (!bShow) return;
	const FLinearColor C = U->Team != H->Team ? (U->Exposed() ? FLinearColor(1, .10f, .04f) : FLinearColor(.4f, .4f, .4f)) : H->CanDeny(U) ? FLinearColor(.6f, .25f, 1) : FLinearColor(.1f, .8f, .5f);
	Halo->SetActorLocation(U->GetActorLocation() + FVector(0, 0, 9)); Halo->SetActorScale3D(FVector((Def(U->Kind).Radius + 26) / 50 * (1 + .04f * FMath::Sin(GetWorld()->GetTimeSeconds() * 7)))); Halo->Mat->SetVectorParameterValue("Color", C); Halo->Mat->SetScalarParameterValue("Fill", .22f);
}
/** Dota-style: free camera, screen edges, keys, middle-button drag, minimap; one key holds it on the hero, another locks it there */
void AMobaPlayer::MoveCamera(float Dt, const FVector2D& M, bool bMouse)
{
	AMobaCamera* C = Cast<AMobaCamera>(GetPawn()); AMobaUnit* H = GameOf(this)->Me(); if (!C || !H) return;
	if (WasInputKeyJustPressed(EKeys::MouseScrollUp)) C->Want = FMath::Max(1300.f, C->Want - 200);
	if (WasInputKeyJustPressed(EKeys::MouseScrollDown)) C->Want = FMath::Min(3300.f, C->Want + 200);
	if (Hit(Follow)) { C->bLock = !C->bLock; GameOf(this)->Say(C->bLock ? TEXT("Камера следует за героем") : TEXT("Свободная камера")); }
	if (H->Alive() && !bWasAlive) C->Center(H->GetActorLocation(), true);   // match start and respawn
	bWasAlive = H->Alive();
	if (C->bTour) return;
	if (H->Alive() && (C->bLock || H->bBot || Held(EAct::Center))) { C->Center(H->GetActorLocation(), false); return; }
	int32 W = 0, Ht = 0; GetViewportSize(W, Ht); FVector World;
	if (bMouse && !bSweepAim && !IsInputKeyDown(EKeys::LeftAlt) && IsInputKeyDown(EKeys::LeftMouseButton) && CastChecked<AMobaHUD>(GetHUD())->MapAt(M, World)) { C->Center(World, false); return; }
	if (bMouse && WasInputKeyJustPressed(EKeys::MiddleMouseButton)) Drag = M;
	if (bMouse && IsInputKeyDown(EKeys::MiddleMouseButton)) { const FVector2D D = M - Drag; Drag = M; const float K = C->Zoom * .93f / FMath::Max(1, W); C->Goal += FVector(-D.X * K, -D.Y * K * 1.18f, 0); C->Focus = C->Goal; return; }
	FVector2D V(0, 0); const float E = CastChecked<AMobaHUD>(GetHUD())->MapAt(M, World) ? -5 : FMath::Max(6.f, Ht * .012f);   // the minimap sits in the corner: no edge scroll over it
	bMouse &= Opt[Edge] > 0;
	if (Held(CamLeft) || (bMouse && M.X <= E)) V.X -= 1; if (Held(CamRight) || (bMouse && M.X >= W - 1 - E)) V.X += 1;
	if (Held(CamUp) || (bMouse && M.Y <= E)) V.Y -= 1; if (Held(CamDown) || (bMouse && M.Y >= Ht - 1 - E)) V.Y += 1;
	if (!V.IsZero()) { V.Normalize(); C->Goal += FVector(V.X, V.Y, 0) * Dt * 600 * (Opt[CamSpeed] + .5f * !Opt[CamSpeed]) * C->Zoom / 2500; }
}

// ---------------------------------------------------------------- HUD, laid out for a 1080p-high screen and scaled by K
static const FLinearColor Ink(.012f, .018f, .024f, .86f), Gold(1, .76f, .22f), Dim(.55f, .6f, .65f), BlueC(.1f, .72f, .62f), RedC(.9f, .16f, .08f);

void AMobaHUD::Box(float X, float Y, float W, float H, FLinearColor C) { FCanvasTileItem T(FVector2D(X, Y) * K, FVector2D(W, H) * K, C); T.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(T); }
void AMobaHUD::Text(const FString& S, float X, float Y, float Size, FLinearColor C, int32 Align, bool bBold)
{
	static TWeakObjectPtr<UFont> Font; if (!Font.IsValid()) Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	// words in an old hand, numbers in a plain one: a number has to be read at a glance
	struct FFace { TSharedPtr<FStandaloneCompositeFont> F; explicit FFace(const TCHAR* N) { const FString D = FPaths::ProjectContentDir() / TEXT("Fonts") / N; if (FPaths::FileExists(D)) F = MakeShared<FStandaloneCompositeFont>(NAME_None, D, EFontHinting::Default, EFontLoadingPolicy::LazyLoad); } };
	static const FFace Head(TEXT("RuslanDisplay.ttf")), Plain(TEXT("Philosopher-Regular.ttf")), Heavy(TEXT("Philosopher-Bold.ttf"));
	bool bWords = false; for (TCHAR Ch : S) if (FChar::IsAlpha(Ch)) { bWords = true; break; } const TSharedPtr<FStandaloneCompositeFont>& Fc = Size >= 26 ? Head.F : bBold ? Heavy.F : Plain.F; const int32 Pt = FMath::Max(7, FMath::RoundToInt(Size * K * (bWords && Size < 26 ? .82f : .75f)));
	FCanvasTextItem T(FVector2D(X, Y + (bWords && Size >= 26 && Head.F ? Size * .13f : 0)) * K, FText::FromString(S), Font.Get(), C); if (bWords && Fc) T.SlateFontInfo = FSlateFontInfo(Fc, Pt); else T.SlateFontInfo = FSlateFontInfo(Font.Get(), Pt, bBold ? "Bold" : "Regular"); T.EnableShadow(FLinearColor(0, 0, 0, .8f)); T.bCentreX = Align == 1; Canvas->DrawItem(T);
}
UTexture2D* AMobaHUD::Art(const FString& N)
{
	TObjectPtr<UTexture2D>& T = Icons.FindOrAdd(N); if (!T) { const FString D = N.StartsWith(TEXT("I_")) ? TEXT("Icons") : TEXT("UI"); T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/%s/%s.%s"), *D, *N, *N)); } return T;
}
void AMobaHUD::Pic(const FString& N, float X, float Y, float W, float H, FLinearColor C)
{
	UTexture2D* T = Art(N); if (!T || !T->GetResource()) return; FCanvasTileItem I(FVector2D(X, Y) * K, T->GetResource(), FVector2D(W, H) * K, C); I.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(I);
}
void AMobaHUD::Icon(const FString& N, float X, float Y, float S, float L) { Pic(TEXT("I_") + N, X, Y, S, S, FLinearColor(L, L, L)); Pic(TEXT("I_Glass"), X, Y, S, S); }
void AMobaHUD::Fill(float X, float Y, float W, float H, float V, FLinearColor C, float G)
{
	V = FMath::Clamp(V, 0.f, 1.f); if (G > V) Pic(TEXT("I_Bar"), X + W * V, Y, W * (FMath::Min(G, 1.f) - V), H, FLinearColor(1, .82f, .6f, .9f)); Pic(TEXT("I_Bar"), X, Y, W * V, H, C);
	if (V > .01f && V < .995f) Box(X + W * V - 1.5f, Y, 1.5f, H, FLinearColor(1, 1, 1, .55f));
}
bool AMobaHUD::MapAt(const FVector2D& M, FVector& W) const
{
	if (!MapBox.bIsValid || !MapBox.IsInside(M)) return false;
	W = FMobaMap::FromMap((M - MapBox.Min) / MapBox.GetSize()); return true;
}
int32 AMobaHUD::ButtonAt(const FVector2D& M) const { for (const auto& B : Buttons) if (B.Value.IsInside(M)) return B.Key; return -1; }
/** plate button for menus: art, key, title, note */
void AMobaHUD::Button(int32 Id, float X, float Y, float W, float H, const FString& Key, const FString& Title, const FString& Sub, bool bOn, float)
{
	float MX = 0, MY = 0; if (PlayerOwner) PlayerOwner->GetMousePosition(MX, MY); const FBox2D R(FVector2D(X, Y) * K, FVector2D(X + W, Y + H) * K); const bool bHot = R.IsInside(FVector2D(MX, MY)); Buttons.Add({Id, R});
	Pic(TEXT("Button"), X, Y, W, H, bHot ? FLinearColor(1.5f, 1.45f, 1.3f) : FLinearColor::White); if (!Key.IsEmpty()) Text(Key, X + 26, Y + 16, 16, Gold); Text(Title, X + W / 2, Y + H / 2 - (Sub.IsEmpty() ? 13 : 22), 21, bOn ? FLinearColor::White : Dim, 1); if (!Sub.IsEmpty()) Text(Sub, X + W / 2, Y + H / 2 + 6, 14, Dim, 1, false);
}
void AMobaHUD::Bars(AMobaGame* G, AMobaUnit* Me)
{
	const AMobaPlayer* PC = Cast<AMobaPlayer>(PlayerOwner);
	for (AMobaUnit* U : G->Units)
	{
		if (!U || !U->Alive()) continue;
		if (Me && !G->Sees(Me->Team, U)) continue; if (PlayerOwner && PlayerOwner->GetPawn() && FVector::Dist2D(U->GetActorLocation(), CastChecked<AMobaCamera>(PlayerOwner->GetPawn())->Focus) > 5200) continue;
		const FVector P = Project(U->GetActorLocation() + FVector(0, 0, Def(U->Kind).Height + (U->IsCreep() ? 25 : 45))) / K; if (P.Z <= 0) continue;
		const bool bAlly = !Me || U->Team == Me->Team, bHover = PC && PC->Hover.Get() == U; const float W = U->IsHero() ? 128 : U->Kind == EKind::Boss ? 260 : U->Kind == EKind::Fountain ? 0 : U->IsBuilding() ? 170 : U->Kind == EKind::Golem ? 92 : U->Kind == EKind::Caravan ? 104 : 66, H = U->IsHero() ? 15 : U->IsBuilding() ? 13 : 8, X = P.X - W / 2, Y = P.Y, F = U->HP / U->MaxHP; if (W <= 0) continue;
		if (U->IsBuilding() && U->Vulnerable() && !bAlly && !U->Exposed()) Text(TEXT("нужны крипы"), P.X, Y - 24, 15, FLinearColor(.75f, .78f, .82f), 1, false); if (U->Kind == EKind::Caravan) Text(TEXT("Караван"), P.X, Y - 24, 15, bAlly ? BlueC : RedC, 1);
		Box(X - 3, Y - 3, W + 6, H + (U->IsHero() ? 13 : 6), bHover ? FLinearColor(.9f, .75f, .35f, .95f) : FLinearColor(.005f, .006f, .008f, .92f)); Box(X - 1, Y - 1, W + 2, H + (U->IsHero() ? 9 : 2), FLinearColor(.02f, .022f, .026f));
		const bool bLast = Me && (U->IsCreep() || U->IsMonster()) && U->HP <= Me->Damage() && (U->Team != Me->Team || Me->CanDeny(U));
		Fill(X, Y, W, H, F, !U->Vulnerable() || (U->IsBuilding() && !bAlly && !U->Exposed()) ? FLinearColor(.35f, .37f, .4f) : bLast ? FLinearColor(1, .7f, .12f) : bAlly ? (U == Me ? FLinearColor(.18f, .80f, .16f) : FLinearColor(.08f, .68f, .52f)) : U->IsMonster() ? FLinearColor(.80f, .46f, .08f) : FLinearColor(.86f, .11f, .05f), U->Ghost);
		if (U->IsHero())
		{
			for (float Q = 200; Q < U->MaxHP; Q += 200) Box(X + W * Q / U->MaxHP, Y, 1.5f, H * (FMath::Fmod(Q, 1000.f) < 1 ? 1.f : .5f), FLinearColor(0, 0, 0, .75f)); Fill(X, Y + H + 2, W, 5, U->Mana / U->MaxMana, FLinearColor(.12f, .34f, 1));
			Box(X - 29, Y - 3, 25, 28, FLinearColor(.005f, .006f, .008f, .92f)); Text(FString::FromInt(U->Level), X - 16, Y + 1, 17, Gold, 1); if (U->HasTrophy()) Pic(TEXT("I_Trophy"), X + W + 5, Y - 4, 28, 28); if (U->Shield > 0) Box(X, Y, W * FMath::Min(1.f, U->Shield / U->MaxHP), 4, FLinearColor(.8f, 1, .9f, .9f)); const TCHAR* Bad = U->StunT > 0 ? TEXT("ОГЛУШЁН") : U->RootT > 0 ? TEXT("КОРНИ") : U->SilenceT > 0 ? TEXT("НЕМОТА") : U->ChannelT > 0 ? TEXT("ПЕРЕНОС") : nullptr; Text(Bad ? Bad : U->Who.IsEmpty() ? Def(U->Kind).Title : *U->Who, P.X, Y - 26, 16, Bad ? FLinearColor(1, .8f, .2f) : FLinearColor::White, 1);
		}
	}
	for (const FFloatText& T : G->Texts) { const FVector P = Project(T.P + FVector(0, 0, T.T * 90)) / K; FLinearColor C = T.C; C.A = FMath::Clamp(2.2f - T.T * 2, 0.f, 1.f); if (P.Z > 0) Text(T.S, P.X, P.Y, T.Size * (1 + .5f * FMath::Max(0.f, .15f - T.T) / .15f), C, 1); }
}
void AMobaHUD::Map(AMobaGame* G)
{
	const float Z = .84f, FX = 6, FY = Canvas->SizeY / K - 300 * Z - 6, X = FX + 20 * Z, Y = FY + 20 * Z, W = 260 * Z, H = W; MapBox = FBox2D(FVector2D(X, Y) * K, FVector2D(X + W, Y + H) * K);
	auto At = [&](const FVector& P) { const FVector2D M = FMobaMap::ToMap(P); return FVector2D(X + W * M.X, Y + H * M.Y); };
	Box(X, Y, W, H, FLinearColor(.02f, .035f, .02f)); if (G->MapShot && G->MapShot->GetResource()) { FCanvasTileItem I(FVector2D(X, Y) * K, G->MapShot->GetResource(), FVector2D(W, H) * K, FLinearColor(1.1f, 1.12f, 1.05f)); I.BlendMode = SE_BLEND_Opaque; Canvas->DrawItem(I); }
	if (G->Phase == EPhase::Play && G->FogTex && G->FogTex->GetResource()) { FCanvasTileItem I(FVector2D(X, Y) * K, G->FogTex->GetResource(), FVector2D(W, H) * K, FLinearColor(0, 0, 0, .58f)); I.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(I); }
	for (int32 i = 0; i < FMobaMap::CampNum(); ++i) if (G->CampMask & 1 << i) { const FVector2D P = At(FVector(FMobaMap::CampAt(i), 0)); Pic(TEXT("I_M_Camp"), P.X - 5, P.Y - 5, 10, 10); }
	if (IsValid(G->Boss) && G->Boss->Alive()) { const FVector2D P = At(G->Boss->GetActorLocation()); Pic(TEXT("I_M_BossMark"), P.X - 9, P.Y - 9, 18, 18); }
	if (G->bTrophyOnGround) { const FVector2D P = At(G->TrophyAt); const float Q = 18 + 4 * FMath::Sin(G->Clock * 5); Pic(TEXT("I_Trophy"), P.X - Q / 2, P.Y - Q / 2, Q, Q); }
	for (const AMobaThing* Th : G->Things) if (Th && (Th->Type == EThing::Rune || (Th->Type == EThing::Ward && Th->Team == G->MyTeam()))) { const FVector2D P = At(Th->GetActorLocation()); const float Q = Th->Type == EThing::Rune ? 17 : 12; Pic(Th->Type == EThing::Rune ? FString::Printf(TEXT("I_Rune_%d"), Th->Sub) : FString(TEXT("I_G_2")), P.X - Q / 2, P.Y - Q / 2, Q, Q); }
	const float Now = G->Clock;
	for (int32 Pass = 0; Pass < 3; ++Pass) for (AMobaUnit* U : G->Units)
	{
		if (!U || !U->Alive() || U->IsMonster() || U->Kind == EKind::Fountain || Pass != (U->IsBuilding() ? 0 : U->IsHero() ? 2 : 1) || !G->Sees(G->MyTeam(), U)) continue;
		if (U->Kind == EKind::Caravan) { const FVector2D Q = At(U->GetActorLocation()); Pic(TEXT("I_Cart"), Q.X - 9, Q.Y - 9, 18, 18); for (int32 e = 0; e < 4; ++e) Box(Q.X - 9 + (e == 1 ? 17 : 0), Q.Y - 9 + (e == 3 ? 17 : 0), e < 2 ? 1.5f : 18, e < 2 ? 18 : 1.5f, U->Team == ETeam::Blue ? BlueC : RedC); continue; }
		const float S = U->Kind == EKind::Throne ? 22 : U->Kind == EKind::Barrack ? 9 : U->IsBuilding() ? 15 : U == G->Me() ? 25 : U->IsHero() ? 20 : 5; const FVector2D P = At(U->GetActorLocation()); const FString N = FString::Printf(TEXT("I_M_%s_%s"), U->Kind == EKind::Throne ? TEXT("Throne") : U->IsBuilding() ? TEXT("Tower") : U->IsHero() ? Def(U->Kind).Asset : TEXT("Dot"), U->Team == ETeam::Blue ? TEXT("B") : TEXT("R"));
		if (U->IsBuilding() && U->GetWorld()->GetTimeSeconds() - U->LastHitT < 2) { const float Q = FMath::Frac(Now * 1.6f), R = S * (.8f + Q); Pic(TEXT("I_M_Ping"), P.X - R / 2, P.Y - R / 2, R, R, FLinearColor(1, .25f, .1f, 1 - Q)); }
		if (U->IsHero()) { const FVector2D D = (At(U->GetActorLocation() + U->GetActorForwardVector() * 100) - P).GetSafeNormal(); const FVector2D T = P + D * (S * .5f + 6), O = FVector2D(-D.Y, D.X) * 5; FCanvasTriangleItem Tr(T * K, (P + D * (S * .5f - 1) + O) * K, (P + D * (S * .5f - 1) - O) * K, GWhiteTexture); Tr.SetColor(FLinearColor::White); Canvas->DrawItem(Tr); }
		Pic(N, P.X - S / 2, P.Y - S / 2, S, S, U->Vulnerable() ? FLinearColor::White : FLinearColor(.6f, .6f, .6f));
		if (U->IsBuilding() && U->HP < U->MaxHP) { Box(P.X - 8, P.Y + S / 2, 16, 3, FLinearColor(0, 0, 0, .9f)); Box(P.X - 7.5f, P.Y + S / 2 + .5f, 15 * U->HP / U->MaxHP, 2, U->Team == ETeam::Blue ? BlueC : RedC); }
	}
	if (const float T = Now - G->Ping.Value; T < 1.5f) { const FVector2D P = At(G->Ping.Key); const float Q = FMath::Frac(T * 1.4f), R = 10 + 28 * Q; Pic(TEXT("I_M_Ping"), P.X - R / 2, P.Y - R / 2, R, R, FLinearColor(1, .9f, .3f, 1 - Q)); }
	// what the camera sees
	if (PlayerOwner && G->Phase != EPhase::Select)
	{
		const FVector2D C[4] = {FVector2D(0, 0), FVector2D(Canvas->SizeX, 0), FVector2D(Canvas->SizeX, Canvas->SizeY), FVector2D(0, Canvas->SizeY)}; FVector2D Q[4]; bool bOk = true;
		for (int32 i = 0; i < 4; ++i) { FVector O, D; bOk &= PlayerOwner->DeprojectScreenPositionToWorld(C[i].X, C[i].Y, O, D) && D.Z < -.05f; if (!bOk) break; Q[i] = At(O - D * (O.Z / D.Z)); Q[i].X = FMath::Clamp(Q[i].X, X, X + W); Q[i].Y = FMath::Clamp(Q[i].Y, Y, Y + H); }
		if (bOk) for (int32 i = 0; i < 4; ++i) { FCanvasLineItem Li(Q[i] * K, Q[(i + 1) % 4] * K); Li.SetColor(FLinearColor(1, 1, 1, .9f)); Li.LineThickness = 2 * K; Li.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(Li); }
	}
	Pic(TEXT("I_Glass"), X, Y, W, H); Pic(TEXT("MapFrame"), FX, FY, 300 * Z, 300 * Z);
}
void AMobaHUD::Panel(AMobaGame* G, AMobaUnit* H)
{ const AMobaPlayer* PC = CastChecked<AMobaPlayer>(PlayerOwner);
	const float X = FMath::Max(270.f, Canvas->SizeX / K / 2 - 620), Y = Canvas->SizeY / K - 206; Pic(TEXT("Main"), X, Y, 1240, 200);
	if (PC->bFace && PC->Face && PC->Face->GetResource()) { Box(X + 18, Y + 14, 150, 150, FLinearColor(.02f, .025f, .035f)); FCanvasTileItem I(FVector2D(X + 18, Y + 14) * K, PC->Face->GetResource(), FVector2D(150, 150) * K, FLinearColor::White); I.BlendMode = SE_BLEND_Opaque; Canvas->DrawItem(I); Pic(TEXT("I_Glass"), X + 18, Y + 14, 150, 150); if (PC->Look.IsValid() && PC->Look.Get() != H) Text(Def(PC->Look->Kind).Title, X + 93, Y - 8, 16, PC->Look->Team == H->Team ? BlueC : RedC, 1); }
	else Icon(Def(H->Kind).Asset, X + 18, Y + 14, 150, H->Alive() ? 1 : .25f); if (!H->Alive()) Text(FString::FromInt(FMath::CeilToInt(H->RespawnT)), X + 93, Y + 60, 52, FLinearColor::White, 1); Pic(TEXT("I_M_Dot_B"), X + 93 - 33, Y + 172 - 33, 66, 66, FLinearColor(.05f, .05f, .05f)); Text(FString::FromInt(H->Level), X + 93, Y + 159, 23, Gold, 1);
	const float Need = AMobaUnit::NeedXP(H->Level); Fill(X + 202, Y + 46, 240, 30, H->HP / H->MaxHP, FLinearColor(.10f, .55f, .10f), H->Ghost); Fill(X + 202, Y + 82, 240, 22, H->Mana / H->MaxMana, FLinearColor(.07f, .25f, .85f)); Fill(X + 202, Y + 110, 240, 12, H->Level >= AMobaUnit::MaxLevel ? 1 : H->XP / Need, FLinearColor(.75f, .48f, .08f));
	Text(FString::Printf(TEXT("%d / %d"), int32(H->HP), int32(H->MaxHP)), X + 322, Y + 51, 18, FLinearColor::White, 1); Text(FString::Printf(TEXT("%d / %d"), int32(H->Mana), int32(H->MaxMana)), X + 322, Y + 84, 15, FLinearColor::White, 1);
	Text(FString::Printf(TEXT("%d"), int32(H->Level * 3 + H->St.Armor)), X + 258, Y + 136, 24, FLinearColor(.85f, .88f, .92f), 1); Text(TEXT("броня"), X + 258, Y + 161, 13, Dim, 1, false); Text(FString::Printf(TEXT("Урон  %d"), int32(H->Damage())), X + 330, Y + 137, 15, FLinearColor(.9f, .87f, .8f)); Text(FString::Printf(TEXT("Скорость  %d"), int32(H->MoveSpeed())), X + 330, Y + 158, 15, FLinearColor(.9f, .87f, .8f));
	FString Tip; float MX = 0, MY = 0; PlayerOwner->GetMousePosition(MX, MY); const float Now = GetWorld()->GetTimeSeconds();
	auto Cell = [&](int32 Id, float Bx, float By, float S, const FString& Art_, bool bOn) { const FBox2D R(FVector2D(Bx, By) * K, FVector2D(Bx + S, By + S) * K); Buttons.Add({Id, R}); const bool bHot = R.IsInside(FVector2D(MX, MY)); Icon(Art_, Bx, By, S, bOn ? (bHot ? 1.35f : 1.05f) : .26f); return bHot; };
	auto Key = [&](const FString& T, float Bx, float By, float S, bool bOn) { Box(Bx, By, S, S, FLinearColor(.008f, .009f, .011f, .9f)); Text(T.Left(3), Bx + S / 2, By + S * (T.Len() > 1 ? .24f : .08f), S * (T.Len() > 1 ? .42f : .72f), bOn ? Gold : Dim, 1); };
	for (int32 i = 0; i < 4; ++i)
	{
		const FAbilityDef& A = Ability(H->Kind, i); const int32 Rk = H->Rank(i), Nx = Rk < AMobaUnit::MaxRank(i) ? AMobaUnit::LevelFor(i, Rk + 1) : 0; const bool bOpen = Rk > 0, bReady = bOpen && H->Cool[i] <= 0, bOn = bReady && H->Mana >= A.Mana; const float Bx = X + 466 + i * 112, By = Y + 44;
		if (Cell(i, Bx, By, 100, FString::Printf(TEXT("%s_%d"), Def(H->Kind).Asset, i), bOn)) Tip = FString::Printf(TEXT("%s.  %s.  %s"), A.Title, A.Hint, *(H->Master(i) ? FString::Printf(TEXT("Мастерство: %s"), A.Master) : H->CanLearn(i) ? FString::Printf(TEXT("Прокачать: плюс или Ctrl+%s"), *PC->Label(i)) : Rk == 0 ? FString::Printf(TEXT("Доступен с %d уровня"), Nx) : FString::Printf(TEXT("Ранг %d, следующий с %d уровня"), Rk, Nx)));
		if (bReady && !bOn) Box(Bx, By, 100, 100, FLinearColor(.03f, .08f, .5f, .35f));
		if (H->Cool[i] > 0)
		{
			// clock-style sweep
			const float F = FMath::Clamp(H->Cool[i] / FMath::Max(.1f, H->CoolTime(i)), 0.f, 1.f); const FVector2D C(Bx + 50, By + 50); auto Rim = [&](float T) { const float An = -PI / 2 + 2 * PI * T, Cs = FMath::Cos(An), Sn = FMath::Sin(An), M = 50 / FMath::Max(FMath::Abs(Cs), FMath::Abs(Sn)); return C + FVector2D(Cs, Sn) * M; };
			const int32 N = 40; for (int32 k = FMath::FloorToInt((1 - F) * N); k < N; ++k) { FCanvasTriangleItem Tr(C * K, Rim(FMath::Max(1 - F, float(k) / N)) * K, Rim(float(k + 1) / N) * K, GWhiteTexture); Tr.SetColor(FLinearColor(0, 0, 0, .62f)); Tr.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(Tr); }
			Text(FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(H->Cool[i])), Bx + 50, By + 26, 40, FLinearColor::White, 1);
		}
		else if (bOn && i == 3) { const float Gl = .5f + .5f * FMath::Sin(Now * 4); for (int32 e = 0; e < 4; ++e) Box(Bx + (e == 1 ? 97 : 0), By + (e == 3 ? 97 : 0), e < 2 ? 3 : 100, e < 2 ? 100 : 3, FLinearColor(1, .8f, .3f, .3f + .6f * Gl)); }
		// ranks as gems along the bottom edge, the last one is mastery; a freshly grown skill flashes
		{ const int32 Mx = AMobaUnit::MaxRank(i); const float Gw = 86.f / Mx; for (int32 k = 0; k < Mx; ++k) { const bool bHas = k < Rk, bLast = k == Mx - 1; Box(Bx + 7 + k * Gw, By + 88, Gw - 4, 7, FLinearColor(0, 0, 0, .8f)); Box(Bx + 8 + k * Gw, By + 89, Gw - 6, 5, bHas ? (bLast ? FLinearColor(1, .42f, .08f) : Gold) : FLinearColor(.10f, .10f, .11f)); } }
		if (H->GrownSlot == i && Now - H->GrownT < 2.2) { const float Gl = FMath::Abs(FMath::Sin((Now - H->GrownT) * 5)) * (1 - (Now - H->GrownT) / 2.2f); Box(Bx, By, 100, 100, FLinearColor(1, .8f, .3f, .55f * Gl)); }
		if (H->Master(i)) for (int32 e = 0; e < 4; ++e) Box(Bx + (e == 1 ? 98 : 0), By + (e == 3 ? 98 : 0), e < 2 ? 2 : 100, e < 2 ? 100 : 2, FLinearColor(1, .42f, .08f, .9f));
		Key(PC->Label(i), Bx + 3, By + 3, 25, bOn); Text(bOpen ? FString::FromInt(int32(A.Mana)) : H->CanLearn(i) ? FString(TEXT("изучи")) : H->Level >= Nx ? FString() : FString::Printf(TEXT("с %d уровня"), Nx), Bx + 50, By + 113, 16, bOpen ? FLinearColor(.45f, .68f, 1) : Dim, 1);
	}
	// a point to spend: a pulsing plus above every skill that can take it, and one by the portrait for tempering
	if (H->Points > 0) for (int32 i = 0; i < 5; ++i) if (H->CanLearn(i))
	{
		const float Bx = i < 4 ? X + 466 + i * 112 + 30 : X + 128, By = i < 4 ? Y - 2 : Y + 14, S = i < 4 ? 40 : 36, Gl = .55f + .45f * FMath::Abs(FMath::Sin(Now * 3)); const FBox2D R(FVector2D(Bx, By) * K, FVector2D(Bx + S, By + S) * K); Buttons.Insert({60 + i, R}, 0);
		const bool bHot = R.IsInside(FVector2D(MX, MY)); Box(Bx - 2, By - 2, S + 4, S + 4, FLinearColor(0, 0, 0, .9f)); Box(Bx, By, S, S, bHot ? FLinearColor(1, .9f, .5f) : FLinearColor(1 * Gl, .7f * Gl, .15f * Gl)); Text(TEXT("+"), Bx + S / 2, By - 1, S * .85f, FLinearColor(.08f, .05f, .01f), 1);
		if (bHot) Tip = i == 4 ? FString(TEXT("Закалка: +80 здоровья и +12 урона, до трёх раз")) : FString::Printf(TEXT("%s: прокачать до ранга %d"), Ability(H->Kind, i).Title, H->Rank(i) + 1);
	}
	for (int32 i = 0; i < 6; ++i)
	{
		const float Bx = X + 926 + i % 3 * 98, By = Y + 36 + i / 3 * 76, S = 68; const int32 I = H->Bag[i] - 1; const bool bUse = I >= 0 && (IsUsedUp(I) || Item(I).Cool > 0);
		if (I < 0) { Box(Bx, By, S, S, FLinearColor(.02f, .022f, .026f, .85f)); Buttons.Add({10 + i, FBox2D(FVector2D(Bx, By) * K, FVector2D(Bx + S, By + S) * K)}); }
		else
		{
			if (Cell(10 + i, Bx, By, S, FString::Printf(TEXT("G_%d"), I), H->BagCool[i] <= 0)) Tip = FString::Printf(TEXT("%s.  %s%s"), Item(I).Title, Item(I).Hint, PC->bShop ? *FString::Printf(TEXT(".  Правая кнопка: продать за %d"), Item(I).Cost / 2) : TEXT(""));
			if (H->Num[i] > 1) Text(FString::FromInt(H->Num[i]), Bx + S - 11, By + S - 22, 17, FLinearColor::White, 1); if (H->BagCool[i] > 1) Text(FString::FromInt(FMath::CeilToInt(H->BagCool[i])), Bx + S / 2, By + 18, 27, FLinearColor::White, 1);
		}
		if (PC->Held_ == i) for (int32 e = 0; e < 4; ++e) Box(Bx + (e == 1 ? S - 3 : 0), By + (e == 3 ? S - 3 : 0), e < 2 ? 3 : S, e < 2 ? S : 3, Gold); Key(PC->Label(Item1 + i), Bx + 2, By + 2, 19, bUse);
	}
	{
		// the journey home has a slot of its own
		const float Bx = X + 1246, By = Y + 62, S = 78; Box(Bx - 5, By - 5, S + 10, S + 10, FLinearColor(.25f, .17f, .06f, .95f)); Box(Bx - 3, By - 3, S + 6, S + 6, FLinearColor(.01f, .012f, .016f, .98f));
		if (Cell(16, Bx, By, S, TEXT("Tele"), H->TpCool <= 0)) Tip = FString::Printf(TEXT("Телепорт.  3 секунды стоишь, потом перенос к своей постройке у курсора, на миникарте или домой.  Раз в 90 секунд"));
		if (H->TpCool > 0) Text(FString::FromInt(FMath::CeilToInt(H->TpCool)), Bx + S / 2, By + 22, 32, FLinearColor::White, 1); Key(PC->Label(EAct::Tele), Bx + 2, By + 2, 21, H->TpCool <= 0);
		// goods on the way
		int32 N = 0; for (int32 k = 0; k < 4; ++k) if (H->Crate[k]) { const float Q = X + 930 + N++ * 40; Icon(FString::Printf(TEXT("G_%d"), H->Crate[k] - 1), Q, Y - 14, 34, H->CrateOn[k] ? 1 : .5f); } if (N) { Pic(TEXT("I_Cart"), X + 890, Y - 14, 34, 34); }
	}
	if (!Tip.IsEmpty()) { Pic(TEXT("Tip"), X + 120, Y - 60, 1000, 62); Text(Tip, X + 620, Y - 41, 18, FLinearColor(.95f, .92f, .85f), 1, false); }
}
void AMobaHUD::DrawHUD()
{
	Super::DrawHUD(); AMobaGame* G = GameOf(this); if (!G || !Canvas) return;
	K = FMath::Min(Canvas->SizeY / 1080.f, Canvas->SizeX / 1540.f);
	if (const AMobaPlayer* P = Cast<AMobaPlayer>(PlayerOwner); P && P->Opt[ShowFps]) { static double Mean = 1 / 60.; Mean += (FApp::GetDeltaTime() - Mean) * .05; Text(FString::Printf(TEXT("%d FPS   %.1f мс"), int32(1 / Mean + .5), Mean * 1000), Canvas->SizeX / K - 150, 122, 15, FLinearColor(.5f, 1, .5f)); }
	 const float SW = Canvas->SizeX / K, SH = Canvas->SizeY / K, C = SW / 2; Buttons.Reset(); AMobaUnit* H = G->Me();
	if (G->Phase == EPhase::Select)
	{
		if (AMobaPlayer* PC = Cast<AMobaPlayer>(PlayerOwner)) Menu(G, PC);
		return;
	}
	if (!H) return;
	Bars(G, H); Map(G); Panel(G, H); if (AMobaPlayer* Own = Cast<AMobaPlayer>(PlayerOwner)) Side(G, H, Own);
	{
		const float X = C - 370; Pic(TEXT("Top5"), X, 4, 740, 96);
		for (int32 i = 0; i < 10; ++i)
		{
			AMobaUnit* U = G->Heroes[i]; if (!U) continue; const bool bRed = i > 4; const float Px = X + (bRed ? 440 + (i - 5) * 58 : 14 + i * 58), Py = 14; const bool bKnown = G->Sees(G->MyTeam(), U) || !U->Alive();
			Icon(Def(U->Kind).Asset, Px, Py, 48, U->Alive() ? (bKnown ? 1 : .6f) : .2f); if (!U->Alive()) Text(FString::FromInt(FMath::CeilToInt(U->RespawnT)), Px + 24, Py + 10, 22, FLinearColor::White, 1);
			if (U == H) for (int32 e = 0; e < 4; ++e) Box(Px + (e == 1 ? 46 : 0), Py + (e == 3 ? 46 : 0), e < 2 ? 2 : 48, e < 2 ? 48 : 2, Gold);
			Fill(Px, Py + 51, 48, 7, U->Alive() && bKnown ? U->HP / U->MaxHP : 0, bRed ? FLinearColor(.86f, .11f, .05f) : FLinearColor(.08f, .68f, .52f)); Box(Px, Py, 17, 16, FLinearColor(.006f, .007f, .009f, .85f)); Text(FString::FromInt(U->Level), Px + 8.5f, Py + 1, 11, Gold, 1); if (U->HasTrophy()) Pic(TEXT("I_Trophy"), Px + 30, Py + 30, 20, 20);
		}
		Text(FString::FromInt(G->Score[0]), C - 58, 26, 26, FLinearColor(.25f, .9f, .75f), 1); Text(FString::FromInt(G->Score[1]), C + 58, 26, 26, FLinearColor(1, .3f, .18f), 1); Text(FString::Printf(TEXT("%02d:%02d"), int32(G->Clock) / 60, int32(G->Clock) % 60), C, 32, 21, FLinearColor::White, 1); Text(FString::Printf(TEXT("%d"), FMath::CeilToInt(G->WaveT)), C, 58, 13, G->WaveT < 5 ? Gold : Dim, 1);
	}
	Pic(TEXT("Stat"), SW - 262, 10, 250, 104); { const TCHAR* N[] = {TEXT("Убийства / смерти"), TEXT("Добито крипов"), TEXT("Денаи")}; const FString V[] = {FString::Printf(TEXT("%d / %d"), H->Kills, H->Deaths), FString::FromInt(H->LastHits), FString::FromInt(H->Denies)}; for (int32 i = 0; i < 3; ++i) { Text(N[i], SW - 240, 27 + i * 23, 15, FLinearColor(.8f, .78f, .72f), 0, false); Text(V[i], SW - 50, 26 + i * 23, 16, Gold, 1); } }
	for (int32 i = 0; i < G->Feed.Num(); ++i) if (G->Clock - G->Feed[i].Value < 7) Text(G->Feed[i].Key, Cast<AMobaPlayer>(PlayerOwner) && Cast<AMobaPlayer>(PlayerOwner)->bShop ? 530 : 24, (Cast<AMobaPlayer>(PlayerOwner) && Cast<AMobaPlayer>(PlayerOwner)->bShop ? 112 : 20) + i * 24, 19, FLinearColor(1, .95f, .85f));
	if (G->BigT > 0 && G->Phase == EPhase::Play) Text(G->Big, C, 168, 46 + 14 * FMath::Max(0.f, G->BigT - 2.75f) * 4, FLinearColor(1, .8f, .3f, FMath::Min(1.f, G->BigT)), 1);
	if (!H->Alive() && G->Phase == EPhase::Play) {
		Text(FString::Printf(TEXT("Возрождение через %d"), FMath::CeilToInt(H->RespawnT)), C, 400, 40, FLinearColor::White, 1); const bool bCan = H->BuyT <= 0 && H->Gold >= H->BuyoutCost();
		Button(27, C - 170, 462, 340, 74, TEXT(""), TEXT("Выкупиться"), H->BuyT > 0 ? FString::Printf(TEXT("можно через %d с"), FMath::CeilToInt(H->BuyT)) : FString::Printf(TEXT("%d золота"), int32(H->BuyoutCost())), bCan);
	}
	AMobaPlayer* PC = Cast<AMobaPlayer>(PlayerOwner); if (!PC) return;
	if (PC->bShop && G->Phase == EPhase::Play && !PC->bMenu) Store(G, H, PC);
	if (G->Phase == EPhase::Over)
	{
		Box(0, 0, SW, SH, FLinearColor(0, .01f, .015f, .72f)); const bool bWin = G->Winner == G->MyTeam(); Text(bWin ? TEXT("ПОБЕДА") : TEXT("ПОРАЖЕНИЕ"), C, 120, 84, bWin ? Gold : RedC, 1); Score(G, 260);
		if (G->GetNetMode() != NM_Client) Button(40, C - 310, 820, 300, 90, TEXT("R"), TEXT("Сыграть ещё раз"), TEXT(""), true); else Text(TEXT("Ждём, когда хозяин начнёт новую игру"), C - 190, 854, 18, Dim, 1, false); Button(53, C + 10, 820, 300, 90, TEXT(""), TEXT("Главное меню"), TEXT(""), true);
	}
	else if (PC->bScore && !PC->bMenu) { Box(C - 560, 250, 1120, 520, FLinearColor(.004f, .007f, .009f, .82f)); Score(G, 270); }
	if (PC->bMenu)
	{
		Box(0, 0, SW, SH, FLinearColor(0, .01f, .015f, .7f)); if (PC->Page == AMobaPlayer::Settings) { Menu(G, PC); return; }
		Text(G->GetNetMode() == NM_Standalone ? TEXT("ПАУЗА") : TEXT("МЕНЮ"), C, 250, 64, FLinearColor::White, 1); if (G->GetNetMode() != NM_Standalone) Text(TEXT("Игра по сети не останавливается"), C, 335, 18, Dim, 1, false);
		Button(50, C - 200, 380, 400, 90, TEXT("Esc"), TEXT("Продолжить"), TEXT(""), true); Button(104, C - 200, 480, 400, 90, TEXT(""), TEXT("Настройки"), TEXT(""), true); Button(53, C - 200, 580, 400, 90, TEXT(""), TEXT("Главное меню"), TEXT(""), true); Button(51, C - 200, 680, 400, 90, TEXT(""), TEXT("Выйти из игры"), TEXT(""), true);
	}
}
/** ten heroes in a table */
void AMobaHUD::Score(AMobaGame* G, float Y)
{
	const float C = Canvas->SizeX / K / 2, X = C - 520; const TCHAR* Hd[] = {TEXT("Уровень"), TEXT("Убийства"), TEXT("Смерти"), TEXT("Добито"), TEXT("Урон"), TEXT("Постройки"), TEXT("Лечение"), TEXT("Золото")};
	const AMobaUnit* Best = nullptr; auto Worth = [](const AMobaUnit* U) { return U->Kills * 700.f - U->Deaths * 350.f + U->Dealt + U->Razed * .7f + U->Healed * 1.2f; }; if (G->Phase == EPhase::Over) for (const AMobaUnit* U : G->Heroes) if (U && (!Best || Worth(U) > Worth(Best))) Best = U;
	for (int32 i = 0; i < 8; ++i) Text(Hd[i], X + 460 + i * 78, Y, 15, Dim, 1, false);
	for (int32 t = 0; t < 2; ++t)
	{
		Text(t ? TEXT("ДИКИЙ КОРЕНЬ") : TEXT("ЗАСТАВА"), X, Y + 4 + t * 245, 19, t ? RedC : BlueC);
		for (int32 i = 0; i < 5; ++i)
		{
			const AMobaUnit* U = G->Heroes.IsValidIndex(t * 5 + i) ? G->Heroes[t * 5 + i].Get() : nullptr; if (!U) continue; const float Ry = Y + 32 + t * 245 + i * 40; Box(X, Ry, 1040, 36, U == G->Me() ? FLinearColor(.20f, .15f, .04f, .85f) : FLinearColor(.02f, .025f, .03f, .8f));
			Icon(Def(U->Kind).Asset, X + 4, Ry + 2, 32); Text(U->Who.IsEmpty() ? FString(TEXT("Бот")) : U->Who, X + 48, Ry + 8, 17, U->Who.IsEmpty() ? Dim : FLinearColor::White); Text(Def(U->Kind).Title, X + 280, Ry + 8, 16, FLinearColor(.8f, .78f, .72f), 0, false);
			const bool bOurs = U->Team == G->MyTeam() || G->Phase == EPhase::Over; const FString V[] = {FString::FromInt(U->Level), FString::FromInt(U->Kills), FString::FromInt(U->Deaths), FString::FromInt(U->LastHits), FString::FromInt(int32(U->Dealt)), FString::FromInt(int32(U->Razed)), FString::FromInt(int32(U->Healed)), bOurs ? FString::FromInt(int32(U->Gold)) : FString(TEXT("?"))}; for (int32 k = 0; k < 8; ++k) Text(V[k], X + 460 + k * 78, Ry + 8, 16, k == 7 ? Gold : FLinearColor::White, 1); if (U == Best) { Box(X, Ry, 4, 36, Gold); Text(TEXT("лучший игрок"), X + 160, Ry + 9, 14, Gold, 0, false); }
		}
	}
}
/** beside the minimap: the fortress and the caravan; above it the purse, which opens the shop */
void AMobaHUD::Side(AMobaGame* G, AMobaUnit* H, AMobaPlayer* PC)
{
	const float SH = Canvas->SizeY / K; float MX = 0, MY = 0; PC->GetMousePosition(MX, MY); const int32 t = int32(H->Team); FString Tip;
	auto Slot = [&](int32 Id, const TCHAR* Art_, float X, float Y, float S, bool bOn, const FString& Key_) { const FBox2D R(FVector2D(X, Y) * K, FVector2D(X + S, Y + S) * K); const bool bHot = R.IsInside(FVector2D(MX, MY)); Buttons.Add({Id, R}); Box(X - 3, Y - 3, S + 6, S + 6, FLinearColor(.25f, .17f, .06f, .95f)); Icon(Art_, X, Y, S, bOn ? (bHot ? 1.35f : 1.05f) : .3f); Box(X, Y, 19, 19, FLinearColor(.008f, .009f, .011f, .9f)); Text(Key_.Left(3), X + 9.5f, Y + 2, 14, bOn ? Gold : Dim, 1); return bHot; };
	const float X = 266, Q = 58; const AMobaUnit* Cart = IsValid(G->Carts[t]) ? G->Carts[t].Get() : nullptr; static const TCHAR* Ln[] = {TEXT("верх"), TEXT("центр"), TEXT("низ")};
	if (Slot(25, TEXT("Fort"), X, SH - 76, Q, G->FortCool[t] <= 0 || G->FortT[t] > 0, PC->Label(EAct::Fortress))) Tip = TEXT("Крепость: все постройки команды 6 секунд неуязвимы. Раз в 5 минут, одна на всех");
	if (G->FortCool[t] > 0) Text(FString::Printf(TEXT("%d:%02d"), int32(G->FortCool[t]) / 60, int32(G->FortCool[t]) % 60), X + Q / 2, SH - 58, 18, FLinearColor::White, 1);
	if (Slot(26, TEXT("Cart"), X, SH - 164, Q, Cart != nullptr, PC->Label(EAct::CartLane))) Tip = TEXT("Караван развозит покупки команды по линиям. Нажми, чтобы выбрать, куда ему ехать дальше");
	Text(!Cart ? FString::Printf(TEXT("%d с"), FMath::CeilToInt(G->CartDead[t])) : G->CartWant[t] < 3 ? FString::Printf(TEXT("> %s"), Ln[G->CartWant[t]]) : FString(Ln[FMath::Clamp(Cart->Lane, 0, 2)]), X + Q / 2, SH - 103, 14, !Cart ? RedC : G->CartWant[t] < 3 ? Gold : FLinearColor(.8f, .82f, .8f), 1, false);
	// the purse
	const float Py = SH - 314; const FBox2D R(FVector2D(6, Py) * K, FVector2D(258, Py + 50) * K); const bool bHot = R.IsInside(FVector2D(MX, MY)); Buttons.Add({24, R}); Pic(TEXT("Button"), 6, Py, 252, 50, bHot || PC->bShop ? FLinearColor(1.5f, 1.45f, 1.3f) : FLinearColor::White);
	Text(FString::FromInt(int32(H->Gold)), 122, Py + 10, 25, Gold, 1); Text(PC->Label(EAct::Shop), 26, Py + 14, 17, Dim);
	if (PC->Wish >= 0 && H->Find(PC->Wish) >= 0) PC->Wish = -1;
	if (PC->Wish >= 0) { const int32 P = H->Price(PC->Wish); const FBox2D W(FVector2D(206, Py + 5) * K, FVector2D(246, Py + 45) * K); Buttons.Insert({28, W}, 0); Icon(FString::Printf(TEXT("G_%d"), PC->Wish), 206, Py + 5, 40, H->Gold >= P ? 1.1f : .4f); Box(206, Py + 45, 40 * FMath::Clamp(H->Gold / FMath::Max(1, P), 0.f, 1.f), 3, H->Gold >= P ? FLinearColor(.2f, 1, .35f) : Gold); if (W.IsInside(FVector2D(MX, MY))) Tip = FString::Printf(TEXT("Копим на: %s, осталось %d. Клавиша %s: купить его или часть"), Item(PC->Wish).Title, FMath::Max(0, P - int32(H->Gold)), *PC->Label(EAct::Quick)); }
	if (!Tip.IsEmpty()) { Pic(TEXT("Tip"), 340, SH - 268, 900, 56); Text(Tip, 790, SH - 251, 17, FLinearColor(.95f, .92f, .85f), 1, false); }
}
/** the shop fills the left edge above the minimap, the fight stays visible; everything on one page */
void AMobaHUD::Store(AMobaGame* G, AMobaUnit* H, AMobaPlayer* PC)
{
	const float X = 10, Y = 96, W = 500, Ht = Canvas->SizeY / K - 326 - Y; float MX = 0, MY = 0; PC->GetMousePosition(MX, MY); int32 Hot = -1, HotWave = -1;
	Box(X - 4, Y - 4, W + 8, Ht + 8, FLinearColor(.25f, .17f, .06f, .95f)); Box(X, Y, W, Ht, FLinearColor(.012f, .015f, .02f, .95f)); Text(TEXT("Магазин"), X + 14, Y + 6, 26, Gold); const bool bFar = H->Alive() && !H->AtHome();
	Text(bFar ? TEXT("покупку привезёт Караван") : TEXT("ты на базе: всё сразу в сумку"), X + W - 14 - 226, Y + 14, 15, bFar ? FLinearColor(1, .75f, .35f) : FLinearColor(.4f, .95f, .55f), 0, false);
	const float S = 44, Gap_ = 52, Line_ = 65;
	auto Good = [&](int32 I, float Bx, float By, float Z)
	{
		const FBox2D R(FVector2D(Bx, By) * K, FVector2D(Bx + Z, By + Z) * K); const bool bIn = R.IsInside(FVector2D(MX, MY)); Icon(FString::Printf(TEXT("G_%d"), I), Bx, By, Z, !H->Refuse(I) ? (bIn ? 1.4f : 1.08f) : bIn ? .6f : .32f); Buttons.Add({300 + I, R}); if (bIn) Hot = I;
		if (H->Find(I) >= 0) Box(Bx, By + Z - 4, Z, 4, FLinearColor(.2f, .9f, .4f)); if (PC->Wish == I) for (int32 e = 0; e < 4; ++e) Box(Bx + (e == 1 ? Z - 2 : 0), By + (e == 3 ? Z - 2 : 0), e < 2 ? 2 : Z, e < 2 ? Z : 2, Gold);
	};
	static const TCHAR* Way[] = {TEXT("спокойно"), TEXT("быстро"), TEXT("для команды")}; for (int32 i = 0; i < 3; ++i) { const float Bx = X + 14 + i * 160; const FBox2D R(FVector2D(Bx, Y + 42) * K, FVector2D(Bx + 152, Y + 66) * K); Buttons.Add({70 + i, R}); Box(Bx, Y + 42, 152, 24, PC->Style == i ? FLinearColor(.30f, .21f, .06f, .95f) : FLinearColor(.05f, .055f, .065f, .95f)); Text(Way[i], Bx + 76, Y + 45, 15, PC->Style == i ? Gold : Dim, 1); }
	{ int32 k = 0; for (int32 I : Build(H->Part, PC->Style)) { Good(I, X + 14 + 80 * k, Y + 74, 52); if (k < 5) Text(TEXT(">"), X + 14 + 80 * k + 60, Y + 88, 18, Dim); ++k; } }
	struct FRow { const TCHAR* Name; TArray<int32> L; };
	static const FRow Rows[] = {{TEXT("Расходники"), {Flask_, Brew_, WardStone, SeerStone, Smoke}}, {TEXT("Части"), {5, 6, 7, 8, 9, 10, 11, Axe, Cloak, DarkStone}}, {TEXT("Фарм и темп"), {Greed, Reaper, Thunder, Claw, Drum, WatchBoots}}, {TEXT("Бой"), {Maul, Thorn, Needle, Crusher, Will}}, {TEXT("Спасти себя и друга"), {WindStaff, Shroud, Cross, Cradle, UnionFlag, Fang, MistCloak}}, {TEXT("Танк"), {GolemHeart, Spikes_, IceHeart, Spark2}}, {TEXT("Маг"), {StormStaff, SilentEye, SunStaff, Sands}}};
	// two groups may share a line when they fit
	float By = Y + 136; for (const FRow& Rw : Rows)
	{
		const bool bRight = Rw.L.Contains(Sands), bWave = Rw.L.Contains(Flask_); const float Bx = bRight ? X + 14 + 5 * Gap_ : X + 14; if (bRight) By -= Line_; Text(Rw.Name, Bx, By, 15, FLinearColor(.75f, .68f, .5f), 0, false); const float Z = Rw.L.Num() > 9 ? 42 : S, Gp = Rw.L.Num() > 9 ? 47.5f : Gap_;
		for (int32 k = 0; k < Rw.L.Num(); ++k) Good(Rw.L[k], Bx + k * Gp, By + 19, Z); if (bWave) Text(FString::FromInt(G->Stock[int32(H->Team)]), Bx + 2 * Gap_ + 34, By + 43, 15, FLinearColor::White);
		if (bWave) { Text(TEXT("Усилить крипов"), Bx + 6 * Gap_, By, 15, FLinearColor(.75f, .68f, .5f), 0, false); for (int32 i = 0; i < 3; ++i) { const int32 N = G->WaveExtra[int32(H->Team)][i], Mx = AMobaUnit::WaveMax(i); const float Wx = Bx + (6 + i) * Gap_; const FBox2D R(FVector2D(Wx, By + 19) * K, FVector2D(Wx + S, By + 19 + S) * K); const bool bIn = R.IsInside(FVector2D(MX, MY)); Icon(FString::Printf(TEXT("Wave_%d"), i), Wx, By + 19, S, N < Mx && H->Gold >= H->WaveCost(i) ? (bIn ? 1.4f : 1.08f) : .32f); Buttons.Add({20 + i, R}); if (bIn) HotWave = i; for (int32 k = 0; k < Mx; ++k) Box(Wx + 3 + k * 12, By + 19 + S - 7, 10, 5, k < N ? Gold : FLinearColor(.12f, .12f, .13f)); } }
		By += Line_;
	}
	// the card of whatever is under the mouse
	const float Cy = Y + Ht - 116; Box(X + 8, Cy, W - 16, 108, FLinearColor(.03f, .035f, .045f, .95f));
	auto Wrap = [&](const FString& T, float Ty) { TArray<FString> Ws; T.ParseIntoArray(Ws, TEXT(" ")); FString Line; float Q = Ty; for (const FString& One : Ws) { if (Line.Len() + One.Len() > 58) { Text(Line, X + 20, Q, 15, FLinearColor(.9f, .88f, .82f), 0, false); Q += 19; Line.Reset(); } Line += One + TEXT(" "); } Text(Line, X + 20, Q, 15, FLinearColor(.9f, .88f, .82f), 0, false); };
	if (Hot >= 0)
	{
		const FItemDef& D = Item(Hot); const int32 P = H->Price(Hot); Text(D.Title, X + 20, Cy + 8, 20, FLinearColor::White); Text(P < D.Cost ? FString::Printf(TEXT("%d вместо %d"), P, D.Cost) : FString::FromInt(P), X + W - 170, Cy + 9, 18, H->Gold >= P ? Gold : FLinearColor(1, .4f, .3f));
		if (D.A >= 0) { Icon(FString::Printf(TEXT("G_%d"), D.A), X + W - 78, Cy + 6, 28); Icon(FString::Printf(TEXT("G_%d"), D.B), X + W - 46, Cy + 6, 28); } Wrap(D.Hint, Cy + 36); if (const TCHAR* No = H->Refuse(Hot)) Text(No, X + 20, Cy + 86, 15, FLinearColor(1, .5f, .35f), 0, false); else Text(TEXT("левая: купить,  правая: копить на него"), X + 20, Cy + 86, 14, Dim, 0, false);
	}
	else if (HotWave >= 0) { static const TCHAR* Wn[] = {TEXT("Щитовик"), TEXT("Лучник"), TEXT("Знаменосец")}; static const TCHAR* Wt[] = {TEXT("Щитовик в каждую волну на всех линиях: крепкий, отвлекает врагов"), TEXT("Лучник в каждую волну на всех линиях: сильный урон издалека"), TEXT("Знаменосец в каждую волну на всех линиях: +30% урона крипам рядом")}; Text(Wn[HotWave], X + 20, Cy + 8, 20, FLinearColor::White); Text(FString::FromInt(int32(H->WaveCost(HotWave))), X + W - 90, Cy + 9, 18, Gold); Wrap(Wt[HotWave], Cy + 36); }
	else { Wrap(TEXT("Наведи на предмет, чтобы прочитать о нём. Левая кнопка покупает, правая ставит цель: на неё копим. В сумке левая переносит, правая продаёт за полцены на базе."), Cy + 16); }
	Buttons.Add({99, FBox2D(FVector2D(X - 4, Y - 4) * K, FVector2D(X + W + 4, Y + Ht + 4) * K)});   // clicks between the goods do not reach the ground
}
/** three tabs: keys and camera, picture, sound */
void AMobaHUD::Options(AMobaGame* G, AMobaPlayer* PC)
{
	const float C = Canvas->SizeX / K / 2; static const TCHAR* Tabs[] = {TEXT("Управление"), TEXT("Графика"), TEXT("Звук")}; static const TCHAR* Level[] = {TEXT("очень низкое"), TEXT("низкое"), TEXT("среднее"), TEXT("высокое"), TEXT("максимум")};
	for (int32 i = 0; i < 3; ++i) { Button(120 + i, C - 420 + i * 285, 226, 270, 66, TEXT(""), Tabs[i], TEXT(""), PC->Tab == i); if (PC->Tab == i) Box(C - 400 + i * 285, 288, 230, 4, Gold); }
	float Y = PC->Tab ? 326 : 772;
	if (PC->Tab == 0)
	{
		for (int32 i = 0; i < ActNum; ++i)
		{
			const float X = C - 590 + i / 13 * 600, Ry = 304 + i % 13 * 35; const bool bWait = PC->Wait == i; Box(X, Ry, 580, 32, FLinearColor(.02f, .025f, .03f, .85f)); Text(Act(i).Title, X + 18, Ry + 6, 17, FLinearColor(.88f, .9f, .92f), 0, false);
			Button(200 + i, X + 380, Ry, 200, 32, TEXT(""), bWait ? FString(TEXT("нажми клавишу")) : PC->Label(i), TEXT(""), !bWait);
		}
		if (PC->Wait >= 0) Text(TEXT("Esc: оставить как было"), C + 300, 730, 16, Dim, 1, false); else if (!PC->KeyNote.IsEmpty()) Text(PC->KeyNote, C + 300, 730, 16, Gold, 1, false);
	}
	for (int32 i = 0; i < OptNum; ++i)
	{
		if (Opts[i].Tab != PC->Tab) continue; const int32 V = PC->Opt[i], Mx = Opts[i].Max; Text(Opts[i].Title, C - 420, Y + 14, 21, FLinearColor(.88f, .9f, .92f), 0, false);
		if (Mx == 1) Button(130 + i * 2, C - 60, Y, 480, 52, TEXT(""), V ? TEXT("да") : TEXT("нет"), TEXT(""), V > 0);
		else
		{
			Button(130 + i * 2, C - 60, Y, 70, 52, TEXT(""), TEXT("-"), TEXT(""), V > 0); Button(131 + i * 2, C + 350, Y, 70, 52, TEXT(""), TEXT("+"), TEXT(""), V < Mx);
			for (int32 k = 0; k < Mx; ++k) Box(C + 20 + k * 320.f / Mx, Y + 34, 320.f / Mx - 4, 9, k < V ? Gold : FLinearColor(.08f, .085f, .09f));
			Text(i == Quality ? FString(Level[V]) : i == CurSet ? FString(CurName[V]) : i == CurSize ? FString(CurBig[V]) : i == Scale ? FString::Printf(TEXT("%d%%"), Percent(V)) : i == FpsCap ? (V ? FString::FromInt(Caps[V]) : FString(TEXT("без предела"))) : FString::FromInt(V), C + 180, Y + 6, 18, FLinearColor::White, 1);
		}
		Y += PC->Tab ? 66 : 58;
	}
	if (PC->Tab == 1) { const UGameUserSettings* U = GEngine->GetGameUserSettings(); Text(TEXT("Экран"), C - 420, Y + 14, 21, FLinearColor(.88f, .9f, .92f), 0, false); Button(56, C - 60, Y, 480, 52, TEXT(""), U && U->GetFullscreenMode() == EWindowMode::Windowed ? TEXT("окно") : TEXT("полный"), TEXT(""), true); }
	Button(123, C - 420, 900, 400, 80, TEXT(""), TEXT("Вернуть как было"), TEXT("только эта вкладка"), true); const bool bLobby = G->Phase == EPhase::Select; Button(bLobby ? 105 : 50, C + 20, 900, 400, 80, TEXT(""), bLobby ? TEXT("Назад") : TEXT("Вернуться в игру"), TEXT(""), true);
}
void AMobaHUD::Menu(AMobaGame* G, AMobaPlayer* PC)
{
	const float SW = Canvas->SizeX / K, SH = Canvas->SizeY / K, C = SW / 2; Box(0, 0, SW, SH, FLinearColor(.004f, .007f, .009f, .62f)); Pic(TEXT("Title"), C - 540, 70, 1080, 144); Text(TEXT("WILDMARCH"), C, 106, 60, Gold, 1); const ENetMode Net = G->GetNetMode();
	auto Item = [&](int32 Id, float Y, const TCHAR* T, const TCHAR* S = TEXT("")) { Button(Id, C - 230, Y, 460, 96, TEXT(""), T, S, true); };
	if (PC->Page == AMobaPlayer::Main)
	{
		Item(101, 270, TEXT("Играть с ботами")); Item(102, 374, TEXT("Создать игру для друга"), TEXT("друг подключится по адресу")); Item(103, 478, TEXT("Подключиться к другу")); Item(104, 582, TEXT("Настройки")); Item(106, 686, TEXT("Как играть")); Item(51, 790, TEXT("Выход"));
		if (!AMobaPlayer::Notice.IsEmpty()) Text(AMobaPlayer::Notice, C, 232, 20, FLinearColor(1, .45f, .25f), 1);
	}
	else if (PC->Page == AMobaPlayer::Join)
	{
		Text(TEXT("Адрес друга"), C, 290, 26, FLinearColor::White, 1); Pic(TEXT("Tip"), C - 300, 340, 600, 70); Text(PC->Address + (FMath::Fmod(GetWorld()->GetRealTimeSeconds(), 1.f) < .5f ? TEXT("|") : TEXT(" ")), C, 358, 30, Gold, 1); Text(TEXT("Набери цифры или вставь из буфера: Ctrl+V"), C, 424, 17, Dim, 1, false);
		if (PC->bJoining) Text(TEXT("Подключаюсь..."), C, 470, 24, Gold, 1); else if (!AMobaPlayer::Notice.IsEmpty()) Text(AMobaPlayer::Notice, C, 470, 20, FLinearColor(1, .45f, .25f), 1); Item(107, 520, TEXT("Подключиться")); Item(105, 624, TEXT("Назад"));
	}
	else if (PC->Page == AMobaPlayer::Settings)
	{
		Options(G, PC);
	}
	else if (PC->Page == AMobaPlayer::Help)
	{
		const TCHAR* L[] = {TEXT("Правая кнопка: идти или атаковать. A и клик: идти и бить всех по пути. S: стоп. Alt и клик: метка союзникам."), TEXT("Камера: край экрана, стрелки, средняя кнопка или миникарта. Пробел: к герою. Y: следовать. Колесо: высота."), TEXT("Q W E R: навыки. За уровень дают очко: нажми плюс над навыком или Ctrl и его клавишу."), TEXT("T: телепорт к своей постройке или домой, раз в 90 секунд. Оглушение его сбивает."), TEXT("B: магазин. Покупать можно везде: далеко от базы вещи привезёт Караван. C: выбрать ему линию."), TEXT("Караван ездит по линиям. Вражеский можно разграбить и получить золото."), TEXT("Постройки ломаются только со своими крипами рядом и по порядку: башни, казармы, башни у трона, трон."), TEXT("Казармы сломаны: твои крипы на этой линии сильнее. G: крепость, 6 секунд все постройки неуязвимы."), TEXT("Снизу не видно, что на холме, и каждый четвёртый удар вверх мимо. Дозор на холме видит далеко."), TEXT("Лес открывается с пятой минуты, в реке руны и Каменный страж. Его трофей делает сильнее.")};
		for (int32 i = 0; i < 10; ++i) Text(L[i], C, 262 + i * 40, 20, FLinearColor(.88f, .9f, .92f), 1, false); Item(105, 700, TEXT("Назад"));
	}
	else
	{
		// lobby: sides, heroes, start
		const AMobaSeat* Me = PC->Seat(); if (!Me) { Text(TEXT("Загрузка..."), C, 400, 26, Dim, 1); return; }
		for (int32 t = 0; t < 2; ++t)
		{
			const float X = C - 620 + t * 860; Button(110 + t, X, 250, 380, 80, TEXT(""), t ? TEXT("Дикий Корень") : TEXT("Застава"), Me->Side == t ? TEXT("твоя сторона") : TEXT("перейти сюда"), true); if (Me->Side == t) Box(X + 14, 322, 352, 4, t ? RedC : BlueC);
			int32 R = 0; for (const APlayerState* P : G->PlayerArray) if (const AMobaSeat* S = Cast<AMobaSeat>(P); S && S->Side == t && R < 5) { const float Y = 345 + R++ * 58; Box(X + 10, Y, 360, 52, S == Me ? FLinearColor(.20f, .15f, .04f, .9f) : FLinearColor(.02f, .025f, .03f, .85f)); Icon(Def(EKind(S->Hero)).Asset, X + 14, Y + 4, 44); Text(S->GetPlayerName(), X + 74, Y + 8, 19); Text(FString::Printf(TEXT("%s, %s"), Def(EKind(S->Hero)).Title, RoleName(S->Part)), X + 74, Y + 30, 14, Dim, 0, false); }
			for (; R < 5; ++R) { const float Y = 345 + R * 58; Box(X + 10, Y, 360, 52, FLinearColor(.02f, .025f, .03f, .5f)); Text(TEXT("Бот"), X + 74, Y + 16, 17, Dim, 0, false); }
		}
		Text(TEXT("Твоя роль"), C, 236, 19, FLinearColor::White, 1); static const TCHAR* Short[] = {TEXT("Керри"), TEXT("Мидер"), TEXT("Танк"), TEXT("Поддержка"), TEXT("Полная подд.")};
		for (int32 r = 0; r < 5; ++r) { const float Bx = C - 224 + r % 3 * 151 + (r > 2 ? 75 : 0), By = 262 + r / 3 * 46; Button(113 + r, Bx, By, 146, 42, TEXT(""), Short[r], TEXT(""), Me->Part == r); if (Me->Part == r) Box(Bx + 12, By + 37, 122, 3, Gold); }
		float HX = 0, HY = 0; PC->GetMousePosition(HX, HY); int32 Look = Me->Hero;
		for (int32 i = 0; i < HeroNum; ++i)
		{
			const float Bx = C - 224 + i % 5 * 91, By = 366 + i / 5 * 104, S = 82; const FBox2D R(FVector2D(Bx, By) * K, FVector2D(Bx + S, By + S) * K); const bool bHot = R.IsInside(FVector2D(HX, HY)), bFit = RoleOf(EKind(i)) == Me->Part; if (bHot) Look = i; Buttons.Add({30 + i, R});
			if (Me->Hero == i || bFit) Box(Bx - 3, By - 3, S + 6, S + 6, Me->Hero == i ? Gold : FLinearColor(.12f, .45f, .4f)); Icon(Def(EKind(i)).Asset, Bx, By, S, bHot ? 1.3f : Me->Hero == i ? 1.1f : .75f);
		}
		{ const FUnitDef& D = Def(EKind(Look)); Text(FString::Printf(TEXT("%s: %s, %s"), D.Title, RoleName(RoleOf(EKind(Look))), D.bRanged ? TEXT("дальний бой") : TEXT("ближний бой")), C, 574, 18, Gold, 1); FString Hover_; for (int32 i = 0; i < 4; ++i) { const float Bx = C - 118 + i * 60; const FBox2D R(FVector2D(Bx, 602) * K, FVector2D(Bx + 54, 656) * K); Icon(FString::Printf(TEXT("%s_%d"), D.Asset, i), Bx, 602, 54); if (R.IsInside(FVector2D(HX, HY))) Hover_ = FString::Printf(TEXT("%s. %s"), Ability(EKind(Look), i).Title, Ability(EKind(Look), i).Hint); } if (!Hover_.IsEmpty()) { Pic(TEXT("Tip"), C - 420, 940, 840, 60); Text(Hover_, C, 958, 18, FLinearColor(.95f, .92f, .85f), 1, false); } }
		static const TCHAR* Lv[] = {TEXT("Боты: лёгкие"), TEXT("Боты: средние"), TEXT("Боты: сложные")}; if (Me->bHost) Button(118, C - 190, 664, 380, 50, TEXT(""), Lv[G->BotLevel % 3], TEXT(""), true); else Text(Lv[G->BotLevel % 3], C, 676, 18, Dim, 1);
		if (Me->bHost) Button(112, C - 190, 718, 380, 84, TEXT(""), TEXT("В бой!"), Net == NM_Standalone ? TEXT("против ботов") : TEXT("начать для всех"), true); else Text(TEXT("Ждём, когда хозяин начнёт бой"), C, 744, 20, Gold, 1); Button(105, C - 190, 806, 380, 60, TEXT(""), TEXT("Выйти в меню"), TEXT(""), true);
		if (Net == NM_ListenServer)
		{
			Text(TEXT("Скажи другу один из этих адресов:"), C, 872, 20, FLinearColor::White, 1, false); Text(PC->MyAddresses.Num() ? FString::Join(PC->MyAddresses, TEXT("     ")) : FString(TEXT("адрес не найден")), C, 898, 26, Gold, 1);
			Text(TEXT("Вы в одной домашней сети: подойдёт 192.168... Играете через интернет: поставьте оба Radmin VPN и возьмите адрес 26..."), C, 1004, 16, Dim, 1, false); Text(TEXT("При первом запуске Windows спросит разрешение для сети: нажми «Разрешить»."), C, 1028, 16, Dim, 1, false);
		}
	}
}
