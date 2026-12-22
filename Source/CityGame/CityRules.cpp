#include "CityRules.h"

int32 FCityLedger::Count(FName Item) const
{
	const int32* Owned = Items.Find(Item);
	return Owned ? *Owned : 0;
}

bool FCityLedger::Remove(FName Item, int32 Quantity)
{
	const int32 Left = Count(Item) - Quantity;
	if (Left < 0)
	{
		return false;
	}
	if (Left == 0)
	{
		Items.Remove(Item);
	}
	else
	{
		Items.Add(Item, Left);
	}
	return true;
}

ECityResult FCityLedger::Buy(const FCityItem& Item, int32 Quantity)
{
	const int32 Owned = Count(Item.Id);
	if (Quantity < 1 || Quantity > MaxPerTrade || Owned > MaxOwned - Quantity || Item.Price < 0)
	{
		return ECityResult::BadQuantity;
	}
	// Dividing instead of multiplying keeps a huge price from overflowing.
	if (Item.Price > Money / Quantity)
	{
		return ECityResult::NotEnoughMoney;
	}
	Money -= Item.Price * Quantity;
	Items.Add(Item.Id, Owned + Quantity);
	return ECityResult::Ok;
}

ECityResult FCityLedger::Sell(const FCityItem& Item, int32 Quantity, int32 SellBackPercent)
{
	if (Quantity < 1 || Quantity > MaxPerTrade)
	{
		return ECityResult::BadQuantity;
	}
	if (!Remove(Item.Id, Quantity))
	{
		return ECityResult::NotOwned;
	}
	Money += Item.Price * Quantity * SellBackPercent / 100;
	return ECityResult::Ok;
}

ECityResult FCityLedger::Travel(const FCityStop& To)
{
	if (To.Id == Stop)
	{
		return ECityResult::AlreadyThere;
	}
	if (!To.Ticket.IsNone() && !Remove(To.Ticket, 1))
	{
		return ECityResult::NeedsTicket;
	}
	Stop = To.Id;
	return ECityResult::Ok;
}
