#pragma once

#include "GameFramework/Actor.h"
#include "CityWorld.generated.h"

class ACityTrain;
class FCityBuilder;

/** Something the player can use by standing next to it. An empty Shop means the train door. */
struct FCityUsePoint
{
	FVector Location;
	FName Shop;
	FText Prompt;
};

/** Builds the sky, the stations, the track and the scenery when the game starts, and owns the train. */
UCLASS()
class ACityWorld : public AActor
{
	GENERATED_BODY()

public:
	ACityWorld();

	void Build(FName StartStop);

	/** The nearest thing in reach of the player, or null. */
	const FCityUsePoint* FindUsePoint(const FVector& Near, FName AtStop) const;
	FTransform GetArrivalPoint(FName Stop) const;
	double GetStopX(FName Stop) const;
	ACityTrain* GetTrain() const { return Train; }

private:
	void BuildTrack(FCityBuilder& B, double EndX);
	void BuildPlatform(FCityBuilder& B, double X, double HalfLength, double Depth);
	void BuildCentral(FCityBuilder& B, double X);
	void BuildCoast(FCityBuilder& B, double X);
	void BuildCountryside(FCityBuilder& B, double EndX);

	UPROPERTY() TObjectPtr<ACityTrain> Train;
	TArray<FCityUsePoint> UsePoints;
};
