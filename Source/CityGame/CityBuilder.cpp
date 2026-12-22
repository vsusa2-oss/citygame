#include "CityBuilder.h"

#include "CityGameSettings.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	struct FSurfaceLook
	{
		FLinearColor Color;
		float Metallic;
		float Roughness;
		float Glow;
	};

	FSurfaceLook GetLook(ESurface Surface)
	{
		switch (Surface)
		{
		case ESurface::Grass: return { FLinearColor(0.06f, 0.13f, 0.03f), 0.f, 0.95f, 0.f };
		case ESurface::Sand: return { FLinearColor(0.60f, 0.45f, 0.27f), 0.f, 0.95f, 0.f };
		case ESurface::Water: return { FLinearColor(0.01f, 0.10f, 0.14f), 0.f, 0.06f, 0.f };
		case ESurface::Gravel: return { FLinearColor(0.12f, 0.11f, 0.10f), 0.f, 1.f, 0.f };
		case ESurface::Concrete: return { FLinearColor(0.35f, 0.34f, 0.32f), 0.f, 0.8f, 0.f };
		case ESurface::Marble: return { FLinearColor(0.55f, 0.53f, 0.50f), 0.f, 0.18f, 0.f };
		case ESurface::Brick: return { FLinearColor(0.28f, 0.10f, 0.06f), 0.f, 0.85f, 0.f };
		case ESurface::Wood: return { FLinearColor(0.23f, 0.11f, 0.05f), 0.f, 0.5f, 0.f };
		case ESurface::Steel: return { FLinearColor(0.60f, 0.61f, 0.63f), 1.f, 0.3f, 0.f };
		case ESurface::DarkSteel: return { FLinearColor(0.04f, 0.045f, 0.05f), 0.8f, 0.45f, 0.f };
		case ESurface::White: return { FLinearColor(0.80f, 0.81f, 0.83f), 0.1f, 0.2f, 0.f };
		case ESurface::Orange: return { FLinearColor(0.80f, 0.20f, 0.02f), 0.f, 0.3f, 0.f };
		case ESurface::Navy: return { FLinearColor(0.01f, 0.04f, 0.14f), 0.f, 0.35f, 0.f };
		case ESurface::Yellow: return { FLinearColor(0.85f, 0.55f, 0.02f), 0.f, 0.5f, 0.f };
		case ESurface::Red: return { FLinearColor(0.55f, 0.03f, 0.02f), 0.f, 0.4f, 0.f };
		case ESurface::Leaf: return { FLinearColor(0.04f, 0.12f, 0.02f), 0.f, 0.8f, 0.f };
		case ESurface::Bark: return { FLinearColor(0.10f, 0.06f, 0.03f), 0.f, 0.95f, 0.f };
		case ESurface::Fabric: return { FLinearColor(0.02f, 0.08f, 0.25f), 0.f, 0.9f, 0.f };
		case ESurface::CityGlass: return { FLinearColor(0.10f, 0.18f, 0.25f), 0.7f, 0.12f, 0.f };
		case ESurface::Glass: return { FLinearColor(0.65f, 0.80f, 0.85f), 0.f, 0.05f, 0.f };
		case ESurface::WarmLight: return { FLinearColor(1.f, 0.75f, 0.45f), 0.f, 0.5f, 8.f };
		}
		return { FLinearColor::White, 0.f, 0.5f, 0.f };
	}

	/** M_Surface and M_Glass are made by Content/Python/init_unreal.py the first time the editor opens. */
	UMaterialInterface* MakeMaterial(ESurface Surface, UObject* Outer)
	{
		const bool bGlass = Surface == ESurface::Glass;
		UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, bGlass ? TEXT("/Game/Materials/M_Glass.M_Glass") : TEXT("/Game/Materials/M_Surface.M_Surface"));
		if (!Parent)
		{
			if (bGlass)
			{
				return nullptr;
			}
			Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		}
		const FSurfaceLook Look = GetLook(Surface);
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Parent, Outer);
		Material->SetVectorParameterValue(TEXT("Color"), Look.Color);
		Material->SetScalarParameterValue(TEXT("Metallic"), Look.Metallic);
		Material->SetScalarParameterValue(TEXT("Roughness"), Look.Roughness);
		Material->SetScalarParameterValue(TEXT("Glow"), Look.Glow);
		return Material;
	}
}

UInstancedStaticMeshComponent* FCityBuilder::MakeGroup(UStaticMesh* Mesh)
{
	UInstancedStaticMeshComponent* Group = NewObject<UInstancedStaticMeshComponent>(&Owner);
	Group->SetMobility(Mobility);
	Group->SetStaticMesh(Mesh);
	Group->SetupAttachment(Owner.GetRootComponent());
	Group->RegisterComponent();
	Owner.AddInstanceComponent(Group);
	return Group;
}

void FCityBuilder::Add(const TCHAR* Shape, ESurface Surface, const FTransform& Transform)
{
	const FString Key = FString::Printf(TEXT("%s%d"), Shape, static_cast<int32>(Surface));
	UInstancedStaticMeshComponent** Found = Groups.Find(Key);
	if (!Found)
	{
		UInstancedStaticMeshComponent* Group = nullptr;
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape));
		UMaterialInterface* Material = MakeMaterial(Surface, &Owner);
		if (ensure(Mesh) && Material)
		{
			Group = MakeGroup(Mesh);
			Group->SetMaterial(0, Material);
		}
		Found = &Groups.Add(Key, Group);
	}
	if (*Found)
	{
		(*Found)->AddInstance(Transform);
	}
}

void FCityBuilder::Box(const FVector& Min, const FVector& Max, ESurface Surface)
{
	Add(TEXT("Cube"), Surface, FTransform(FQuat::Identity, (Min + Max) / 2, (Max - Min) / 100));
}

void FCityBuilder::Beam(const FVector& A, const FVector& B, double Thickness, ESurface Surface, double Width)
{
	const FQuat Rotation = FRotationMatrix::MakeFromX(B - A).ToQuat();
	Add(TEXT("Cube"), Surface, FTransform(Rotation, (A + B) / 2, FVector((B - A).Size(), Width > 0 ? Width : Thickness, Thickness) / 100));
}

void FCityBuilder::Cylinder(const FVector& Center, double Radius, double Length, ESurface Surface, const FRotator& Rotation)
{
	Add(TEXT("Cylinder"), Surface, FTransform(Rotation, Center, FVector(Radius * 2, Radius * 2, Length) / 100));
}

void FCityBuilder::Ellipsoid(const FVector& Center, const FVector& Radii, ESurface Surface)
{
	Add(TEXT("Sphere"), Surface, FTransform(FQuat::Identity, Center, Radii / 50));
}

void FCityBuilder::Cone(const FVector& Center, double Radius, double Height, ESurface Surface)
{
	Add(TEXT("Cone"), Surface, FTransform(FQuat::Identity, Center, FVector(Radius * 2, Radius * 2, Height) / 100));
}

void FCityBuilder::Sign(const FVector& Location, double Yaw, const FText& Text, double Size, FColor Color)
{
	UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(&Owner);
	Sign->SetMobility(Mobility);
	Sign->SetText(Text);
	Sign->SetWorldSize(Size);
	Sign->SetTextRenderColor(Color);
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetVerticalAlignment(EVRTA_TextCenter);
	Sign->SetupAttachment(Owner.GetRootComponent());
	Sign->SetRelativeLocationAndRotation(Location, FRotator(0, Yaw, 0));
	Sign->RegisterComponent();
	Owner.AddInstanceComponent(Sign);
}

void FCityBuilder::Lamp(const FVector& Location, double Lumens, double Range)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(&Owner);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensityUnits(ELightUnits::Lumens);
	Light->SetIntensity(Lumens);
	Light->SetAttenuationRadius(Range);
	Light->SetLightColor(FLinearColor(1.f, 0.78f, 0.55f));
	Light->SetCastShadows(false);
	Light->SetupAttachment(Owner.GetRootComponent());
	Light->SetRelativeLocation(Location);
	Light->RegisterComponent();
	Owner.AddInstanceComponent(Light);
}

bool FCityBuilder::Prop(FName Name, const FVector& Location, double Yaw, double Scale)
{
	const FString Key = TEXT("Prop") + Name.ToString();
	UInstancedStaticMeshComponent** Found = Groups.Find(Key);
	if (!Found)
	{
		const TSoftObjectPtr<UStaticMesh>* Setting = GetDefault<UCityGameSettings>()->PropMeshes.Find(Name);
		UStaticMesh* Mesh = Setting ? Setting->LoadSynchronous() : nullptr;
		Found = &Groups.Add(Key, Mesh ? MakeGroup(Mesh) : nullptr);
	}
	if (!*Found)
	{
		return false;
	}
	(*Found)->AddInstance(FTransform(FRotator(0, Yaw, 0), Location, FVector(Scale)));
	return true;
}
