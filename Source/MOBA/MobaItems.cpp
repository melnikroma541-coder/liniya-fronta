// Everything the shop sells and what a hero does with it. Only the host changes gold and bags
#include "MobaUnit.h"
#include "MobaGame.h"
#include "MobaThing.h"

const FItemDef& Item(int32 I)
{
	//  title, note, price, parts, damage, health, armour, speed, attack speed, mana, mana/s, health/s, spell power, cooldown, life steal, reuse time
	static const FItemDef D[ItemNum] = {
		{TEXT("Фляга лечения"), TEXT("150 здоровья за 8 секунд. Удар героя прерывает"), 60},
		{TEXT("Настой маны"), TEXT("100 маны за 8 секунд. Удар героя прерывает"), 50},
		{TEXT("Сторожевой огонь"), TEXT("Тайный дозор на 5 минут, до 3 на команду"), 50},
		{TEXT("Видящий камень"), TEXT("3 минуты показывает чужие дозоры и капканы рядом. Встань на них, чтобы сломать"), 75},
		{TEXT("Свиток возврата"), TEXT("3 секунды стоишь, потом перенос к своей башне у курсора или на базу"), 80},
		{TEXT("Клинок"), TEXT("+14 к урону"), 300, -1, -1, 14},
		{TEXT("Кольчуга"), TEXT("+130 здоровья, +10 брони"), 300, -1, -1, 0, 130, 10},
		{TEXT("Сапоги"), TEXT("+25 к скорости"), 250, -1, -1, 0, 0, 0, 25},
		{TEXT("Перчатки"), TEXT("+15% скорости атаки"), 350, -1, -1, 0, 0, 0, 0, .15f},
		{TEXT("Амулет"), TEXT("+120 маны, +1 маны в секунду"), 300, -1, -1, 0, 0, 0, 0, 0, 120, 1},
		{TEXT("Кольцо жизни"), TEXT("+4 здоровья в секунду"), 300, -1, -1, 0, 0, 0, 0, 0, 0, 0, 4},
		{TEXT("Посох ученика"), TEXT("+12% урона навыков"), 400, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, .12f},
		{TEXT("Молот заставы"), TEXT("+40 урона, +25% скорости атаки. Удар может оглушить"), 1400, 5, 8, 40, 0, 0, 0, .25f},
		{TEXT("Кровавый шип"), TEXT("+45 урона. Атаки лечат на 18% урона"), 1500, 5, 10, 45, 0, 0, 0, 0, 0, 0, 2, 0, 0, .18f},
		{TEXT("Сердце голема"), TEXT("+550 здоровья, +10 брони, +12 здоровья в секунду"), 1600, 6, 10, 0, 550, 10, 0, 0, 0, 0, 12},
		{TEXT("Посох бури"), TEXT("+35% урона навыков, +300 маны, навыки чаще на 15%"), 1600, 11, 9, 0, 0, 0, 0, 0, 300, 2, 0, .35f, .15f},
		{TEXT("Сапоги дозорного"), TEXT("+55 скорости, +200 маны. Нажми: рывок на 450"), 1100, 7, 9, 0, 0, 0, 55, 0, 200, 1, 0, 0, 0, 0, 20},
		{TEXT("Знамя союза"), TEXT("+250 здоровья, +10 брони, +200 маны. Нажми: щит на 150 союзникам рядом"), 1300, 6, 9, 0, 250, 10, 0, 0, 200, 1, 0, 0, 0, 0, 45}};
	return D[FMath::Clamp(I, 0, ItemNum - 1)];
}
const TArray<int32>& Build(int32 Part)
{
	static const TArray<int32> B[5] = {{7, 13, 12, 14, 16}, {7, 15, 16, 14, 13}, {17, 14, 7, 12, 16}, {7, 16, 17, 15, 14}, {7, 17, 16, 15, 14}}; return B[FMath::Clamp(Part, 0, 4)];
}
int32 AMobaUnit::Find(int32 I) const { for (int32 s = 0; s < 6; ++s) if (Bag[s] == I + 1) return s; return -1; }
bool AMobaUnit::AtHome() const { return FVector::Dist2D(GetActorLocation(), Home()) < 800; }
/** price left after the parts already carried; Used lists their slots */
int32 AMobaUnit::Price(int32 I, TArray<int32>* Used) const
{
	const FItemDef& D = Item(I); int32 C = D.Cost; TArray<int32> U; for (int32 P : {D.A, D.B}) if (P >= 0) for (int32 s = 0; s < 6; ++s) if (Bag[s] == P + 1 && !U.Contains(s)) { U.Add(s); C -= Item(P).Cost; break; }
	if (Used) *Used = U; return C;
}
/** why it cannot be bought right now, or nullptr */
const TCHAR* AMobaUnit::Refuse(int32 I) const
{
	const AMobaGame* G = Game(); if (!G || I < 0 || I >= ItemNum) return TEXT("нет такого"); TArray<int32> U; const int32 C = Price(I, &U), S = Find(I);
	if (Alive() && !AtHome()) return TEXT("купить можно только на базе");
	if (I >= 12 && S >= 0) return TEXT("такой уже есть"); if ((I == 7 && (S >= 0 || Find(16) >= 0))) return TEXT("сапоги уже есть");
	if (I == 2 && G->Stock[int32(Team)] <= 0) return TEXT("дозоров пока нет, скоро будут");
	if (Gold < C) return TEXT("не хватает золота");
	if (I < 5 && S >= 0) return Num[S] < 5 ? nullptr : TEXT("больше пяти не унести");
	if (!U.Num() && Find(-1) < 0) return TEXT("сумка полна"); return nullptr;
}
bool AMobaUnit::Buy(int32 I)
{
	if (!HasAuthority() || Refuse(I)) return false;
	TArray<int32> U; const int32 C = Price(I, &U); Gold -= C; if (I == 2) --Game()->Stock[int32(Team)];
	if (I < 5) if (const int32 S = Find(I); S >= 0) { ++Num[S]; return true; }
	for (int32 s : U) { Bag[s] = 0; Num[s] = 0; BagCool[s] = 0; }
	const int32 S = Find(-1); Bag[S] = I + 1; Num[S] = 1; BagCool[S] = 0; Recalc(); return true;
}
bool AMobaUnit::Sell(int32 S)
{
	if (!HasAuthority() || S < 0 || S > 5 || !Bag[S] || (Alive() && !AtHome())) return false;
	Gold += Item(Bag[S] - 1).Cost / 2; if (--Num[S] <= 0) { Bag[S] = 0; Num[S] = 0; BagCool[S] = 0; } Recalc(); return true;
}
void AMobaUnit::Swap(int32 A, int32 B) { if (HasAuthority() && A >= 0 && B >= 0 && A < 6 && B < 6) { ::Swap(Bag[A], Bag[B]); ::Swap(Num[A], Num[B]); ::Swap(BagCool[A], BagCool[B]); } }
void AMobaUnit::OnRep_Bag() { Recalc(); }
/** sums the bag; the host also moves the limits of health and mana */
void AMobaUnit::Recalc()
{
	const FStats Was = St; St = FStats(); bool Unique[ItemNum] = {};
	for (int32 s = 0; s < 6; ++s) if (Bag[s])
	{
		const int32 I = Bag[s] - 1; if (I >= 12 && Unique[I]) continue; Unique[I] = true; const FItemDef& D = Item(I);
		St.Dmg += D.Dmg; St.HP += D.HP; St.Armor += D.Armor; St.Speed = FMath::Max(St.Speed, D.Speed); St.Haste += D.Haste; St.Mana += D.Mana; St.ManaReg += D.ManaReg; St.Reg += D.Reg; St.Amp += D.Amp; St.Quick += D.Quick; St.Steal += D.Steal;
	}
	if (!HasAuthority()) return;
	if (const float X = St.HP - Was.HP; X != 0) { const float K = HP / MaxHP; MaxHP += X; if (Alive()) HP = FMath::Clamp(X > 0 ? HP + X : MaxHP * K, 1.f, MaxHP); }
	if (const float X = St.Mana - Was.Mana; X != 0) { MaxMana += X; Mana = FMath::Clamp(Mana + FMath::Max(0.f, X), 0.f, MaxMana); }
}
bool AMobaUnit::Use(int32 S, FVector P)
{
	if (!HasAuthority() || !Alive() || StunT > 0 || S < 0 || S > 5 || !Bag[S] || BagCool[S] > 0) return false;
	AMobaGame* G = Game(); const int32 I = Bag[S] - 1; const FVector L = GetActorLocation(); FVector D = (P - L) * FVector(1, 1, 0);
	switch (I)
	{
		case 0: if (HP >= MaxHP - 1) return false; RegenT = 8; break;
		case 1: if (Mana >= MaxMana - 1) return false; BrewT = 8; break;
		case 2: { const FVector Q(FMobaMap::Snap(FVector2D(L + D.GetClampedToMaxSize(550))), 0); G->Trim(EThing::Ward, this, 3, true); AMobaThing::Put(this, EThing::Ward, Q, 60, 300); Gold += 15; Earned += 15; G->Sfx(TEXT("Buy"), L, .5f); break; }
		case 3: SeerT = 180; break;
		case 4: ChannelT = 3; TeleTo = Home(); { float Best = FVector::Dist2D(P, Home()); for (AMobaUnit* U : G->Units) if (U && U->Kind == EKind::Tower && U->Alive() && U->Team == Team) if (const float Q = FVector::Dist2D(P, U->GetActorLocation()); Q < Best) { Best = Q; TeleTo = FMobaMap::Ground(FMobaMap::Snap(U->Spot() + (FVector2D(Home()) - U->Spot()).GetSafeNormal() * 330)); } } OrderStop(); G->Ring(L, 120, FLinearColor(.4f, .7f, 1), 3, true); break;
		case 16: { if (RootT > 0) return false; if (D.IsNearlyZero()) D = GetActorForwardVector(); FVector2D To(L); for (float K = 450; K > 0; K -= 50) if (const FVector2D Q = FVector2D(L + D.GetSafeNormal() * K); FMobaMap::Walk(Q)) { To = Q; break; } G->Burst(L + FVector(0, 0, 60), FLinearColor(.7f, .85f, 1), 14, 260, 9, .4f); SetActorLocation(FMobaMap::Ground(To)); OrderStop(); break; }
		case 17: for (AMobaUnit* U : G->Heroes) if (U && U->Alive() && U->Team == Team && FVector::Dist2D(L, U->GetActorLocation()) < 750) { U->Shield = FMath::Max(U->Shield, 150.f); U->ShieldT = 6; U->bBarkBurst = false; } G->Ring(L, 750, FLinearColor(.3f, 1, .7f), .7f); G->Sfx(TEXT("WarCry"), L, .5f); break;
		default: return false;
	}
	BagCool[S] = I < 5 ? 1 : Item(I).Cool; if (I < 5 && --Num[S] <= 0) { Bag[S] = 0; Num[S] = 0; }
	return true;
}
