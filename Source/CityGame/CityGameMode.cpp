#include "CityGameMode.h"

#include "CityCharacter.h"
#include "CityGameSubsystem.h"
#include "CityHUD.h"
#include "CityWorld.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

ACityGameMode::ACityGameMode()
{
	DefaultPawnClass = ACityCharacter::StaticClass();
	HUDClass = ACityHUD::StaticClass();
}

void ACityGameMode::RestartPlayer(AController* NewPlayer)
{
	const FName Stop = GetGameInstance()->GetSubsystem<UCityGameSubsystem>()->GetPlayer().Stop;
	if (!CityWorld)
	{
		CityWorld = GetWorld()->SpawnActor<ACityWorld>();
		CityWorld->Build(Stop);
	}
	RestartPlayerAtTransform(NewPlayer, CityWorld->GetArrivalPoint(Stop));
}
