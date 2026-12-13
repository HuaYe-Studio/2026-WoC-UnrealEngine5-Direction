// Fill out your copyright notice in the Description page of Project Settings.

#include "AnbyGameplayStateComponent.h"

#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UAnbyGameplayStateComponent::UAnbyGameplayStateComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UAnbyGameplayStateComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ACharacter>(GetOwner());
	MovementComponent = OwnerCharacter.IsValid() ? OwnerCharacter->GetCharacterMovement() : nullptr;
}

void UAnbyGameplayStateComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerCharacter.IsValid() || !MovementComponent.IsValid())
	{
		return;
	}

	UpdateLocomotionInputTracking(DeltaTime);

	if (CurrentState == EAnbyGameplayState::Idle || CurrentState == EAnbyGameplayState::Move)
	{
		EvaluateLocomotionState();
	}

	if (bDrawDebugState)
	{
		DrawDebugOverlay();
	}
}

bool UAnbyGameplayStateComponent::CanAcceptMovementInput() const
{
	if (CurrentState == EAnbyGameplayState::Attack)
	{
		return bAllowMovementDuringAttack;
	}

	return CurrentState == EAnbyGameplayState::Idle || CurrentState == EAnbyGameplayState::Move;
}

bool UAnbyGameplayStateComponent::CanStartAttack() const
{
	return CanTransitionTo(CurrentState, EAnbyGameplayState::Attack);
}

bool UAnbyGameplayStateComponent::TryEnterAttackState()
{
	return TryChangeState(EAnbyGameplayState::Attack);
}

void UAnbyGameplayStateComponent::ExitAttackState()
{
	if (CurrentState != EAnbyGameplayState::Attack)
	{
		return;
	}

	const EAnbyGameplayState TargetState = ShouldEnterMoveState() ? EAnbyGameplayState::Move : EAnbyGameplayState::Idle;
	TryChangeState(TargetState);
}

bool UAnbyGameplayStateComponent::TryChangeState(EAnbyGameplayState NewState)
{
	if (!CanTransitionTo(CurrentState, NewState))
	{
		return false;
	}

	const EAnbyGameplayState PreviousState = CurrentState;
	OnExitState(PreviousState);
	CurrentState = NewState;
	OnEnterState(CurrentState);
	OnStateChanged.Broadcast(PreviousState, CurrentState);
	return true;
}

bool UAnbyGameplayStateComponent::CanTransitionTo(EAnbyGameplayState FromState, EAnbyGameplayState ToState) const
{
	if (FromState == ToState)
	{
		return false;
	}

	switch (FromState)
	{
	case EAnbyGameplayState::Idle:
		return ToState == EAnbyGameplayState::Move || ToState == EAnbyGameplayState::Attack;

	case EAnbyGameplayState::Move:
		return ToState == EAnbyGameplayState::Idle || ToState == EAnbyGameplayState::Attack;

	case EAnbyGameplayState::Attack:
		return ToState == EAnbyGameplayState::Idle || ToState == EAnbyGameplayState::Move;

	default:
		return false;
	}
}

void UAnbyGameplayStateComponent::OnExitState(EAnbyGameplayState OldState)
{
	// Extension point for state exit cleanup (e.g., clearing combo buffers or attack hit windows).
}

void UAnbyGameplayStateComponent::OnEnterState(EAnbyGameplayState NewState)
{
	// Extension point for state entry hooks (e.g., triggering attack montage or stamina consumption).
	if (NewState != EAnbyGameplayState::Move)
	{
		bIsDeceleratingToStop = false;
		StopBufferElapsed = 0.f;
		if (NewState == EAnbyGameplayState::Attack)
		{
			bTapStopRequested = false;
		}
	}
}

void UAnbyGameplayStateComponent::UpdateLocomotionInputTracking(float DeltaTime)
{
	bHasDirectionalInput = MovementComponent->GetCurrentAcceleration().SizeSquared2D() > KINDA_SMALL_NUMBER;

	if (bHasDirectionalInput)
	{
		if (!bWasDirectionalInputHeld)
		{
			MoveInputHoldDuration = 0.f;
		}
		MoveInputHoldDuration += DeltaTime;
		StopBufferElapsed = 0.f;
		bTapStopRequested = false;
		bIsDeceleratingToStop = false;
	}
	else
	{
		if (bWasDirectionalInputHeld && MoveInputHoldDuration < StartTapBufferTime)
		{
			bTapStopRequested = true;
		}

		StopBufferElapsed += DeltaTime;
		const float GroundSpeed = OwnerCharacter->GetVelocity().Size2D();
		bIsDeceleratingToStop = (CurrentState == EAnbyGameplayState::Move)
			&& (StopBufferElapsed >= StopToIdleBufferTime)
			&& (GroundSpeed > MoveExitSpeedThreshold);

		if (GroundSpeed <= MoveExitSpeedThreshold && StopBufferElapsed >= StopToIdleBufferTime)
		{
			bTapStopRequested = false;
		}
	}

	bWasDirectionalInputHeld = bHasDirectionalInput;
}

void UAnbyGameplayStateComponent::EvaluateLocomotionState()
{
	if (CurrentState == EAnbyGameplayState::Idle && ShouldEnterMoveState())
	{
		TryChangeState(EAnbyGameplayState::Move);
	}
	else if (CurrentState == EAnbyGameplayState::Move && ShouldExitMoveState())
	{
		TryChangeState(EAnbyGameplayState::Idle);
	}
}

bool UAnbyGameplayStateComponent::ShouldEnterMoveState() const
{
	if (!OwnerCharacter.IsValid() || !MovementComponent.IsValid())
	{
		return false;
	}

	const float GroundSpeed = OwnerCharacter->GetVelocity().Size2D();
	return bHasDirectionalInput || GroundSpeed > MoveEnterSpeedThreshold;
}

bool UAnbyGameplayStateComponent::ShouldExitMoveState() const
{
	if (!OwnerCharacter.IsValid() || !MovementComponent.IsValid())
	{
		return true;
	}

	const float GroundSpeed = OwnerCharacter->GetVelocity().Size2D();
	return !bHasDirectionalInput
		&& (StopBufferElapsed >= StopToIdleBufferTime)
		&& (GroundSpeed <= MoveExitSpeedThreshold);
}

void UAnbyGameplayStateComponent::DrawDebugOverlay() const
{
	if (!GEngine || !OwnerCharacter.IsValid())
	{
		return;
	}

	const float GroundSpeed = OwnerCharacter->GetVelocity().Size2D();
	const FString StateName = StaticEnum<EAnbyGameplayState>()->GetNameStringByValue(static_cast<int64>(CurrentState));
	GEngine->AddOnScreenDebugMessage(
		101,
		0.f,
		FColor::Cyan,
		FString::Printf(
			TEXT("Anby State: %s | Speed: %.1f | Input: %s | Stopping: %s"),
			*StateName,
			GroundSpeed,
			bHasDirectionalInput ? TEXT("Yes") : TEXT("No"),
			bIsDeceleratingToStop ? TEXT("Yes") : TEXT("No")));
}
