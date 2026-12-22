#pragma once

#include "CityRules.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CityGameSubsystem.generated.h"

UCLASS()
class UCitySave : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 1;

	/** Stays 0 by default: Unreal leaves default values out of the file, which would hide an old save's version. */
	UPROPERTY() int32 Version = 0;
	UPROPERTY() FCityLedger Player;
};

/** Owns the player's money, inventory and location, and saves after every change. */
UCLASS()
class UCityGameSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "City") const FCityLedger& GetPlayer() const { return Player; }
	UFUNCTION(BlueprintCallable, Category = "City") ECityResult Buy(FName ItemId, int32 Quantity);
	UFUNCTION(BlueprintCallable, Category = "City") ECityResult Sell(FName ItemId, int32 Quantity);
	UFUNCTION(BlueprintCallable, Category = "City") ECityResult Travel(FName StopId);

	static const FCityItem* FindItem(FName Id);
	static const FCityStop* FindStop(FName Id);
	static FText Describe(ECityResult Result);

private:
	void Save();

	UPROPERTY() FCityLedger Player;
	bool bCanSave = true;
};
