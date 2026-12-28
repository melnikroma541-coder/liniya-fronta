#include "MobaAnim.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

struct FMobaProxy : public FAnimInstanceProxy
{
	explicit FMobaProxy(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	const UAnimSequence* Cur = nullptr; const UAnimSequence* Prev = nullptr;
	float T = 0, PrevT = 0, Alpha = 1; bool bLoop = true, bPrevLoop = true;

	virtual void PreUpdate(UAnimInstance* I, float Dt) override
	{
		FAnimInstanceProxy::PreUpdate(I, Dt);
		const UMobaAnim* A = CastChecked<UMobaAnim>(I);
		Cur = A->Cur; Prev = A->Prev; T = A->T; PrevT = A->PrevT; Alpha = A->Alpha; bLoop = A->bLoop; bPrevLoop = A->bPrevLoop;
	}
	static void Sample(const UAnimSequence* S, float Time, bool bLoop, FPoseContext& Out)
	{
		FAnimationPoseData D(Out);
		S->GetAnimationPose(D, FAnimExtractContext(double(Time), false, {}, bLoop));
	}
	virtual bool Evaluate(FPoseContext& Out) override
	{
		if (!Cur) { Out.ResetToRefPose(); return true; }
		if (!Prev || Alpha >= 1) { Sample(Cur, T, bLoop, Out); return true; }
		FPoseContext A(this), B(this);
		A.Pose.SetBoneContainer(&Out.Pose.GetBoneContainer()); B.Pose.SetBoneContainer(&Out.Pose.GetBoneContainer());
		Sample(Cur, T, bLoop, A); Sample(Prev, PrevT, bPrevLoop, B);
		FAnimationPoseData DA(A), DB(B), DO(Out);
		FAnimationRuntime::BlendTwoPosesTogether(DA, DB, FMath::SmoothStep(0.f, 1.f, Alpha), DO);
		return true;
	}
};

FAnimInstanceProxy* UMobaAnim::CreateAnimInstanceProxy() { return new FMobaProxy(this); }

static float Advance(const UAnimSequence* S, float T, float D, bool bLoop)
{
	const float L = S->GetPlayLength();
	return bLoop ? FMath::Fmod(T + D, L) : FMath::Min(T + D, L);
}
void UMobaAnim::NativeUpdateAnimation(float Dt)
{
	if (Cur) T = Advance(Cur, T, Dt * Rate, bLoop);
	if (Prev && Alpha < 1) { PrevT = Advance(Prev, PrevT, Dt * PrevRate, bPrevLoop); Alpha = FMath::Min(1.f, Alpha + Dt / Blend); }
}
void UMobaAnim::Play(UAnimSequence* Seq, bool bInLoop, float InRate, float InBlend)
{
	if (!Seq) return;
	if (Seq == Cur && bInLoop && bLoop) { Rate = InRate; return; }
	Prev = Cur; PrevT = T; bPrevLoop = bLoop; PrevRate = Rate;
	Cur = Seq; T = 0; bLoop = bInLoop; Rate = InRate; Blend = InBlend; Alpha = Prev ? 0 : 1;
}
