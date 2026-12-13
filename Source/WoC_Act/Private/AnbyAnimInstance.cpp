// Fill out your copyright notice in the Description page of Project Settings.

#include "AnbyAnimInstance.h"

#include "AnbyGameplayStateComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void UAnbyAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	CacheOwnerReferences();
}

void UAnbyAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!OwnerCharacter.IsValid())
	{
		CacheOwnerReferences();
	}

	bIsPlayingMontage = IsAnyMontagePlaying();

	const ACharacter* Character = OwnerCharacter.Get();
	const UCharacterMovementComponent* Movement = MovementComponent.Get();
	if (!Character || !Movement)
	{
		return;
	}

	RawGroundSpeed = Character->GetVelocity().Size2D();
	const float SmoothTime = RawGroundSpeed >= SmoothedGroundSpeed ? AccelerationSmoothTime : DecelerationSmoothTime;
	SmoothedGroundSpeed = DeltaSeconds > 0.f
		? SmoothDampScalar(SmoothedGroundSpeed, RawGroundSpeed, GroundSpeedSmoothVelocity, SmoothTime, DeltaSeconds)
		: RawGroundSpeed;

	const float MaxSpeed = FMath::Max(Movement->GetMaxSpeed(), 1.f);
	NormalizedMoveSpeed = FMath::Clamp(SmoothedGroundSpeed / MaxSpeed, 0.f, 1.f);

	bHasMovementInput = Movement->GetCurrentAcceleration().SizeSquared2D() > KINDA_SMALL_NUMBER;
	bIsAccelerating = bHasMovementInput && (RawGroundSpeed + KINDA_SMALL_NUMBER >= SmoothedGroundSpeed);
	bIsDecelerating = !bHasMovementInput && RawGroundSpeed > MovingSpeedThreshold;
	bIsFalling = Movement->IsFalling();

	const UAnbyGameplayStateComponent* StateComp = GameplayStateComponent.Get();
	const bool bCanMove = !StateComp || StateComp->CanAcceptMovementInput();
	const float TargetInput = bCanMove && bHasMovementInput ? Movement->GetAnalogInputModifier() : 0.f;
	const float InputSmoothTime = TargetInput >= LocomotionInputAlpha ? AccelerationSmoothTime : DecelerationSmoothTime;
	// A root-motion blend must respond to input while the capsule is still at rest.
	if (bCanMove)
	{
		LocomotionInputAlpha = SmoothDampScalar(
			LocomotionInputAlpha, TargetInput, LocomotionInputSmoothVelocity, InputSmoothTime, DeltaSeconds);
	}
	else
	{
		LocomotionInputAlpha = 0.f;
		LocomotionInputSmoothVelocity = 0.f;
	}

	if (StateComp)
	{
		GameplayState = StateComp->GetCurrentState();
		bIsAttacking = GameplayState == EAnbyGameplayState::Attack;
		bIsMoving = GameplayState == EAnbyGameplayState::Move;
		bIsStoppingMove = StateComp->IsDeceleratingToStop();
		bTapStopRequested = StateComp->IsTapStopRequested();
	}
	else
	{
		GameplayState = (bHasMovementInput || SmoothedGroundSpeed > MovingSpeedThreshold)
			? EAnbyGameplayState::Move
			: EAnbyGameplayState::Idle;
		bIsAttacking = false;
		bIsMoving = GameplayState == EAnbyGameplayState::Move;
		bIsStoppingMove = bIsDecelerating;
		bTapStopRequested = false;
	}
}

void UAnbyAnimInstance::CacheOwnerReferences()
{
	ACharacter* Character = Cast<ACharacter>(TryGetPawnOwner());
	OwnerCharacter = Character;
	MovementComponent = Character ? Character->GetCharacterMovement() : nullptr;
	GameplayStateComponent = Character ? Character->FindComponentByClass<UAnbyGameplayStateComponent>() : nullptr;
}

float UAnbyAnimInstance::SmoothDampScalar(float Current, float Target, float& InOutVelocity, float SmoothTime, float DeltaTime)
{
	if (DeltaTime <= 0.f)
	{
		return Current;
	}
	if (SmoothTime <= KINDA_SMALL_NUMBER)
	{
		InOutVelocity = 0.f;
		return Target;
	}

	// Critically damped spring matching Unity's Animator.SetFloat / Mathf.SmoothDamp behavior.
	const float Omega = 2.f / SmoothTime;
	const float X = Omega * DeltaTime;
	const float Exp = 1.f / (1.f + X + 0.48f * X * X + 0.235f * X * X * X);
	const float Change = Current - Target;
	const float Temp = (InOutVelocity + Omega * Change) * DeltaTime;
	InOutVelocity = (InOutVelocity - Omega * Temp) * Exp;

	float Output = Target + (Change + Temp) * Exp;
	if ((Target - Current > 0.f) == (Output > Target))
	{
		Output = Target;
		InOutVelocity = 0.f;
	}
	return Output;
}
