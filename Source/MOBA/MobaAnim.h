#pragma once
#include "Animation/AnimInstance.h"
#include "MobaAnim.generated.h"
class UAnimSequence;

/** Plays one sequence at a time with a crossfade; no Animation Blueprint needed. */
UCLASS(Transient)
class UMobaAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	void Play(UAnimSequence* Seq, bool bInLoop, float InRate, float InBlend = .12f);
	UPROPERTY() TObjectPtr<UAnimSequence> Cur;
	UPROPERTY() TObjectPtr<UAnimSequence> Prev;
	float T = 0, PrevT = 0, Rate = 1, PrevRate = 1, Alpha = 1, Blend = .12f;
	bool bLoop = true, bPrevLoop = true;
protected:
	virtual void NativeUpdateAnimation(float Dt) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
