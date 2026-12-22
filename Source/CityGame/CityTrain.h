#pragma once

#include "GameFramework/Actor.h"
#include "CityTrain.generated.h"

/** The high-speed train. It runs along the X axis, and its origin is the middle of the middle car at ground level. */
UCLASS()
class ACityTrain : public AActor
{
	GENERATED_BODY()

public:
	ACityTrain();

	void Build();
	void Depart(double ToX, float Seconds);

	FSimpleDelegate OnArrived;

	static const FVector DoorOffset;
	static const FVector SeatOffset;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	double FromX = 0;
	double ToX = 0;
	float Elapsed = 0.f;
	float Duration = 1.f;
};
