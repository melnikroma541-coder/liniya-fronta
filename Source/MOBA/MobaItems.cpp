// Everything the shop sells and what a hero does with it. Only the host changes gold and bags
#include "MobaUnit.h"
#include "MobaGame.h"
#include "MobaThing.h"

const FItemDef& Item(int32 I)
{
	//  title, note, price, parts, damage, health, armour, speed, attack speed, mana, mana/s, health/s, spell power, cooldown, life steal, reuse time, spell resistance
	static const FItemDef D[ItemNum] = {
		{TEXT("Фляга лечения"), TEXT("150 здоровья за 8 секунд. Удар героя прерывает"), 60},
		{TEXT("Настой маны"), TEXT("100 маны за 8 секунд. Удар героя прерывает"), 50},
		{TEXT("Сторожевой огонь"), TEXT("Тайный дозор на 5 минут, до 3 на команду"), 50},
		{TEXT("Видящий камень"), TEXT("3 минуты показывает чужие дозоры и капканы рядом. Встань на них, чтобы сломать"), 75},
		{TEXT("Дымовая шашка"), TEXT("Нажми: ты и союзники рядом невидимы 12 секунд и бежите быстрее"), 120, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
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
		{TEXT("Знамя союза"), TEXT("+250 здоровья, +10 брони, +200 маны. Нажми: щит на 150 союзникам рядом"), 1300, 6, 9, 0, 250, 10, 0, 0, 200, 1, 0, 0, 0, 0, 45},
		//                                                                                    price  parts   dmg  hp  arm spd  haste  mana m/s h/s  amp   quick steal cool resist
		{TEXT("Топор дровосека"), TEXT("+10 урона, +35% урона по крипам и лесным монстрам"), 500, -1, -1, 10},
		{TEXT("Плащ стражника"), TEXT("Урон навыков по тебе меньше на 15%"), 400, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, .15f},
		{TEXT("Тёмный камень"), TEXT("+20 урона, +5% скорости атаки"), 800, -1, -1, 20, 0, 0, 0, .05f},
		{TEXT("Жнец"), TEXT("+30 урона, +35% по крипам. Атаки задевают всех рядом на 40% урона"), 1900, 18, 5, 30},
		{TEXT("Рука жадности"), TEXT("+30% скорости атаки, +35% по крипам. Нажми: крип превращается в 150 золота"), 1700, 8, 18, 10, 0, 0, 0, .3f, 0, 0, 0, 0, 0, 0, 90},
		{TEXT("Саван стража"), TEXT("+150 здоровья, +150 маны, защита от навыков. Нажми: снимает с союзника всё плохое и даёт щит 250"), 1500, 19, 9, 0, 150, 0, 0, 0, 150, 1, 0, 0, 0, 0, 30, .15f},
		{TEXT("Крест целителя"), TEXT("+200 здоровья, +200 маны, +6 здоровья в секунду. Нажми: лечит своих рядом на 250"), 1800, 10, 9, 0, 200, 0, 0, 0, 200, 1, 6, 0, 0, 0, 45},
		{TEXT("Янтарная колыбель"), TEXT("+15% урона навыков, защита. Нажми: враг или союзник на 2,5 секунды застывает и неуязвим"), 2100, 11, 19, 0, 100, 8, 0, 0, 100, 0, 0, .15f, 0, 0, 50, .15f},
		{TEXT("Посох ветра"), TEXT("+200 здоровья, +12% урона навыков. Нажми: толкает тебя, союзника или врага на 500 вперёд"), 1600, 11, 10, 0, 200, 0, 0, 0, 0, 0, 4, .12f, 0, 0, 22},
		{TEXT("Клык перехода"), TEXT("+10 урона, +120 маны. Нажми: мгновенный прыжок на 900. Не работает 3 секунды после удара героя"), 2000, 20, 9, 10, 0, 0, 0, 0, 120, 1, 0, 0, 0, 0, 14},
		{TEXT("Плащ тумана"), TEXT("+20 урона, защита от навыков. Нажми: невидимость на 8 секунд и скорость"), 1800, 20, 19, 20, 0, 0, 0, .1f, 0, 0, 0, 0, 0, 0, 28, .15f},
		{TEXT("Барабан набега"), TEXT("+200 здоровья, +8 брони. Нажми: команда рядом 6 секунд бежит и бьёт быстрее"), 1300, 6, 10, 0, 200, 8, 0, 0, 0, 0, 4, 0, 0, 0, 40},
		{TEXT("Коготь охоты"), TEXT("+18 урона, +4 здоровья в секунду. Нажми: замедляет врага и крадёт его скорость"), 1000, 5, 10, 18, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 25},
		{TEXT("Осколок грома"), TEXT("+20 урона, +25% скорости атаки. Каждая пятая атака бьёт молнией четверых"), 1700, 8, 5, 20, 0, 0, 0, .25f},
		{TEXT("Сокрушитель"), TEXT("+60 урона. Каждый четвёртый удар двойной"), 2800, 20, 5, 60},
		{TEXT("Пустотная игла"), TEXT("+35 урона, +15% скорости атаки. Раненые тобой получают на 12% больше урона"), 2200, 20, 8, 35, 0, 0, 0, .15f},
		{TEXT("Каменная воля"), TEXT("+25 урона, +300 здоровья. Нажми: 4 секунды на тебя не действуют навыки врагов"), 2600, 6, 18, 25, 300, 5, 0, 0, 0, 0, 0, 0, 0, 0, 75},
		{TEXT("Вторая искра"), TEXT("+500 здоровья, +10 брони. Раз в 4 минуты возрождает на месте"), 3000, 6, 10, 0, 500, 10, 0, 0, 0, 0, 6, 0, 0, 0, 240},
		{TEXT("Шипастый панцирь"), TEXT("+14 урона, +150 здоровья, +15 брони. Нажми: 4 секунды возвращает 60% урона обидчику"), 2000, 6, 5, 14, 150, 15, 0, 0, 0, 0, 0, 0, 0, 0, 45},
		{TEXT("Ледяное сердце"), TEXT("+250 здоровья, +20 брони, +250 маны. Враги рядом бьют на 25% медленнее"), 2200, 6, 9, 0, 250, 20, 0, 0, 250, 1},
		{TEXT("Око тишины"), TEXT("+15% урона навыков, +250 маны. Нажми: область немоты на 2,5 секунды"), 2100, 11, 10, 0, 0, 0, 0, 0, 250, 2, 4, .15f, 0, 0, 50},
		{TEXT("Посох заката"), TEXT("+30% урона навыков, +20 урона. Нажми: 500 урона одному врагу"), 2700, 11, 20, 20, 0, 0, 0, 0, 0, 0, 0, .3f, 0, 0, 70},
		{TEXT("Песочные часы"), TEXT("+400 маны, +4 маны в секунду, защита от навыков. Нажми: все навыки готовы снова"), 3200, 9, 19, 0, 150, 0, 0, 0, 400, 4, 0, 0, 0, 0, 150, .15f}};
	return D[FMath::Clamp(I, 0, ItemNum - 1)];
}
const TArray<int32>& Build(int32 Part, int32 Style)
{
	static const TArray<int32> B[5][3] = {
		{{Boots, Thorn, Maul, Reaper, Crusher, Spark2}, {Boots, Greed, Thunder, Needle, Crusher, Will}, {Boots, Thorn, MistCloak, Crusher, Will, Needle}},          // steady, farm, assassin
		{{Boots, StormStaff, WatchBoots, Fang, SunStaff, Sands}, {Boots, Cradle, StormStaff, SilentEye, WatchBoots, Sands}, {Boots, Thunder, StormStaff, SunStaff, WatchBoots, Fang}},
		{{UnionFlag, Boots, GolemHeart, Fang, Spikes_, IceHeart}, {Drum, Boots, GolemHeart, Will, IceHeart, Spikes_}, {Boots, Spikes_, GolemHeart, UnionFlag, Spark2, Will}},
		{{Boots, Claw, WatchBoots, WindStaff, UnionFlag, Cradle}, {Boots, Fang, Drum, Shroud, WatchBoots, SilentEye}, {Boots, WindStaff, Cross, UnionFlag, WatchBoots, SilentEye}},
		{{Boots, Cross, UnionFlag, Shroud, WatchBoots, WindStaff}, {Drum, Boots, Cross, Cradle, Shroud, WatchBoots}, {Boots, WindStaff, Shroud, Cross, UnionFlag, WatchBoots}}};
	return B[FMath::Clamp(Part, 0, 4)][FMath::Clamp(Style, 0, 2)];
}
int32 AMobaUnit::Find(int32 I) const { for (int32 s = 0; s < 6; ++s) if (Bag[s] == I + 1) return s; return -1; }
bool AMobaUnit::AtHome() const { return FVector::Dist2D(GetActorLocation(), Home()) < 900; }
/** bag slots whose parts are promised to goods that are still on the way, one bit each */
int32 AMobaUnit::Reserved() const
{
	int32 M = 0; for (int32 k = 0; k < 4; ++k) if (Crate[k]) { const FItemDef& D = Item(Crate[k] - 1); for (int32 b = 0; b < 2; ++b) if (CrateUse[k] & 1 << b) for (int32 s = 0; s < 6; ++s) if (Bag[s] == (b ? D.B : D.A) + 1 && !(M & 1 << s)) { M |= 1 << s; break; } }
	return M;
}
/** price left after the parts already carried; Used lists their slots */
int32 AMobaUnit::Price(int32 I, TArray<int32>* Used) const
{
	const FItemDef& D = Item(I); int32 C = D.Cost; const int32 Res = Reserved(); TArray<int32> U; for (int32 P : {D.A, D.B}) if (P >= 0) for (int32 s = 0; s < 6; ++s) if (Bag[s] == P + 1 && !U.Contains(s) && !(Res & 1 << s)) { U.Add(s); C -= Item(P).Cost; break; }
	if (Used) *Used = U; return C;
}
/** why it cannot be bought right now, or nullptr */
const TCHAR* AMobaUnit::Refuse(int32 I) const
{
	const AMobaGame* G = Game(); if (!G || I < 0 || I >= ItemNum) return TEXT("нет такого"); TArray<int32> U; const int32 C = Price(I, &U), S = Find(I); const bool bFar = Alive() && !AtHome();
	auto Coming = [this](int32 Q) { for (uint8 K : Crate) if (K == Q + 1) return true; return false; };
	if (IsCombined(I) && (S >= 0 || Coming(I))) return TEXT("такой уже есть"); if (I == Boots && (S >= 0 || Find(WatchBoots) >= 0 || Coming(I) || Coming(WatchBoots))) return TEXT("сапоги уже есть");
	if (I == WardStone && G->Stock[int32(Team)] <= 0) return TEXT("дозоров пока нет, скоро будут");
	if (Gold < C) return TEXT("не хватает золота");
	if (bFar) { for (int32 k = 0; k < 4; ++k) if (!Crate[k]) return nullptr; return TEXT("в Караване нет места: четыре твои вещи уже едут"); }
	if (IsUsedUp(I) && S >= 0) return Num[S] < 5 ? nullptr : TEXT("больше пяти не унести");
	if (!U.Num() && Find(-1) < 0) return TEXT("сумка полна"); return nullptr;
}
bool AMobaUnit::Buy(int32 I)
{
	if (!HasAuthority() || Refuse(I)) return false;
	TArray<int32> U; const int32 C = Price(I, &U); Gold -= C; if (I == WardStone) --Game()->Stock[int32(Team)];
	if (Alive() && !AtHome())   // far from home: the caravan brings it, the parts stay in the bag until then
	{
		for (int32 k = 0; k < 4; ++k) if (!Crate[k]) { Crate[k] = I + 1; CrateNum[k] = 1; CrateOn[k] = 0; CrateUse[k] = 0; for (int32 s : U) CrateUse[k] |= Bag[s] == Item(I).A + 1 && !(CrateUse[k] & 1) ? 1 : 2; break; }
		return true;
	}
	if (IsUsedUp(I)) if (const int32 S = Find(I); S >= 0) { ++Num[S]; return true; }
	for (int32 s : U) { Bag[s] = 0; Num[s] = 0; BagCool[s] = 0; }
	const int32 S = Find(-1); Bag[S] = I + 1; Num[S] = 1; BagCool[S] = 0; Recalc(); return true;
}
/** a crate reaches its owner; false if there is no room for it yet */
bool AMobaUnit::Receive(int32 k)
{
	if (!HasAuthority() || !Crate[k]) return false; const int32 I = Crate[k] - 1; const FItemDef& D = Item(I);
	if (IsUsedUp(I)) if (const int32 S = Find(I); S >= 0 && Num[S] < 5) { ++Num[S]; Crate[k] = 0; return true; }
	TArray<int32> U; for (int32 b = 0; b < 2; ++b) if (CrateUse[k] & 1 << b) for (int32 s = 0; s < 6; ++s) if (Bag[s] == (b ? D.B : D.A) + 1 && !U.Contains(s)) { U.Add(s); break; }
	if (!U.Num() && Find(-1) < 0) return false;
	for (int32 s : U) { Bag[s] = 0; Num[s] = 0; BagCool[s] = 0; }
	const int32 S = Find(-1); Bag[S] = I + 1; Num[S] = 1; BagCool[S] = 0; Crate[k] = 0; CrateUse[k] = 0; Recalc(); return true;
}
bool AMobaUnit::Sell(int32 S)
{
	if (!HasAuthority() || S < 0 || S > 5 || !Bag[S] || (Alive() && !AtHome()) || (Reserved() & 1 << S)) return false;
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
		const int32 I = Bag[s] - 1; if (IsCombined(I) && Unique[I]) continue; Unique[I] = true; const FItemDef& D = Item(I);
		St.Dmg += D.Dmg; St.HP += D.HP; St.Armor += D.Armor; St.Speed = FMath::Max(St.Speed, D.Speed); St.Haste += D.Haste; St.Mana += D.Mana; St.ManaReg += D.ManaReg; St.Reg += D.Reg; St.Amp += D.Amp; St.Quick += D.Quick; St.Steal += D.Steal; St.Resist = FMath::Max(St.Resist, D.Resist);
	}
	if (!HasAuthority()) return;
	if (const float X = St.HP - Was.HP; X != 0) { const float K = HP / MaxHP; MaxHP += X; if (Alive()) HP = FMath::Clamp(X > 0 ? HP + X : MaxHP * K, 1.f, MaxHP); }
	if (const float X = St.Mana - Was.Mana; X != 0) { MaxMana += X; Mana = FMath::Clamp(Mana + FMath::Max(0.f, X), 0.f, MaxMana); }
}
bool AMobaUnit::Use(int32 S, FVector P)
{
	if (!HasAuthority() || !Alive() || StunT > 0 || StasisT > 0 || S < 0 || S > 5 || !Bag[S] || BagCool[S] > 0) return false;
	AMobaGame* G = Game(); const int32 I = Bag[S] - 1; const FVector L = GetActorLocation(); FVector D = (P - L) * FVector(1, 1, 0); const FVector Way = D.IsNearlyZero() ? GetActorForwardVector() : D.GetSafeNormal(); FVector At = P;
	auto Pals = [&](float R, TFunctionRef<void(AMobaUnit*)> Do) { for (AMobaUnit* U : G->Heroes) if (U && U->Alive() && U->Team == Team && FVector::Dist2D(L, U->GetActorLocation()) < R) Do(U); };
	auto Aimed = [&](float R, bool bAlly) { AMobaUnit* U = HeroNear(P, 300, bAlly); return U && FVector::Dist2D(U->GetActorLocation(), L) < R + 60 ? U : nullptr; };
	auto Jump = [&](float R) { FVector2D To(L); const float M = D.IsNearlyZero() ? R : FMath::Min(R, float(D.Size())); for (float K = M; K > 0; K -= 50) if (const FVector2D Q = FVector2D(L + Way * K); FMobaMap::Walk(Q)) { To = Q; break; } EndAction(); SetActorLocation(FMobaMap::Ground(To)); OrderStop(); };
	switch (I)
	{
		case Flask_: if (HP >= MaxHP - 1) return false; RegenT = 8; break;
		case Brew_: if (Mana >= MaxMana - 1) return false; BrewT = 8; break;
		case WardStone: { const FVector Q(FMobaMap::Snap(FVector2D(L + D.GetClampedToMaxSize(550))), 0); G->Trim(EThing::Ward, this, 3, true); AMobaThing::Put(this, EThing::Ward, Q, 60, 300); Gold += 15; Earned += 15; break; }
		case SeerStone: SeerT = 180; break;
		case Smoke: Pals(800, [](AMobaUnit* U) { U->HideT = 12; U->Haste(12, .2f); }); break;
		case WatchBoots: if (RootT > 0) return false; Jump(450); break;
		case UnionFlag: Pals(750, [](AMobaUnit* U) { U->Shield = FMath::Max(U->Shield, 150.f); U->ShieldT = 6; U->bBarkBurst = false; }); break;
		case Greed: { AMobaUnit* B = nullptr; float Bd = 700; G->Around(P, 260, [&](AMobaUnit* U) { if (U->Team != Team && (U->IsCreep() || (U->IsMonster() && U->Kind != EKind::Boss && U->Vet < 1.5f)) && FVector::Dist2D(U->GetActorLocation(), L) < Bd) { Bd = FVector::Dist2D(U->GetActorLocation(), L); B = U; } }); if (!B) return false; At = B->GetActorLocation(); B->TakeHit(99999, this); G->Pay(this, 150, At); break; }
		case Shroud: { AMobaUnit* U = Aimed(800, true); if (!U) U = this; At = U->GetActorLocation(); U->StunT = U->RootT = U->SilenceT = U->SlowT = U->WeakT = U->VulnT = U->BleedT = U->CurseT = U->RustT = 0; U->Shield = FMath::Max(U->Shield, 250.f); U->ShieldT = 7; U->bBarkBurst = false; break; }
		case Cross: Pals(800, [this](AMobaUnit* U) { U->Heal(250, true, this); }); break;
		case Cradle: { AMobaUnit* U = Aimed(700, false); if (!U) U = Aimed(700, true); if (!U || (U->Team != Team && !U->Free())) return false; At = U->GetActorLocation(); U->EndAction(); U->OrderStop(); U->StasisT = 2.5f; U->PullT = 0; U->DashT = 0; break; }
		case WindStaff: { AMobaUnit* U = Aimed(700, false); if (!U) U = Aimed(700, true); if (!U) U = this; if (U->RootT > 0 && U->Team == Team) U->RootT = 0; At = U->GetActorLocation(); const FVector F = U == this ? Way : U->GetActorForwardVector(); const float Was = U->StunT; U->Pull(At + F * 500, .35f); if (U->Team == Team) U->StunT = Was; break; }
		case Fang: if (HurtT > 0 || RootT > 0) return false; G->Tell(EFx::Item, this, nullptr, I, L); ShowItem(I, L); Jump(900); At = GetActorLocation(); break;
		case MistCloak: HideT = 8; Haste(8, .2f); break;
		case Drum: Pals(900, [](AMobaUnit* U) { U->Haste(6, .22f); U->FuryT = FMath::Max(U->FuryT, 6.f); }); break;
		case Claw: { AMobaUnit* U = Aimed(700, false); if (!U) return false; At = U->GetActorLocation(); U->Slow(3); U->TakeHit(60, this); Haste(3, .3f); break; }
		case Will: ImmuneT = WillT = 4; StunT = RootT = SilenceT = SlowT = 0; break;
		case Spikes_: SpikeT = 4; break;
		case SilentEye: At = L + D.GetClampedToMaxSize(900); G->Around(At, 350, [&](AMobaUnit* U) { if (U->Team != Team && !U->IsBuilding()) U->Mute(2.5f); }); break;
		case SunStaff: { AMobaUnit* U = Aimed(850, false); if (!U) return false; At = U->GetActorLocation(); U->TakeHit(500 * (1 + St.Amp * .5f), this); break; }
		case Sands: { bool bAny = false; for (float& C : Cool) { bAny |= C > 0; C = 0; } if (!bAny) return false; break; }
		default: return false;
	}
	G->Tell(EFx::Item, this, nullptr, I, At); ShowItem(I, At);
	BagCool[S] = IsUsedUp(I) ? 1 : Item(I).Cool; if (IsUsedUp(I) && --Num[S] <= 0) { Bag[S] = 0; Num[S] = 0; }
	return true;
}
/** what using an item looks and sounds like, on every machine */
void AMobaUnit::ShowItem(int32 I, const FVector& P)
{
	AMobaGame* G = Game(); const FVector L = GetActorLocation(), Up(0, 0, 90); const FLinearColor Leaf(.3f, 1, .7f), Sun(1, .45f, .1f), Void(.55f, .25f, 1), Honey(1, .6f, .12f), Fog(.5f, .52f, .6f);
	switch (I)
	{
		case Flask_: G->Sfx(TEXT("Lekar_2"), L, .6f); G->Burst(L + Up, FLinearColor(1, .15f, .1f), 8, 140, 9, .7f, 1.4f); break;
		case Brew_: G->Sfx(TEXT("Lekar_2"), L, .6f); G->Burst(L + Up, FLinearColor(.15f, .4f, 1), 8, 140, 9, .7f, 1.4f); break;
		case WardStone: case SeerStone: G->Sfx(TEXT("Buy"), L, .5f); break;
		case Smoke: G->Sfx(TEXT("Smoke"), L); G->Burst(L + Up, Fog, 46, 330, 26, 1.2f, .5f, true); G->Ring(L, 800, Fog, .7f); break;
		case WatchBoots: G->Sfx(TEXT("Swing"), L); G->Burst(L + Up * .5f, FLinearColor(.6f, .8f, 1), 16, 320, 9, .4f); break;
		case UnionFlag: G->Sfx(TEXT("WarCry"), L, .6f); G->Ring(L, 750, Leaf, .7f, true); break;
		case Greed: G->Sfx(TEXT("Greed"), P); G->Burst(P + Up, FLinearColor(1, .7f, .08f), 34, 420, 12, .9f, 1.6f); break;
		case Shroud: G->Sfx(TEXT("Lekar_0"), P); G->Ring(P, 130, FLinearColor(1, .95f, .8f), .7f, true); G->Burst(P + Up, FLinearColor(1, .95f, .8f), 18, 200, 10, .8f, 1.5f); break;
		case Cross: G->Sfx(TEXT("Lekar_3"), L, .6f); G->Ring(L, 800, FLinearColor(.2f, 1, .35f), .9f, true); break;
		case Cradle: G->Sfx(TEXT("Amber"), P); G->Crown(TEXT("Crystal"), P, 70, 6, 1.5f, 2.5f, TEXT("M_Shot"), FLinearColor(.75f, .3f, .03f)); G->Ring(P, 140, Honey, 2.4f, true); break;
		case WindStaff: G->Sfx(TEXT("Top_2"), P); G->Burst(P + Up, Leaf, 22, 420, 10, .5f); break;
		case Fang: G->Sfx(TEXT("Blink"), P); G->Burst(P + Up, Void, 28, 420, 11, .5f); G->Ring(P, 130, Void, .4f, true); break;
		case MistCloak: G->Sfx(TEXT("Smoke"), L, .6f); G->Burst(L + Up, Fog, 24, 240, 17, .8f, .6f, true); break;
		case Drum: G->Sfx(TEXT("Drum"), L); G->Shake(L, .15f); G->Ring(L, 900, FLinearColor(1, .25f, .1f), .7f); G->Ring(L, 550, FLinearColor(1, .25f, .1f), .5f); break;
		case Claw: G->Sfx(TEXT("Swing"), P); G->Burst(P + Up, Honey, 16, 320, 10, .5f); break;
		case Will: G->Sfx(TEXT("Valun_1"), L); G->Orbit(this, TEXT("Crystal"), 4, 80, 90, .7f, 4, 200); G->Ring(L, 130, Honey, .8f, true); break;
		case Spikes_: G->Sfx(TEXT("HitMetal"), L); G->Orbit(this, TEXT("Spikes"), 4, 90, 60, .4f, 4, 160); break;
		case SilentEye: G->Sfx(TEXT("Top_1"), P); G->Ring(P, 350, Void, 1.1f, true); G->Burst(P + Up, Void, 26, 380, 12, .7f); break;
		case SunStaff: G->Sfx(TEXT("Sun"), P); G->Shake(P, .3f); G->Zap(P, 1.8f); G->Burst(P + Up, Sun, 44, 620, 15, .8f); G->Ring(P, 200, Sun, .6f, true); break;
		case Sands: G->Sfx(TEXT("Sands"), L); G->Orbit(this, TEXT("Rune"), 3, 95, 95, .35f, 1.2f, 500); G->Ring(L, 150, FLinearColor(1, .85f, .3f), .9f, true); break;
		case Spark2: G->Sfx(TEXT("Revive"), L); G->Burst(L + Up, Sun, 50, 480, 14, 1.1f, 1.6f); G->Ring(L, 240, Sun, 1.2f, true); break;
		default: break;
	}
}
