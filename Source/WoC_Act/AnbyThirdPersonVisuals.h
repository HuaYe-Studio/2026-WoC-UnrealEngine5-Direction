#pragma once

#include "Components/ActorComponent.h"
#include "AnbyThirdPersonVisuals.generated.h"

class ACharacter;
class UAnbyGameplayStateComponent;
class UAnimInstance;
class UAnimSequence;
class USkeletalMesh;
class UStaticMesh;

UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class WOC_ACT_API UAnbyThirdPersonVisuals : public UActorComponent
{
	GENERATED_BODY()

public:
	UAnbyThirdPersonVisuals();

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(EditAnywhere, Category="Character")
	TObjectPtr<USkeletalMesh> CharacterMesh;

	UPROPERTY(EditAnywhere, Category="Character")
	float MeshYaw = -90.f;

	/** Optional Animation Blueprint class (e.g. ABP_Anby). When set, disables SingleNode PlayAnimation fallback. */
	UPROPERTY(EditAnywhere, Category="Animation")
	TSubclassOf<UAnimInstance> AnimBlueprintClass;

	UPROPERTY(EditAnywhere, Category="Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;

	UPROPERTY(EditAnywhere, Category="Animation")
	TObjectPtr<UAnimSequence> WalkAnimation;

	UPROPERTY(EditAnywhere, Category="Animation")
	TObjectPtr<UAnimSequence> RunAnimation;

	UPROPERTY(EditAnywhere, Category="Weapon")
	TObjectPtr<UStaticMesh> BladeMesh;

	UPROPERTY(EditAnywhere, Category="Weapon")
	FVector BladeGripOffset = FVector(-20.f, 22.f, 45.f);

	UPROPERTY(EditAnywhere, Category="Weapon")
	FRotator BladeRotation = FRotator(0.f, 0.f, -24.f);

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Character;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> CurrentAnimation;

	TWeakObjectPtr<UAnbyGameplayStateComponent> GameplayState;
};
