#include "CityWorld.h"

#include "CityBuilder.h"
#include "CityGameSettings.h"
#include "CityTrain.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"

namespace
{
	constexpr double StopSpacing = 250000; // 2.5 km
	constexpr double PlatformTop = 100;
	constexpr double PlatformEdge = 170;
	constexpr double UseDistance = 260;
	const FColor SignYellow(255, 200, 40);

	void Tree(FCityBuilder& B, const FVector& At, double Size)
	{
		if (B.Prop("Tree", At, At.X, Size))
		{
			return;
		}
		B.Cylinder(At + FVector(0, 0, 200) * Size, 18 * Size, 400 * Size, ESurface::Bark);
		B.Ellipsoid(At + FVector(0, 0, 520) * Size, FVector(190, 190, 170) * Size, ESurface::Leaf);
		B.Ellipsoid(At + FVector(90, 60, 430) * Size, FVector(140, 140, 110) * Size, ESurface::Leaf);
		B.Ellipsoid(At + FVector(-100, -40, 450) * Size, FVector(130, 130, 120) * Size, ESurface::Leaf);
	}

	void Palm(FCityBuilder& B, const FVector& At, double Yaw)
	{
		if (B.Prop("Palm", At, Yaw))
		{
			return;
		}
		const FVector Top = At + FVector(60, 0, 750).RotateAngleAxis(Yaw, FVector::UpVector);
		B.Beam(At, Top, 26, ESurface::Bark);
		for (int32 Leaf = 0; Leaf < 9; ++Leaf)
		{
			const FVector Out = FVector(1, 0, 0).RotateAngleAxis(Yaw + Leaf * 40, FVector::UpVector);
			const FVector Middle = Top + Out * 150 + FVector(0, 0, 45);
			B.Beam(Top, Middle, 4, ESurface::Leaf, 45);
			B.Beam(Middle, Top + Out * 310 - FVector(0, 0, 70), 4, ESurface::Leaf, 30);
		}
	}

	void Bench(FCityBuilder& B, const FVector& At)
	{
		if (B.Prop("Bench", At))
		{
			return;
		}
		B.Box(At + FVector(-90, -22, 42), At + FVector(90, 22, 48), ESurface::Wood);
		B.Box(At + FVector(-90, 20, 60), At + FVector(90, 26, 95), ESurface::Wood);
		for (const double X : { -75.0, 75.0 })
		{
			B.Box(At + FVector(X - 4, -20, 0), At + FVector(X + 4, 26, 42), ESurface::DarkSteel);
			B.Box(At + FVector(X - 4, 18, 42), At + FVector(X + 4, 22, 90), ESurface::DarkSteel);
		}
	}
}

ACityWorld::ACityWorld()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);

	auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-28, 62, 0));
	Sun->SetIntensity(9.f);
	Sun->SetLightColor(FLinearColor(1.f, 0.9f, 0.76f));
	Sun->SetAtmosphereSunLight(true);

	CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"))->SetupAttachment(RootComponent);
	CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"))->SetupAttachment(RootComponent);

	auto* Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	Sky->SetupAttachment(RootComponent);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->bRealTimeCapture = true;

	auto* Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(RootComponent);
	Fog->SetFogDensity(0.004f);
	Fog->SetVolumetricFog(true);

	auto* Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Grade"));
	Grade->SetupAttachment(RootComponent);
	Grade->bUnbound = true;
	Grade->Settings.bOverride_AutoExposureMinBrightness = true;
	Grade->Settings.AutoExposureMinBrightness = 0.5f;
	Grade->Settings.bOverride_AutoExposureMaxBrightness = true;
	Grade->Settings.AutoExposureMaxBrightness = 6.f;
	Grade->Settings.bOverride_MotionBlurAmount = true;
	Grade->Settings.MotionBlurAmount = 0.2f;
}

double ACityWorld::GetStopX(FName Stop) const
{
	const int32 Index = GetDefault<UCityGameSettings>()->Stops.IndexOfByPredicate([Stop](const FCityStop& S) { return S.Id == Stop; });
	return FMath::Max(Index, 0) * StopSpacing;
}

FTransform ACityWorld::GetArrivalPoint(FName Stop) const
{
	return FTransform(FRotator(0, 90, 0), FVector(GetStopX(Stop), 700, PlatformTop + 100));
}

const FCityUsePoint* ACityWorld::FindUsePoint(const FVector& Near, FName AtStop) const
{
	const FCityUsePoint* Best = nullptr;
	double BestDistance = UseDistance;
	for (const FCityUsePoint& Point : UsePoints)
	{
		// The train only has one door point per stop, and it is only there when the train is.
		if (Point.Shop.IsNone() && !FMath::IsNearlyEqual(GetStopX(AtStop), Point.Location.X, 1000.0))
		{
			continue;
		}
		const double Distance = FVector::Dist2D(Near, Point.Location);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = &Point;
		}
	}
	return Best;
}

void ACityWorld::Build(FName StartStop)
{
	const TArray<FCityStop>& Stops = GetDefault<UCityGameSettings>()->Stops;
	const double EndX = FMath::Max(Stops.Num() - 1, 0) * StopSpacing;

	FCityBuilder B(*this, EComponentMobility::Static);
	B.Box({ -100000, -200000, -200 }, { EndX + 100000, 200000, 0 }, ESurface::Grass);
	BuildTrack(B, EndX);
	BuildCountryside(B, EndX);

	for (int32 Index = 0; Index < Stops.Num(); ++Index)
	{
		const double X = Index * StopSpacing;
		// shortcut: only two kinds of stop exist, add a scenery setting per stop when the desert arrives
		if (Stops[Index].Id == GetDefault<UCityGameSettings>()->HomeStop)
		{
			BuildCentral(B, X);
		}
		else
		{
			BuildCoast(B, X);
		}
		B.Box({ X - 700, 1295, 520 }, { X + 700, 1305, 640 }, ESurface::Navy);
		B.Sign({ X, 1290, 580 }, -90, Stops[Index].Name, 70, SignYellow);
		UsePoints.Add({ FVector(X, 0, 0) + ACityTrain::DoorOffset, NAME_None, NSLOCTEXT("City", "Board", "Board the train") });
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Train = GetWorld()->SpawnActor<ACityTrain>(FVector(GetStopX(StartStop), 0, 0), FRotator::ZeroRotator, Params);
	Train->Build();
}

void ACityWorld::BuildTrack(FCityBuilder& B, double EndX)
{
	const double X0 = -20000;
	const double X1 = EndX + 20000;
	B.Box({ X0, -230, 0 }, { X1, 160, 6 }, ESurface::Gravel);
	for (double X = X0; X < X1; X += 70)
	{
		B.Box({ X, -130, 4 }, { X + 26, 130, 10 }, ESurface::Concrete);
	}
	for (const double Y : { -72.0, 72.0 })
	{
		B.Box({ X0, Y - 4, 10 }, { X1, Y + 4, 22 }, ESurface::Steel);
	}
	for (double X = X0; X < X1; X += 5000)
	{
		B.Box({ X - 10, -300, 0 }, { X + 10, -280, 750 }, ESurface::DarkSteel);
		B.Box({ X - 6, -290, 640 }, { X + 6, 40, 652 }, ESurface::DarkSteel);
	}
	B.Box({ X0, -1, 600 }, { X1, 1, 602 }, ESurface::DarkSteel);
}

void ACityWorld::BuildPlatform(FCityBuilder& B, double X, double HalfLength, double Depth)
{
	B.Box({ X - HalfLength, PlatformEdge, 0 }, { X + HalfLength, Depth, PlatformTop }, ESurface::Marble);
	B.Box({ X - HalfLength, PlatformEdge + 60, PlatformTop }, { X + HalfLength, PlatformEdge + 75, PlatformTop + 0.5 }, ESurface::Yellow);
	for (int32 Step = 1; Step <= 4; ++Step)
	{
		const double Out = HalfLength + (5 - Step) * 35;
		for (const double Way : { -1.0, 1.0 })
		{
			const double A = X + Way * HalfLength;
			const double C = X + Way * Out;
			B.Box({ FMath::Min(A, C), 600, 0 }, { FMath::Max(A, C), 1300, Step * 20.0 }, ESurface::Concrete);
		}
	}
	for (double Bx = X - HalfLength + 600; Bx <= X + HalfLength - 600; Bx += 1200)
	{
		Bench(B, { Bx, 1000, PlatformTop });
	}
}

void ACityWorld::BuildCentral(FCityBuilder& B, double X)
{
	constexpr double Half = 6500;
	constexpr double Back = 5000;
	BuildPlatform(B, X, Half, Back);
	B.Box({ X - Half, Back, 0 }, { X + Half, Back + 60, 900 }, ESurface::Brick);

	// Arched steel and glass roof.
	constexpr int32 Segments = 14;
	TArray<FVector> Arc;
	for (int32 I = 0; I <= Segments; ++I)
	{
		const double Angle = UE_DOUBLE_PI * I / Segments;
		Arc.Add({ 0, 2600 - 2380 * FMath::Cos(Angle), 700 + 1150 * FMath::Sin(Angle) });
	}
	for (double Rib = -Half; Rib <= Half; Rib += 1300)
	{
		const FVector At(X + Rib, 0, 0);
		for (int32 I = 0; I < Segments; ++I)
		{
			B.Beam(At + Arc[I], At + Arc[I + 1], 30, ESurface::DarkSteel);
		}
		for (const double Y : { Arc[0].Y, Arc[Segments].Y })
		{
			B.Cylinder({ X + Rib, Y, 400 }, 22, 600, ESurface::DarkSteel);
			B.Cylinder({ X + Rib, Y, 120 }, 38, 40, ESurface::Concrete);
		}
		B.Cylinder({ X + Rib, 2600, 1450 }, 3, 800, ESurface::DarkSteel);
		B.Ellipsoid({ X + Rib, 2600, 1040 }, { 45, 45, 30 }, ESurface::WarmLight);
		B.Lamp({ X + Rib, 2600, 980 }, 6000, 2600);
	}
	for (int32 I = 0; I <= Segments; ++I)
	{
		B.Box(FVector(X - Half, Arc[I].Y - 8, Arc[I].Z - 8), FVector(X + Half, Arc[I].Y + 8, Arc[I].Z + 8), ESurface::DarkSteel);
	}
	for (int32 I = 0; I < Segments; ++I)
	{
		B.Beam(FVector(X, 0, 0) + Arc[I], FVector(X, 0, 0) + Arc[I + 1], 3, ESurface::Glass, Half * 2);
	}

	// Station clock.
	B.Cylinder({ X, Back - 20, 1300 }, 170, 30, ESurface::DarkSteel, FRotator(0, 0, 90));
	B.Cylinder({ X, Back - 30, 1300 }, 155, 30, ESurface::White, FRotator(0, 0, 90));
	B.Beam({ X, Back - 50, 1300 }, { X - 75, Back - 50, 1345 }, 12, ESurface::DarkSteel);
	B.Beam({ X, Back - 50, 1300 }, { X + 100, Back - 50, 1370 }, 8, ESurface::DarkSteel);
	B.Box({ X - 25, Back - 20, 900 }, { X + 25, Back + 30, 1150 }, ESurface::DarkSteel);

	// Shops along the back wall.
	const TArray<FCityShop>& Shops = GetDefault<UCityGameSettings>()->Shops;
	constexpr double Spacing = 2300;
	const ESurface Goods[] = { ESurface::Orange, ESurface::Navy, ESurface::Red, ESurface::Yellow, ESurface::Leaf, ESurface::White };
	for (int32 Index = 0; Index < Shops.Num(); ++Index)
	{
		const double Sx = X + (Index - (Shops.Num() - 1) / 2.0) * Spacing;
		B.Box({ Sx - 900, 4000, PlatformTop }, { Sx - 870, Back, 560 }, ESurface::White);
		B.Box({ Sx + 870, 4000, PlatformTop }, { Sx + 900, Back, 560 }, ESurface::White);
		B.Box({ Sx - 900, 3950, 560 }, { Sx + 900, Back, 590 }, ESurface::DarkSteel);
		B.Box({ Sx - 900, 3935, 440 }, { Sx + 900, 3965, 590 }, ESurface::Navy);
		B.Sign({ Sx, 3930, 515 }, -90, Shops[Index].Name, 85, SignYellow);
		B.Box({ Sx - 650, 4250, PlatformTop }, { Sx + 650, 4320, 200 }, ESurface::Wood);
		B.Box({ Sx - 670, 4235, 200 }, { Sx + 670, 4335, 207 }, ESurface::Marble);
		for (int32 Shelf = 0; Shelf < 3; ++Shelf)
		{
			const double Z = 180 + Shelf * 90;
			B.Box({ Sx - 800, 4850, Z }, { Sx + 800, Back, Z + 6 }, ESurface::Wood);
			for (int32 I = 0; I < 14; ++I)
			{
				const double Gx = Sx - 760 + I * 112;
				const double Size = 40 + (I * 7 + Shelf * 13 + Index * 5) % 30;
				B.Box({ Gx, 4880, Z + 6 }, { Gx + Size, 4940, Z + 6 + Size }, Goods[(I + Shelf + Index) % UE_ARRAY_COUNT(Goods)]);
			}
		}
		B.Box({ Sx - 600, 4400, 550 }, { Sx + 600, 4440, 558 }, ESurface::WarmLight);
		B.Lamp({ Sx, 4400, 500 }, 5000, 1300);
		UsePoints.Add({ FVector(Sx, 4100, 200), Shops[Index].Id, FText::Format(NSLOCTEXT("City", "Shop", "Shop at {0}"), Shops[Index].Name) });
	}

	for (double Px = -5200; Px <= 5200; Px += 2080)
	{
		B.Cylinder({ X + Px, 2600, 125 }, 90, 50, ESurface::Concrete);
		Tree(B, { X + Px, 2600, 140 }, 0.7);
	}

	// City skyline behind the station.
	FRandomStream Random(1);
	for (int32 I = 0; I < 90; ++I)
	{
		const double Bx = X + Random.FRandRange(-45000.f, 45000.f);
		const double By = Random.FRandRange(14000.f, 60000.f);
		const double W = Random.FRandRange(1400.f, 3200.f);
		const double D = Random.FRandRange(1400.f, 3200.f);
		const double H = Random.FRandRange(2500.f, 9000.f) * (FMath::Abs(Bx - X) < 18000 ? 2.0 : 1.0);
		B.Box({ Bx, By, 0 }, { Bx + W, By + D, H }, ESurface::CityGlass);
		const ESurface Frame = I % 3 == 0 ? ESurface::Concrete : ESurface::White;
		for (double Z = 0; Z < H; Z += 380)
		{
			B.Box({ Bx - 15, By - 15, Z }, { Bx + W + 15, By + D + 15, Z + 70 }, Frame);
		}
	}
}

void ACityWorld::BuildCoast(FCityBuilder& B, double X)
{
	constexpr double Shore = 14000;
	BuildPlatform(B, X, 4500, 1500);
	B.Box({ X - 60000, 1500, 0 }, { X + 60000, Shore, 10 }, ESurface::Sand);
	B.Box({ X - 100000, Shore, 0 }, { X + 100000, 200000, 20 }, ESurface::Water);

	// Keeps the player out of the sea until boats exist.
	UBoxComponent* Wall = NewObject<UBoxComponent>(this);
	Wall->SetBoxExtent(FVector(100000, 50, 1000));
	Wall->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Wall->SetupAttachment(RootComponent);
	Wall->SetRelativeLocation(FVector(X, Shore + 200, 1000));
	Wall->RegisterComponent();
	AddInstanceComponent(Wall);

	for (double Cx = -3600; Cx <= 3600; Cx += 1200)
	{
		B.Cylinder({ X + Cx, 1300, 290 }, 14, 380, ESurface::DarkSteel);
	}
	B.Box({ X - 4000, 450, 480 }, { X + 4000, 1450, 500 }, ESurface::White);

	FRandomStream Random(2);
	for (int32 I = 0; I < 120; ++I)
	{
		Palm(B, { X + Random.FRandRange(-30000.f, 30000.f), Random.FRandRange(2200.f, 9500.f), 10 }, Random.FRandRange(0.f, 360.f));
	}
	for (int32 I = 0; I < 24; ++I)
	{
		const FVector At(X - 9000 + I * 780, 11800 + (I % 3) * 350, 10);
		B.Cylinder(At + FVector(0, 0, 110), 3, 220, ESurface::White);
		B.Cone(At + FVector(0, 0, 235), 140, 50, I % 2 ? ESurface::Red : ESurface::Yellow);
		B.Box(At + FVector(40, -90, 25), At + FVector(105, 90, 33), ESurface::Wood);
	}
	const FVector Light(X + 16000, Shore - 1500, 0);
	for (int32 Band = 0; Band < 8; ++Band)
	{
		B.Cylinder(Light + FVector(0, 0, 150 + Band * 300), 320 - Band * 20, 300, Band % 2 ? ESurface::Red : ESurface::White);
	}
	B.Cylinder(Light + FVector(0, 0, 2500), 130, 200, ESurface::WarmLight);
	B.Cone(Light + FVector(0, 0, 2690), 190, 180, ESurface::Red);
}

void ACityWorld::BuildCountryside(FCityBuilder& B, double EndX)
{
	FRandomStream Random(3);
	for (int32 I = 0; I < 2500; ++I)
	{
		const double X = Random.FRandRange(-15000.f, EndX + 15000);
		const double Y = (Random.FRand() < 0.5f ? -1 : 1) * Random.FRandRange(900.f, 14000.f);
		const double Size = Random.FRandRange(0.8f, 1.9f);
		// Keep the stations, and the whole beach, clear on the platform side.
		const bool bNearStop = FMath::Fmod(X + 40000, StopSpacing) < 80000;
		if (Y < 0 || !bNearStop)
		{
			Tree(B, { X, Y, 0 }, Size);
		}
	}
	for (int32 I = 0; I < 40; ++I)
	{
		B.Ellipsoid({ Random.FRandRange(-60000.f, EndX + 60000), Random.FRandRange(-150000.f, -60000.f), -500 },
			{ Random.FRandRange(12000.f, 32000.f), Random.FRandRange(12000.f, 26000.f), Random.FRandRange(4000.f, 14000.f) }, ESurface::Grass);
	}
}
