// Fill out your copyright notice in the Description page of Project Settings.

#include "AnbyCharacter.h"

#include "AnbyGameplayStateComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"

AAnbyCharacter::AAnbyCharacter()
{
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->bAllowPhysicsRotationDuringAnimRootMotion = true;
	Movement->RotationRate = FRotator(0.f, 720.f, 0.f);
	Movement->MaxWalkSpeed = 560.f;
	// Match original ZZZ-style ~0.35s ramp-up and smooth deceleration tail without losing steering crispness.
	Movement->MaxAcceleration = 1400.f;
	Movement->GroundFriction = 8.0f;
	Movement->bUseSeparateBrakingFriction = true;
	Movement->BrakingFriction = 4.0f;
	Movement->BrakingDecelerationWalking = 900.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 380.f;
	CameraBoom->TargetOffset = FVector(0.f, 0.f, 45.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	GameplayState = CreateDefaultSubobject<UAnbyGameplayStateComponent>(TEXT("GameplayState"));
}

void AAnbyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!ensureMsgf(EnhancedInput, TEXT("AnbyCharacter requires an Enhanced Input component.")))
	{
		return;
	}

	if (MoveAction)
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAnbyCharacter::Move);
	}
	if (LookAction)
	{
		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAnbyCharacter::Look);
	}

	// Extension point: bind combat/attack UInputAction here and route into GameplayState->TryEnterAttackState().
}

void AAnbyCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	SetInputMappingSubsystem(PlayerController
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer())
		: nullptr);
	ApplyCameraPitchLimits(PlayerController && PlayerController->IsLocalController()
		? PlayerController->PlayerCameraManager.Get()
		: nullptr);
}

void AAnbyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetInputMappingSubsystem(nullptr);
	ApplyCameraPitchLimits(nullptr);
	Super::EndPlay(EndPlayReason);
}

void AAnbyCharacter::SetInputMappingSubsystem(UEnhancedInputLocalPlayerSubsystem* Subsystem)
{
	UEnhancedInputLocalPlayerSubsystem* PreviousSubsystem = InputMappingSubsystem.Get();
	if (PreviousSubsystem == Subsystem)
	{
		return;
	}

	InputMappingSubsystem = Subsystem;
	if (DefaultMappingContext)
	{
		if (PreviousSubsystem)
		{
			PreviousSubsystem->RemoveMappingContext(DefaultMappingContext);
		}
		if (Subsystem)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void AAnbyCharacter::ApplyCameraPitchLimits(APlayerCameraManager* CameraManager)
{
	APlayerCameraManager* PreviousCameraManager = ActiveCameraManager.Get();
	if (PreviousCameraManager == CameraManager)
	{
		return;
	}

	if (PreviousCameraManager)
	{
		PreviousCameraManager->ViewPitchMin = PreviousViewPitchMin;
		PreviousCameraManager->ViewPitchMax = PreviousViewPitchMax;
	}

	ActiveCameraManager = CameraManager;
	if (CameraManager)
	{
		PreviousViewPitchMin = CameraManager->ViewPitchMin;
		PreviousViewPitchMax = CameraManager->ViewPitchMax;

		CameraManager->ViewPitchMin = FMath::Min(MinCameraPitch, MaxCameraPitch);
		CameraManager->ViewPitchMax = FMath::Max(MinCameraPitch, MaxCameraPitch);
	}
}

void AAnbyCharacter::Move(const FInputActionValue& Value)
{
	if (!GetController() || (GameplayState && !GameplayState->CanAcceptMovementInput()))
	{
		return;
	}

	const FVector2D MoveInput = Value.Get<FVector2D>();
	const FRotator CameraYaw(0.f, GetControlRotation().Yaw, 0.f);
	const FRotationMatrix CameraBasis(CameraYaw);

	// Project the camera's forward and right directions onto the ground plane.
	AddMovementInput(CameraBasis.GetUnitAxis(EAxis::X), MoveInput.Y);
	AddMovementInput(CameraBasis.GetUnitAxis(EAxis::Y), MoveInput.X);
}

void AAnbyCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookInput = Value.Get<FVector2D>();
	AddControllerYawInput(LookInput.X);
	AddControllerPitchInput(LookInput.Y);
}
