// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AnbyGameplayStateComponent.generated.h"

class ACharacter;
class UCharacterMovementComponent;

/**
 * High-level gameplay states for Anby.
 * Idle/Move are evaluated automatically from locomotion; Attack is entered explicitly by combat logic.
 */
UENUM(BlueprintType)
enum class EAnbyGameplayState : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	Move UMETA(DisplayName = "Move"),
	Attack UMETA(DisplayName = "Attack")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAnbyGameplayStateChanged, EAnbyGameplayState, PreviousState, EAnbyGameplayState, NewState);

/**
 * Lightweight, extensible gameplay state machine component for AAnbyCharacter.
 * Manages locomotion states (Idle/Move), movement input gating, and attack state entry/exit hooks.
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class WOC_ACT_API UAnbyGameplayStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAnbyGameplayStateComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintPure, Category = "GameplayState")
	EAnbyGameplayState GetCurrentState() const { return CurrentState; }

	UFUNCTION(BlueprintPure, Category = "GameplayState")
	bool CanAcceptMovementInput() const;

	UFUNCTION(BlueprintPure, Category = "GameplayState|Locomotion")
	bool IsDirectionalInputHeld() const { return bHasDirectionalInput; }

	UFUNCTION(BlueprintPure, Category = "GameplayState|Locomotion")
	bool IsDeceleratingToStop() const { return bIsDeceleratingToStop; }

	UFUNCTION(BlueprintPure, Category = "GameplayState|Locomotion")
	bool IsTapStopRequested() const { return bTapStopRequested; }

	UFUNCTION(BlueprintPure, Category = "GameplayState|Attack")
	bool CanStartAttack() const;

	/** Attempts to transition into Attack state. Entry point for player attack input / combo starters. */
	UFUNCTION(BlueprintCallable, Category = "GameplayState|Attack")
	bool TryEnterAttackState();

	/** Exits Attack state and returns to Idle or Move depending on current locomotion input/speed. */
	UFUNCTION(BlueprintCallable, Category = "GameplayState|Attack")
	void ExitAttackState();

	/** Generic state transition request validated by CanTransitionTo(). */
	UFUNCTION(BlueprintCallable, Category = "GameplayState")
	bool TryChangeState(EAnbyGameplayState NewState);

	UPROPERTY(BlueprintAssignable, Category = "GameplayState")
	FOnAnbyGameplayStateChanged OnStateChanged;

protected:
	virtual void BeginPlay() override;

	/** Validates whether transitioning from FromState to ToState is allowed. */
	virtual bool CanTransitionTo(EAnbyGameplayState FromState, EAnbyGameplayState ToState) const;

	/** Called right after leaving a state. Override or extend for state-specific cleanup. */
	virtual void OnExitState(EAnbyGameplayState OldState);

	/** Called right after entering a state. Override or extend for state-specific setup. */
	virtual void OnEnterState(EAnbyGameplayState NewState);

private:
	void UpdateLocomotionInputTracking(float DeltaTime);
	void EvaluateLocomotionState();
	bool ShouldEnterMoveState() const;
	bool ShouldExitMoveState() const;
	void DrawDebugOverlay() const;

	/** Grace window after releasing movement input before committing to stop/idle (matches Unity bufferToIdleTime). */
	UPROPERTY(EditAnywhere, Category = "GameplayState|Locomotion", meta = (ClampMin = "0.0"))
	float StopToIdleBufferTime = 0.08f;

	/** Tap-vs-run hold threshold from rest (matches Unity 0.11s start buffer). */
	UPROPERTY(EditAnywhere, Category = "GameplayState|Locomotion", meta = (ClampMin = "0.0"))
	float StartTapBufferTime = 0.11f;

	/** Horizontal speed threshold to transition from Idle to Move when no input acceleration is present. */
	UPROPERTY(EditAnywhere, Category = "GameplayState|Locomotion", meta = (ClampMin = "0.0"))
	float MoveEnterSpeedThreshold = 10.f;

	/** Horizontal speed threshold below which Move returns to Idle once movement input stops. */
	UPROPERTY(EditAnywhere, Category = "GameplayState|Locomotion", meta = (ClampMin = "0.0"))
	float MoveExitSpeedThreshold = 10.f;

	/** Whether directional movement input is accepted while in Attack state. */
	UPROPERTY(EditAnywhere, Category = "GameplayState|Attack")
	bool bAllowMovementDuringAttack = false;

	/** Draw current state and ground speed on screen during PIE for quick verification. */
	UPROPERTY(EditAnywhere, Category = "GameplayState|Debug")
	bool bDrawDebugState = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "GameplayState", meta = (AllowPrivateAccess = "true"))
	EAnbyGameplayState CurrentState = EAnbyGameplayState::Idle;

	bool bHasDirectionalInput = false;
	bool bWasDirectionalInputHeld = false;
	bool bIsDeceleratingToStop = false;
	bool bTapStopRequested = false;
	float MoveInputHoldDuration = 0.f;
	float StopBufferElapsed = 0.f;

	TWeakObjectPtr<ACharacter> OwnerCharacter;
	TWeakObjectPtr<UCharacterMovementComponent> MovementComponent;
};
