#include "CityCharacter.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "CityGameMode.h"
#include "CityGameSettings.h"
#include "CityGameSubsystem.h"
#include "CityHUD.h"
#include "CityTrain.h"
#include "CityWorld.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float WalkSpeed = 260.f;
	constexpr float RunSpeed = 620.f;
	constexpr float MouseDegrees = 2.5f;
	constexpr float StickDegreesPerSecond = 150.f;
}

ACityCharacter::ACityCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->JumpZVelocity = 480.f;
	Movement->AirControl = 0.35f;
	Movement->RotationRate = FRotator(0, 540, 0);
	Movement->MaxAcceleration = 1600.f;
	Movement->BrakingDecelerationWalking = 1800.f;

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(RootComponent);
	Arm->SetRelativeLocation(FVector(0, 0, 66));
	Arm->bUsePawnControlRotation = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);

	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -92), FRotator(0, -90, 0));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	StandInBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandInBody"));
	StandInBody->SetupAttachment(RootComponent);
	StandInBody->SetStaticMesh(Cylinder.Object);
	StandInBody->SetRelativeLocation(FVector(0, 0, -20));
	StandInBody->SetRelativeScale3D(FVector(0.42, 0.42, 1.44));
	StandInBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StandInHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandInHead"));
	StandInHead->SetupAttachment(RootComponent);
	StandInHead->SetStaticMesh(Sphere.Object);
	StandInHead->SetRelativeLocation(FVector(0, 0, 70));
	StandInHead->SetRelativeScale3D(FVector(0.26));
	StandInHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACityCharacter::BeginPlay()
{
	Super::BeginPlay();
	const UCityGameSettings* Settings = GetDefault<UCityGameSettings>();
	if (USkeletalMesh* Body = Settings->PlayerMesh.LoadSynchronous())
	{
		GetMesh()->SetSkeletalMesh(Body);
		GetMesh()->SetAnimInstanceClass(Settings->PlayerAnimClass.LoadSynchronous());
		StandInBody->SetVisibility(false);
		StandInHead->SetVisibility(false);
	}
	ApplyCamera();
}

void ACityCharacter::SetupPlayerInputComponent(UInputComponent* InputComp)
{
	Super::SetupPlayerInputComponent(InputComp);
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComp);

	// Built in code so the project needs no input assets.
	Controls = NewObject<UInputMappingContext>(this);
	auto MakeAction = [this](EInputActionValueType Type, std::initializer_list<FKey> Keys)
	{
		UInputAction* Action = NewObject<UInputAction>(Controls);
		Action->ValueType = Type;
		for (const FKey& Key : Keys)
		{
			Controls->MapKey(Action, Key);
		}
		return Action;
	};
	auto MakeButton = [&](std::initializer_list<FKey> Keys) { return MakeAction(EInputActionValueType::Boolean, Keys); };

	const UInputAction* MoveAction = MakeAction(EInputActionValueType::Axis2D, {});
	auto MapMove = [&](FKey Key, bool bForward, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = Controls->MapKey(MoveAction, Key);
		if (bForward)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Controls));
		}
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Controls));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);
	MapMove(EKeys::Up, true, false);
	MapMove(EKeys::Down, true, true);
	MapMove(EKeys::Right, false, false);
	MapMove(EKeys::Left, false, true);
	Controls->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Controls));

	const UInputAction* LookMouseAction = MakeAction(EInputActionValueType::Axis2D, { EKeys::Mouse2D });
	const UInputAction* LookStickAction = MakeAction(EInputActionValueType::Axis2D, {});
	Controls->MapKey(LookStickAction, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Controls));

	const UInputAction* JumpAction = MakeButton({ EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom });
	const UInputAction* RunAction = MakeButton({ EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick });

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ACityCharacter::Move);
	Input->BindAction(LookMouseAction, ETriggerEvent::Triggered, this, &ACityCharacter::LookMouse);
	Input->BindAction(LookStickAction, ETriggerEvent::Triggered, this, &ACityCharacter::LookStick);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(RunAction, ETriggerEvent::Started, this, &ACityCharacter::StartRunning);
	Input->BindAction(RunAction, ETriggerEvent::Completed, this, &ACityCharacter::StopRunning);
	Input->BindAction(MakeButton({ EKeys::E, EKeys::Gamepad_FaceButton_Left }), ETriggerEvent::Started, this, &ACityCharacter::Use);
	Input->BindAction(MakeButton({ EKeys::C, EKeys::Gamepad_RightThumbstick }), ETriggerEvent::Started, this, &ACityCharacter::ToggleCamera);
	Input->BindAction(MakeButton({ EKeys::Tab, EKeys::Gamepad_Special_Left }), ETriggerEvent::Started, this, &ACityCharacter::OpenInventory);
}

void ACityCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	const APlayerController* Player = Cast<APlayerController>(GetController());
	const ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* Input = Local ? Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr)
	{
		Input->ClearAllMappings();
		Input->AddMappingContext(Controls, 0);
	}
}

void ACityCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetActorLocation().Z < -2000)
	{
		// Walked off the edge of the world.
		const FName Stop = GetGameInstance()->GetSubsystem<UCityGameSubsystem>()->GetPlayer().Stop;
		GetCharacterMovement()->StopMovementImmediately();
		TeleportTo(GetCityWorld()->GetArrivalPoint(Stop).GetLocation(), GetActorRotation());
	}
}

void ACityCharacter::Move(const FInputActionValue& Value)
{
	if (bRiding)
	{
		return;
	}
	const FVector2D Direction = Value.Get<FVector2D>();
	const FRotationMatrix Facing(FRotator(0, GetControlRotation().Yaw, 0));
	AddMovementInput(Facing.GetUnitAxis(EAxis::X), Direction.Y);
	AddMovementInput(Facing.GetUnitAxis(EAxis::Y), Direction.X);
}

void ACityCharacter::LookMouse(const FInputActionValue& Value)
{
	Look(Value.Get<FVector2D>() * MouseDegrees);
}

void ACityCharacter::LookStick(const FInputActionValue& Value)
{
	Look(Value.Get<FVector2D>() * StickDegreesPerSecond * GetWorld()->GetDeltaSeconds());
}

void ACityCharacter::Look(const FVector2D& Degrees)
{
	if (Controller)
	{
		FRotator Rotation = GetControlRotation();
		Rotation.Yaw += Degrees.X;
		Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) + Degrees.Y, -80.0, 80.0);
		Controller->SetControlRotation(Rotation);
	}
}

void ACityCharacter::StartRunning()
{
	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
}

void ACityCharacter::StopRunning()
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ACityCharacter::ToggleCamera()
{
	bFirstPerson = !bFirstPerson;
	ApplyCamera();
}

void ACityCharacter::ApplyCamera()
{
	// Riding is always first person: inside a train car the camera arm would hit the walls.
	const bool bFirst = bFirstPerson || bRiding;
	Arm->TargetArmLength = bFirst ? 0.f : 330.f;
	Arm->SocketOffset = bFirst ? FVector::ZeroVector : FVector(0, 45, 20);
	bUseControllerRotationYaw = bFirst;
	GetCharacterMovement()->bOrientRotationToMovement = !bFirst;
	GetMesh()->SetOwnerNoSee(bFirst);
	StandInBody->SetOwnerNoSee(bFirst);
	StandInHead->SetOwnerNoSee(bFirst);
}

ACityWorld* ACityCharacter::GetCityWorld() const
{
	return GetWorld()->GetAuthGameMode<ACityGameMode>()->GetCityWorld();
}

ACityHUD* ACityCharacter::GetCityHUD() const
{
	const APlayerController* Player = Cast<APlayerController>(GetController());
	return Player ? Player->GetHUD<ACityHUD>() : nullptr;
}

FText ACityCharacter::GetPrompt() const
{
	const FName Stop = GetGameInstance()->GetSubsystem<UCityGameSubsystem>()->GetPlayer().Stop;
	const FCityUsePoint* Point = bRiding ? nullptr : GetCityWorld()->FindUsePoint(GetActorLocation(), Stop);
	return Point ? Point->Prompt : FText::GetEmpty();
}

void ACityCharacter::Use()
{
	const FName Stop = GetGameInstance()->GetSubsystem<UCityGameSubsystem>()->GetPlayer().Stop;
	const FCityUsePoint* Point = bRiding ? nullptr : GetCityWorld()->FindUsePoint(GetActorLocation(), Stop);
	if (!Point)
	{
		return;
	}
	if (Point->Shop.IsNone())
	{
		BoardTrain();
	}
	else if (ACityHUD* Hud = GetCityHUD())
	{
		Hud->OpenPanel(Point->Shop);
	}
}

void ACityCharacter::OpenInventory()
{
	if (ACityHUD* Hud = GetCityHUD())
	{
		Hud->OpenPanel(NAME_None);
	}
}

void ACityCharacter::BoardTrain()
{
	UCityGameSubsystem* Game = GetGameInstance()->GetSubsystem<UCityGameSubsystem>();
	const TArray<FCityStop>& Stops = GetDefault<UCityGameSettings>()->Stops;
	const FName Here = Game->GetPlayer().Stop;
	const int32 Index = Stops.IndexOfByPredicate([Here](const FCityStop& Stop) { return Stop.Id == Here; });
	if (Index == INDEX_NONE)
	{
		return;
	}
	// shortcut: the train goes to the next stop in the list, add a destination picker when there are more than two
	const FCityStop& Next = Stops[(Index + 1) % Stops.Num()];
	const ECityResult Result = Game->Travel(Next.Id);
	if (ACityHUD* Hud = GetCityHUD())
	{
		Hud->ShowMessage(Result == ECityResult::Ok
			? FText::Format(NSLOCTEXT("City", "NextStop", "Next stop: {0}"), Next.Name)
			: UCityGameSubsystem::Describe(Result));
	}
	if (Result != ECityResult::Ok)
	{
		return;
	}

	bRiding = true;
	ApplyCamera();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	ACityTrain* Train = GetCityWorld()->GetTrain();
	AttachToActor(Train, FAttachmentTransformRules::KeepWorldTransform);
	SetActorRelativeLocation(ACityTrain::SeatOffset);
	const double DestinationX = GetCityWorld()->GetStopX(Next.Id);
	if (Controller)
	{
		Controller->SetControlRotation(FRotator(0, DestinationX > Train->GetActorLocation().X ? 50 : 130, 0));
	}
	Train->OnArrived.BindUObject(this, &ACityCharacter::LeaveTrain);
	Train->Depart(DestinationX, GetDefault<UCityGameSettings>()->TrainRideSeconds);
}

void ACityCharacter::LeaveTrain()
{
	const FName Stop = GetGameInstance()->GetSubsystem<UCityGameSubsystem>()->GetPlayer().Stop;
	const FTransform Arrival = GetCityWorld()->GetArrivalPoint(Stop);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorEnableCollision(true);
	SetActorLocationAndRotation(Arrival.GetLocation(), Arrival.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(Arrival.Rotator());
	}
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	bRiding = false;
	ApplyCamera();
	const FCityStop* Here = UCityGameSubsystem::FindStop(Stop);
	ACityHUD* Hud = GetCityHUD();
	if (Here && Hud)
	{
		Hud->ShowMessage(FText::Format(NSLOCTEXT("City", "Welcome", "Welcome to {0}"), Here->Name));
	}
}
