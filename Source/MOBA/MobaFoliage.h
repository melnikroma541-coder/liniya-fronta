#pragma once
#include "GameFramework/Actor.h"
#include "MobaFoliage.generated.h"

/** Grass, flowers and pebbles, scattered when the match loads (not stored in the map, so not visible in the editor) */
UCLASS()
class AMobaFoliage : public AActor
{
	GENERATED_BODY()
public:
	AMobaFoliage();
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere, Category = MOBA) float Density = 1;
};
