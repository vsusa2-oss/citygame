#pragma once

#include "CoreMinimal.h"
#include "CityRules.generated.h"

// Money, inventory and travel rules. No engine calls here, so Tests/Native can compile this file without Unreal.

USTRUCT(BlueprintType)
struct FCityShop
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") FText Name;
};

USTRUCT(BlueprintType)
struct FCityItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") FText Name;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") FName Shop;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") int64 Price = 0;
};

/** A place the train stops. A stop with no ticket is free to reach. */
USTRUCT(BlueprintType)
struct FCityStop
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") FText Name;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "City") FName Ticket;
};

UENUM(BlueprintType)
enum class ECityResult : uint8
{
	Ok,
	BadQuantity,
	NotEnoughMoney,
	NotOwned,
	NeedsTicket,
	AlreadyThere
};

/** What one competitor owns. The 15 AI players will use this same struct, so they follow the same rules. */
USTRUCT(BlueprintType)
struct FCityLedger
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "City") int64 Money = 0;
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "City") TMap<FName, int32> Items;
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "City") FName Stop;

	static constexpr int32 MaxPerTrade = 999;
	static constexpr int32 MaxOwned = 1000000;

	int32 Count(FName Item) const;
	ECityResult Buy(const FCityItem& Item, int32 Quantity);
	ECityResult Sell(const FCityItem& Item, int32 Quantity, int32 SellBackPercent);
	/** Uses up the ticket and moves to the stop. */
	ECityResult Travel(const FCityStop& To);

private:
	bool Remove(FName Item, int32 Quantity);
};
