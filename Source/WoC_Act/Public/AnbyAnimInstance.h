// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "AnbyGameplayStateComponent.h"
#include "AnbyAnimInstance.generated.h"

class ACharacter;
class UCharacterMovementComponent;

/**
 * Base AnimInstance for ABP_Anby.
 * Bridges C++ locomotion metrics and UAnbyGameplayStateComponent to Animation Blueprint blending.
 */
UCLASS()
class WOC_ACT_API UAnbyAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	/** Critically-damped smooth time (seconds) when accelerating toward target ground speed. */
	UPROPERTY(EditDefaultsOnly, Category = "Animation|Smoothing", meta = (ClampMin = "0.0"))
	float AccelerationSmoothTime = 0.06f;

	/** Critically-damped smooth time (seconds) when decelerating toward rest (aligned with Unity damp curve). */
	UPROPERTY(EditDefaultsOnly, Category = "Animation|Smoothing", meta = (ClampMin = "0.0"))
	float DecelerationSmoothTime = 0.12f;

	/** Speed fallback threshold used when no UAnbyGameplayStateComponent is present (e.g., AnimPreview). */
	UPROPERTY(EditDefaultsOnly, Category = "Animation|Smoothing", meta = (ClampMin = "0.0"))
	float MovingSpeedThreshold = 10.f;

	/** Instantaneous horizontal speed of the character in cm/s. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	float RawGroundSpeed = 0.f;

	/** Critically-damped horizontal speed in cm/s, intended to drive BlendSpace 1D Speed axis. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	float SmoothedGroundSpeed = 0.f;

	/** SmoothedGroundSpeed normalized by MaxWalkSpeed [0..1] for curve/blend evaluation. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	float NormalizedMoveSpeed = 0.f;

	/** Smoothed directional input [0..1] for blending root-motion locomotion from rest. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	float LocomotionInputAlpha = 0.f;

	/** True when directional movement input acceleration is active. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	bool bHasMovementInput = false;

	/** True when speed is ramping up under movement input. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	bool bIsAccelerating = false;

	/** True when directional input has stopped and the character is decelerating. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	bool bIsDecelerating = false;

	/** True when Move state has committed to stopping after the release buffer (ideal for Run_End transitions). */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	bool bIsStoppingMove = false;

	/** True briefly after a sub-0.11s tap input (ideal for Run_Start_End short step). */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	bool bTapStopRequested = false;

	/** True when the character is in Move state (or moving above threshold in preview). */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	bool bIsMoving = false;

	/** True when the character is airborne / falling. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Locomotion")
	bool bIsFalling = false;

	/** Current high-level gameplay state synced from UAnbyGameplayStateComponent. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|State")
	EAnbyGameplayState GameplayState = EAnbyGameplayState::Idle;

	/** Convenience flag for ABP transitions or blending checks during attack states. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|State")
	bool bIsAttacking = false;

	/** True while any AnimMontage (e.g., attack combo on DefaultSlot) is active. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation|State")
	bool bIsPlayingMontage = false;

private:
	void CacheOwnerReferences();
	static float SmoothDampScalar(float Current, float Target, float& InOutVelocity, float SmoothTime, float DeltaTime);

	float GroundSpeedSmoothVelocity = 0.f;
	float LocomotionInputSmoothVelocity = 0.f;

	TWeakObjectPtr<ACharacter> OwnerCharacter;
	TWeakObjectPtr<UCharacterMovementComponent> MovementComponent;
	TWeakObjectPtr<UAnbyGameplayStateComponent> GameplayStateComponent;
};
