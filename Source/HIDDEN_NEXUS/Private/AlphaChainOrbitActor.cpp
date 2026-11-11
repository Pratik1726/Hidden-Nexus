#include "AlphaChainOrbitActor.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"

AAlphaChainOrbitActor::AAlphaChainOrbitActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	
	Root->SetUsingAbsoluteRotation(true);

	ChainMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ChainMesh"));
	ChainMesh->SetupAttachment(Root);
	ChainMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ChainMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
}

void AAlphaChainOrbitActor::StartOrbit(ACharacter* Target)
{
	if (!IsValid(Target))
	{
		Destroy();
		return;
	}

	AttachToActor(Target, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	SetActorRelativeLocation(FVector(0.f, 0.f, HeightOffset));

	GetWorldTimerManager().ClearTimer(PhaseTimer);

	if (SeparateAnim)
	{
		ChainMesh->PlayAnimation(SeparateAnim, false);
		GetWorldTimerManager().SetTimer(PhaseTimer, this, &AAlphaChainOrbitActor::PlayOrbitLoop,
			FMath::Max(0.05f, SeparateAnim->GetPlayLength()), false);
	}
	else
	{
		PlayOrbitLoop();
	}
}

void AAlphaChainOrbitActor::PlayOrbitLoop()
{
	if (OrbitAnim)
	{
		ChainMesh->PlayAnimation(OrbitAnim, true);
	}
}

void AAlphaChainOrbitActor::StartReturn()
{
	GetWorldTimerManager().ClearTimer(PhaseTimer);

	if (ReturnAnim)
	{
		ChainMesh->PlayAnimation(ReturnAnim, false);
		GetWorldTimerManager().SetTimer(PhaseTimer, this, &AAlphaChainOrbitActor::FinishReturn,
			FMath::Max(0.05f, ReturnAnim->GetPlayLength()), false);
	}
	else
	{
		FinishReturn();
	}
}

void AAlphaChainOrbitActor::FinishReturn()
{
	Destroy();
}
