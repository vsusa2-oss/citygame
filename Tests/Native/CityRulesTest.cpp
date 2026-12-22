#include "CityRules.h"

#include <cstdio>
#include <cstdlib>
#include <limits>

#define CHECK(Condition) \
	do { if (!(Condition)) { std::printf("FAILED line %d: %s\n", __LINE__, #Condition); std::exit(1); } } while (0)

int main()
{
	const FCityItem Steel{"Steel", "Steel beam", "Materials", 90};
	const FCityItem Ticket{"TicketCoastal", "Ticket", "Tickets", 150};
	const FCityStop Central{"Central", "Central", {}};
	const FCityStop Coastal{"Coastal", "Coastal", "TicketCoastal"};

	FCityLedger Player;
	Player.Money = 1000;
	Player.Stop = "Central";

	CHECK(Player.Buy(Steel, 3) == ECityResult::Ok);
	CHECK(Player.Money == 730 && Player.Count("Steel") == 3);

	// A refused purchase changes nothing.
	CHECK(Player.Buy(Steel, 9) == ECityResult::NotEnoughMoney);
	CHECK(Player.Buy(Steel, 0) == ECityResult::BadQuantity);
	CHECK(Player.Buy(Steel, -5) == ECityResult::BadQuantity);
	CHECK(Player.Money == 730 && Player.Count("Steel") == 3);

	// Exactly enough money is enough.
	CHECK(Player.Buy(Steel, 8) == ECityResult::Ok);
	CHECK(Player.Money == 10);

	const FCityItem Huge{"Huge", "Huge", "Materials", std::numeric_limits<int64>::max()};
	CHECK(Player.Buy(Huge, 999) == ECityResult::NotEnoughMoney);

	CHECK(Player.Sell(Steel, 12, 50) == ECityResult::NotOwned);
	CHECK(Player.Sell(Steel, 11, 50) == ECityResult::Ok);
	CHECK(Player.Money == 505 && Player.Items.Num() == 0);

	CHECK(Player.Travel(Coastal) == ECityResult::NeedsTicket);
	CHECK(Player.Stop == "Central");
	CHECK(Player.Buy(Ticket, 1) == ECityResult::Ok);
	CHECK(Player.Travel(Coastal) == ECityResult::Ok);
	CHECK(Player.Stop == "Coastal" && Player.Count("TicketCoastal") == 0);
	CHECK(Player.Travel(Coastal) == ECityResult::AlreadyThere);

	// The way home is free, so nobody can be stranded.
	Player.Money = 0;
	CHECK(Player.Travel(Central) == ECityResult::Ok);

	std::puts("All city rule checks passed");
}
