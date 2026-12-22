#include "CityTrain.h"

#include "CityBuilder.h"

const FVector ACityTrain::DoorOffset(0, 300, 200);
const FVector ACityTrain::SeatOffset(-240, 45, 205);

ACityTrain::ACityTrain()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

void ACityTrain::Build()
{
	constexpr int32 Cars = 5;
	constexpr double Pitch = 2460;
	constexpr double Half = 1200;
	constexpr double DoorHalf = 75;
	FCityBuilder B(*this, EComponentMobility::Movable);

	for (int32 Car = 0; Car < Cars; ++Car)
	{
		const double X = (Car - Cars / 2) * Pitch;
		if (B.Prop("TrainCar", FVector(X, 0, 0)))
		{
			continue;
		}
		const double X0 = X - Half;
		const double X1 = X + Half;

		B.Box({ X0, -140, 85 }, { X1, 140, 105 }, ESurface::DarkSteel);
		for (const double Side : { -1.0, 1.0 })
		{
			const double In = Side * 135;
			const double Out = Side * 145;
			const double Trim = Side * 147;
			auto Panel = [&](double From, double To, double Z0, double Z1, double Outer, ESurface Surface)
			{
				B.Box({ From, FMath::Min(In, Outer), Z0 }, { To, FMath::Max(In, Outer), Z1 }, Surface);
			};
			// The door gap is on the platform side only.
			const double Gap = Side > 0 ? DoorHalf : 0;
			for (const auto& [From, To] : { TPair<double, double>(X0, X - Gap), TPair<double, double>(X + Gap, X1) })
			{
				Panel(From, To, 60, 200, Out, ESurface::White);
				Panel(From, To, 115, 130, Trim, ESurface::Orange);
				for (double Post = From; Post <= To - 20; Post += (To - 20 - From) / 4)
				{
					Panel(Post, Post + 20, 200, 290, Out, ESurface::DarkSteel);
				}
				Panel(From, To, 200, 290, Side * 137, ESurface::Glass);
			}
			Panel(X0, X1, 290, 345, Out, ESurface::White);
			for (double Seat = X0 + 560; Seat < X1 - 560; Seat += 120)
			{
				if (FMath::Abs(Seat - X) > 200)
				{
					B.Box({ Seat, Side > 0 ? 40.0 : -125.0, 135 }, { Seat + 50, Side > 0 ? 125.0 : -40.0, 150 }, ESurface::Fabric);
					B.Box({ Seat - 10, Side > 0 ? 40.0 : -125.0, 135 }, { Seat + 2, Side > 0 ? 125.0 : -40.0, 225 }, ESurface::Fabric);
				}
			}
			for (const double Wheel : { X0 + 200, X0 + 420, X1 - 420, X1 - 200 })
			{
				B.Cylinder({ Wheel, Side * 72, 67 }, 45, 14, ESurface::Steel, FRotator(0, 0, 90));
			}
		}
		B.Box({ X0, -140, 318 }, { X1, 140, 345 }, ESurface::White);
		B.Ellipsoid({ X, 0, 340 }, { Half + 60, 138, 45 }, ESurface::White);
		B.Box({ X0 + 100, -12, 312 }, { X1 - 100, 12, 318 }, ESurface::WarmLight);
		B.Lamp({ X, 0, 290 }, 1500, 1400);
	}

	const double End = (Cars / 2) * Pitch + Half;
	for (const double Way : { -1.0, 1.0 })
	{
		B.Ellipsoid({ Way * End, 0, 200 }, { 620, 143, 150 }, ESurface::White);
		B.Ellipsoid({ Way * (End + 190), 0, 262 }, { 330, 105, 85 }, ESurface::DarkSteel);
		B.Ellipsoid({ Way * (End + 150), 0, 125 }, { 440, 146, 30 }, ESurface::Orange);
		for (const double Side : { -1.0, 1.0 })
		{
			B.Ellipsoid({ Way * (End + 480), Side * 75, 170 }, { 45, 18, 10 }, ESurface::WarmLight);
		}
	}
}

void ACityTrain::Depart(double InToX, float Seconds)
{
	FromX = GetActorLocation().X;
	ToX = InToX;
	Elapsed = 0.f;
	Duration = FMath::Max(Seconds, 1.f);
	SetActorTickEnabled(true);
}

void ACityTrain::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
	FVector Location = GetActorLocation();
	Location.X = FMath::InterpEaseInOut(FromX, ToX, Alpha, 2.f);
	SetActorLocation(Location);
	if (Alpha >= 1)
	{
		SetActorTickEnabled(false);
		OnArrived.ExecuteIfBound();
	}
}
