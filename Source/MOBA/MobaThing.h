#pragma once
#include "GameFramework/Actor.h"
#include "MobaUnit.h"
#include "MobaThing.generated.h"

/** what can lie on the ground for a while */
UENUM() enum class EThing : uint8 { Puddle, Flask, Mire, Grove, Storm, Trap, Flower, Owl, Ward, Rune };

/** a patch, a trap, a ward or a rune. The host decides what it does, every machine draws it */
UCLASS()
class AMobaThing : public AActor
{
	GENERATED_BODY()
public:
	AMobaThing();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	static AMobaThing* Put(AMobaUnit* By, EThing Type, const FVector& P, float Radius, float Life, float Power = 0, bool bMaster = false);
	static AMobaThing* PutRune(AMobaGame* G, uint8 Sub, const FVector& P);
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type) override;
	virtual void Tick(float Dt) override;
	UPROPERTY(Replicated) EThing Type = EThing::Puddle; UPROPERTY(Replicated) ETeam Team = ETeam::Neutral; UPROPERTY(Replicated) uint8 Sub = 0;
	UPROPERTY(Replicated) float Radius = 200; UPROPERTY(Replicated) TObjectPtr<AMobaUnit> By;
	bool Secret() const { return Type == EThing::Trap || Type == EThing::Ward; }
	float Sight() const { return Type == EThing::Ward ? 1300 : Type == EThing::Owl ? 900 : Type == EThing::Trap ? 300 : 0; }
	bool Shown[2] = {false, false};       // who can see it, refreshed with the fog
	float Life = 1, Age = 0;
private:
	float Power = 0, BeatT = 0, DrawT = 0, BreakT = 0; bool bMaster = false; TMap<TWeakObjectPtr<AMobaUnit>, float> Stay;
	void Beat(AMobaGame* G);
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Mesh;
};
