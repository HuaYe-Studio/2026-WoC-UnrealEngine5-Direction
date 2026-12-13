// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AnbyCharacter.generated.h"

class APlayerCameraManager;
class UAnbyGameplayStateComponent;
class UCameraComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

UCLASS()
class WOC_ACT_API AAnbyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AAnbyCharacter();

	UFUNCTION(BlueprintPure, Category = "State")
	UAnbyGameplayStateComponent* GetGameplayState() const { return GameplayState; }

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void SetInputMappingSubsystem(UEnhancedInputLocalPlayerSubsystem* Subsystem);
	void ApplyCameraPitchLimits(APlayerCameraManager* CameraManager);

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnbyGameplayStateComponent> GameplayState;

	/** Minimum camera pitch angle in degrees (negative tilts camera upward to look down). */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = "-89.9", ClampMax = "89.9"))
	float MinCameraPitch = -65.f;

	/** Maximum camera pitch angle in degrees (positive tilts camera downward to look up). */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = "-89.9", ClampMax = "89.9"))
	float MaxCameraPitch = 35.f;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> InputMappingSubsystem;
	TWeakObjectPtr<APlayerCameraManager> ActiveCameraManager;
	float PreviousViewPitchMin = -89.9f;
	float PreviousViewPitchMax = 89.9f;
};
