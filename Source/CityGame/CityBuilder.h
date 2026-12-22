#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

class AActor;
class UInstancedStaticMeshComponent;
class UStaticMesh;

enum class ESurface : uint8
{
	Grass, Sand, Water, Gravel, Concrete, Marble, Brick, Wood, Steel, DarkSteel,
	White, Orange, Navy, Yellow, Red, Leaf, Bark, Fabric, CityGlass, Glass, WarmLight
};

/** Builds scenery from simple shapes, grouping equal ones so that thousands stay cheap to draw. */
class FCityBuilder
{
public:
	FCityBuilder(AActor& InOwner, EComponentMobility::Type InMobility) : Owner(InOwner), Mobility(InMobility) {}

	void Box(const FVector& Min, const FVector& Max, ESurface Surface);
	/** A square bar from A to B. Width is its size across; it defaults to Thickness. */
	void Beam(const FVector& A, const FVector& B, double Thickness, ESurface Surface, double Width = 0);
	void Cylinder(const FVector& Center, double Radius, double Length, ESurface Surface, const FRotator& Rotation = FRotator::ZeroRotator);
	void Ellipsoid(const FVector& Center, const FVector& Radii, ESurface Surface);
	void Cone(const FVector& Center, double Radius, double Height, ESurface Surface);
	void Sign(const FVector& Location, double Yaw, const FText& Text, double Size, FColor Color);
	void Lamp(const FVector& Location, double Lumens, double Range);

	/** Places the real model named in the settings. False when there is none, so the caller builds a placeholder. */
	bool Prop(FName Name, const FVector& Location, double Yaw = 0, double Scale = 1);

private:
	void Add(const TCHAR* Shape, ESurface Surface, const FTransform& Transform);
	UInstancedStaticMeshComponent* MakeGroup(UStaticMesh* Mesh);

	AActor& Owner;
	EComponentMobility::Type Mobility;
	TMap<FString, UInstancedStaticMeshComponent*> Groups;
};
