#pragma once

#include "GameFramework/GameModeBase.h"
#include "CityGameMode.generated.h"

class ACityWorld;

UCLASS()
class ACityGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACityGameMode();

	/** Builds the world on first use, then starts the player at the stop where they last saved. */
	virtual void RestartPlayer(AController* NewPlayer) override;

	ACityWorld* GetCityWorld() const { return CityWorld; }

private:
	UPROPERTY() TObjectPtr<ACityWorld> CityWorld;
};
