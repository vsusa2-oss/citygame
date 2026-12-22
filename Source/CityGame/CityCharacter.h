#pragma once

#include "GameFramework/Character.h"
#include "CityCharacter.generated.h"

class ACityHUD;
class ACityWorld;
class UCameraComponent;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

/** The human player: walk, run, jump, look, use shops, board the train. */
UCLASS()
class ACityCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACityCharacter();

	/** What the use button would do right now. Empty when nothing is in reach. */
	FText GetPrompt() const;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* InputComp) override;
	virtual void PawnClientRestart() override;

private:
	void Move(const FInputActionValue& Value);
	void LookMouse(const FInputActionValue& Value);
	void LookStick(const FInputActionValue& Value);
	void Look(const FVector2D& Degrees);
	void StartRunning();
	void StopRunning();
	void Use();
	void ToggleCamera();
	void OpenInventory();
	void ApplyCamera();
	void BoardTrain();
	void LeaveTrain();
	ACityWorld* GetCityWorld() const;
	ACityHUD* GetCityHUD() const;

	UPROPERTY(VisibleAnywhere, Category = "City") TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY(VisibleAnywhere, Category = "City") TObjectPtr<UCameraComponent> Camera;
	/** Stand-in shown until the Unreal mannequin is added to the project. */
	UPROPERTY(VisibleAnywhere, Category = "City") TObjectPtr<UStaticMeshComponent> StandInBody;
	UPROPERTY(VisibleAnywhere, Category = "City") TObjectPtr<UStaticMeshComponent> StandInHead;

	UPROPERTY() TObjectPtr<UInputMappingContext> Controls;

	bool bFirstPerson = false;
	bool bRiding = false;
};
