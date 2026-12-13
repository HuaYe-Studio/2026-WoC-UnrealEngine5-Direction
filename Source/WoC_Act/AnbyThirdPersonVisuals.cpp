#include "AnbyThirdPersonVisuals.h"

#include "AnbyGameplayStateComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "Rendering/SkeletalMeshRenderData.h"

UAnbyThirdPersonVisuals::UAnbyThirdPersonVisuals()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UAnbyThirdPersonVisuals::BeginPlay()
{
	Super::BeginPlay();

	Character = Cast<ACharacter>(GetOwner());
	if (!Character || !CharacterMesh)
	{
		SetComponentTickEnabled(false);
		return;
	}

	GameplayState = Character->FindComponentByClass<UAnbyGameplayStateComponent>();

	USkeletalMeshComponent* Mesh = Character->GetMesh();
	Mesh->SetSkeletalMeshAsset(CharacterMesh);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, -Character->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	Mesh->SetRelativeRotation(FRotator(0.f, MeshYaw, 0.f));

	const bool bHasAnimBlueprint = AnimBlueprintClass != nullptr
		|| (Mesh->GetAnimationMode() == EAnimationMode::AnimationBlueprint && Mesh->GetAnimClass() != nullptr);
	if (bHasAnimBlueprint)
	{
		Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		if (AnimBlueprintClass)
		{
			Mesh->SetAnimInstanceClass(AnimBlueprintClass);
		}
		// Animation Blueprint drives locomotion blending and Montage slots; avoid overwriting Mesh in TickComponent.
		SetComponentTickEnabled(false);
	}
	else if (IdleAnimation && WalkAnimation && RunAnimation)
	{
		CurrentAnimation = IdleAnimation;
		Mesh->PlayAnimation(IdleAnimation, true);
	}
	else
	{
		SetComponentTickEnabled(false);
	}

	if (!BladeMesh)
	{
		return;
	}

	// The source mesh contains two unskinned weapon pieces. Present the stowed blade
	// separately so it follows the torso independently of those pieces' animation.
	const FReferenceSkeleton& RefSkeleton = CharacterMesh->GetRefSkeleton();
	const int32 SpineIndex = RefSkeleton.GetRefBoneInfo().IndexOfByPredicate([](const FMeshBoneInfo& Bone)
	{
		FString BoneName = Bone.Name.ToString();
		BoneName.RemoveSpacesInline();
		BoneName.ReplaceInline(TEXT("_"), TEXT(""));
		BoneName.ReplaceInline(TEXT("-"), TEXT(""));
		return BoneName.Equals(TEXT("Bip001Spine2"), ESearchCase::IgnoreCase);
	});
	if (SpineIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("Anby: upper-spine bone is missing; blade is not mounted."));
		return;
	}

	const FTransform SpineRef = FAnimationRuntime::GetComponentSpaceTransformRefPose(RefSkeleton, SpineIndex);
	const FTransform GripInCharacter(BladeRotation, BladeGripOffset);
	const FTransform GripInMesh = GripInCharacter.GetRelativeTransform(Mesh->GetRelativeTransform());

	UStaticMeshComponent* Blade = NewObject<UStaticMeshComponent>(Character, TEXT("StowedBlade"));
	Character->AddInstanceComponent(Blade);
	Blade->SetStaticMesh(BladeMesh);
	Blade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Blade->SetupAttachment(Mesh, RefSkeleton.GetBoneName(SpineIndex));
	Blade->SetRelativeTransform(GripInMesh.GetRelativeTransform(SpineRef));
	Blade->RegisterComponent();

	const FSkeletalMeshRenderData* RenderData = CharacterMesh->GetResourceForRendering();
	const TArray<FSkeletalMaterial>& Materials = CharacterMesh->GetMaterials();
	const FName WeaponSlot(TEXT("MAT_Anbi_Weapon_Fire"));
	for (int32 LODIndex = 0; LODIndex < RenderData->LODRenderData.Num(); ++LODIndex)
	{
		const FSkeletalMeshLODRenderData& LOD = RenderData->LODRenderData[LODIndex];
		for (int32 SectionIndex = 0; SectionIndex < LOD.RenderSections.Num(); ++SectionIndex)
		{
			const int32 MaterialIndex = LOD.RenderSections[SectionIndex].MaterialIndex;
			const FSkeletalMaterial& Material = Materials[MaterialIndex];
			if (Material.MaterialSlotName == WeaponSlot)
			{
				Mesh->ShowMaterialSection(MaterialIndex, SectionIndex, false, LODIndex);
			}
		}
	}
}

void UAnbyThirdPersonVisuals::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (GameplayState.IsValid())
	{
		const EAnbyGameplayState State = GameplayState->GetCurrentState();
		if (State != EAnbyGameplayState::Idle && State != EAnbyGameplayState::Move)
		{
			// Preserve non-locomotion animations (e.g. Attack) when running in SingleNode fallback mode.
			return;
		}
	}

	const float Speed = Character->GetVelocity().Size2D();
	const float RunThreshold = CurrentAnimation == RunAnimation ? 275.f : 300.f;
	UAnimSequence* NextAnimation = IdleAnimation;
	if (Speed >= RunThreshold)
	{
		NextAnimation = RunAnimation;
	}
	else if (Speed > 10.f)
	{
		NextAnimation = WalkAnimation;
	}

	if (NextAnimation != CurrentAnimation)
	{
		CurrentAnimation = NextAnimation;
		Character->GetMesh()->PlayAnimation(NextAnimation, true);
	}
}
