#pragma once

#include "CityRules.h"
#include "Engine/DeveloperSettings.h"
#include "CityGameSettings.generated.h"

class UAnimInstance;
class USkeletalMesh;
class UStaticMesh;

/** Every tuning value and swappable model. Edit in Project Settings > Game > City Game, or Config/DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "City Game"))
class UCityGameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Economy", meta = (ClampMin = 0)) int64 StartingMoney = 0;
	UPROPERTY(Config, EditAnywhere, Category = "Economy", meta = (ClampMin = 0, ClampMax = 100)) int32 SellBackPercent = 50;
	UPROPERTY(Config, EditAnywhere, Category = "Economy") TArray<FCityShop> Shops;
	UPROPERTY(Config, EditAnywhere, Category = "Economy") TArray<FCityItem> Items;

	UPROPERTY(Config, EditAnywhere, Category = "Train", meta = (ClampMin = 1)) float TrainRideSeconds = 60.f;
	UPROPERTY(Config, EditAnywhere, Category = "Train") FName HomeStop;
	UPROPERTY(Config, EditAnywhere, Category = "Train") TArray<FCityStop> Stops;

	UPROPERTY(Config, EditAnywhere, Category = "Art") TSoftObjectPtr<USkeletalMesh> PlayerMesh;
	UPROPERTY(Config, EditAnywhere, Category = "Art") TSoftClassPtr<UAnimInstance> PlayerAnimClass;
	/** Real models that replace placeholder props, by name: Tree, Palm, Bench, TrainCar. */
	UPROPERTY(Config, EditAnywhere, Category = "Art") TMap<FName, TSoftObjectPtr<UStaticMesh>> PropMeshes;
};
