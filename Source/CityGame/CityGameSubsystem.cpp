#include "CityGameSubsystem.h"

#include "CityGameSettings.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogCityGame, Log, All);

static const TCHAR* SaveSlot = TEXT("CityGame");

void UCityGameSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UCityGameSettings* Settings = GetDefault<UCityGameSettings>();
	for (const FCityItem& Item : Settings->Items)
	{
		UE_CLOG(!Settings->Shops.ContainsByPredicate([&](const FCityShop& Shop) { return Shop.Id == Item.Shop; }),
			LogCityGame, Error, TEXT("Item %s is sold in unknown shop %s"), *Item.Id.ToString(), *Item.Shop.ToString());
	}
	for (const FCityStop& Stop : Settings->Stops)
	{
		UE_CLOG(!Stop.Ticket.IsNone() && !FindItem(Stop.Ticket),
			LogCityGame, Error, TEXT("Stop %s needs unknown ticket %s"), *Stop.Id.ToString(), *Stop.Ticket.ToString());
	}

	Player.Money = Settings->StartingMoney;
	Player.Stop = Settings->HomeStop;

	if (!UGameplayStatics::DoesSaveGameExist(SaveSlot, 0))
	{
		return;
	}
	const UCitySave* Loaded = Cast<UCitySave>(UGameplayStatics::LoadGameFromSlot(SaveSlot, 0));
	if (!Loaded || Loaded->Version > UCitySave::CurrentVersion)
	{
		// Leave the file alone, so an unreadable or newer save is never overwritten.
		bCanSave = false;
		UE_LOG(LogCityGame, Error, TEXT("Save could not be read. Playing without saving."));
		return;
	}
	Player = Loaded->Player;
	if (!FindStop(Player.Stop))
	{
		Player.Stop = Settings->HomeStop;
	}
}

const FCityItem* UCityGameSubsystem::FindItem(FName Id)
{
	return GetDefault<UCityGameSettings>()->Items.FindByPredicate([Id](const FCityItem& Item) { return Item.Id == Id; });
}

const FCityStop* UCityGameSubsystem::FindStop(FName Id)
{
	return GetDefault<UCityGameSettings>()->Stops.FindByPredicate([Id](const FCityStop& Stop) { return Stop.Id == Id; });
}

ECityResult UCityGameSubsystem::Buy(FName ItemId, int32 Quantity)
{
	const FCityItem* Item = FindItem(ItemId);
	const ECityResult Result = Item ? Player.Buy(*Item, Quantity) : ECityResult::NotOwned;
	if (Result == ECityResult::Ok)
	{
		Save();
	}
	return Result;
}

ECityResult UCityGameSubsystem::Sell(FName ItemId, int32 Quantity)
{
	const FCityItem* Item = FindItem(ItemId);
	const ECityResult Result = Item ? Player.Sell(*Item, Quantity, GetDefault<UCityGameSettings>()->SellBackPercent) : ECityResult::NotOwned;
	if (Result == ECityResult::Ok)
	{
		Save();
	}
	return Result;
}

ECityResult UCityGameSubsystem::Travel(FName StopId)
{
	const FCityStop* Stop = FindStop(StopId);
	const ECityResult Result = Stop ? Player.Travel(*Stop) : ECityResult::AlreadyThere;
	if (Result == ECityResult::Ok)
	{
		// Saved at departure: quitting during the ride resumes at the destination the player paid for.
		Save();
	}
	return Result;
}

FText UCityGameSubsystem::Describe(ECityResult Result)
{
	switch (Result)
	{
	case ECityResult::Ok: return NSLOCTEXT("City", "Ok", "Done!");
	case ECityResult::BadQuantity: return NSLOCTEXT("City", "BadQuantity", "You can't carry that many.");
	case ECityResult::NotEnoughMoney: return NSLOCTEXT("City", "NoMoney", "Not enough money. You can sell things in the shops.");
	case ECityResult::NotOwned: return NSLOCTEXT("City", "NotOwned", "You don't have one to sell.");
	case ECityResult::NeedsTicket: return NSLOCTEXT("City", "NeedsTicket", "Buy a ticket at the Train Tickets shop first.");
	case ECityResult::AlreadyThere: return NSLOCTEXT("City", "AlreadyThere", "You are already here.");
	}
	return FText::GetEmpty();
}

void UCityGameSubsystem::Save()
{
	if (!bCanSave)
	{
		return;
	}
	UCitySave* File = NewObject<UCitySave>();
	File->Version = UCitySave::CurrentVersion;
	File->Player = Player;
	// Not inside UE_CLOG: shipping builds compile the log away, condition included.
	if (!UGameplayStatics::SaveGameToSlot(File, SaveSlot, 0))
	{
		UE_LOG(LogCityGame, Error, TEXT("The game could not be saved."));
	}
}
