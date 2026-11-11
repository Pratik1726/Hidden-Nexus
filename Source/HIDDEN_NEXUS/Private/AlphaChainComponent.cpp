	#include "AlphaChainComponent.h"
#include "AlphaChainProjectile.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"


UAlphaChainComponent::UAlphaChainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; 
	SetIsReplicatedByDefault(true);
}

void UAlphaChainComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UAlphaChainComponent, State);
	DOREPLIFETIME(UAlphaChainComponent, GrabbedTarget);
}

bool UAlphaChainComponent::CanFire() const
{
	const UWorld* World = GetWorld();
	if (!World || State != EAlphaChainState::Idle) return false;
	return (World->GetTimeSeconds() - LastChainEndTime) >= CooldownSeconds;
}

	
void UAlphaChainComponent::FireChain()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->IsLocallyControlled() || !CanFire()) return;

	APlayerController* PC = Pawn->GetController<APlayerController>();
	if (!PC) return;

	FVector CamLoc; FRotator CamRot;
	PC->GetPlayerViewPoint(CamLoc, CamRot);
	const FVector TraceEnd = CamLoc + CamRot.Vector() * AimTraceDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(AlphaAim), false, Pawn);
	FHitResult AimHit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(AimHit, CamLoc, TraceEnd, ECC_Visibility, Params);
	const FVector AimPoint = bHit ? AimHit.ImpactPoint : TraceEnd;


	FVector SpawnLoc = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * SpawnForwardOffset;
	if (const ACharacter* Char = Cast<ACharacter>(Pawn))
	{
		if (SpawnSocketName != NAME_None && Char->GetMesh() && Char->GetMesh()->DoesSocketExist(SpawnSocketName))
		{
			SpawnLoc = Char->GetMesh()->GetSocketLocation(SpawnSocketName);
		}
	}

	
	const FVector Dir = (AimPoint - SpawnLoc).GetSafeNormal();
	ServerFireChain(SpawnLoc, Dir);
}

void UAlphaChainComponent::FireChainTowards(FVector AimPoint)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->IsLocallyControlled() || !CanFire()) return;

	FVector SpawnLoc = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * SpawnForwardOffset;
	if (const ACharacter* Char = Cast<ACharacter>(Pawn))
	{
		if (SpawnSocketName != NAME_None && Char->GetMesh() && Char->GetMesh()->DoesSocketExist(SpawnSocketName))
		{
			SpawnLoc = Char->GetMesh()->GetSocketLocation(SpawnSocketName);
		}
	}

	const FVector Dir = (AimPoint - SpawnLoc).GetSafeNormal();
	ServerFireChain(SpawnLoc, Dir);
}

bool UAlphaChainComponent::ServerFireChain_Validate(FVector_NetQuantize SpawnLocation, FVector_NetQuantizeNormal Direction)
{
	return !SpawnLocation.ContainsNaN() && !Direction.ContainsNaN();
}

void UAlphaChainComponent::ServerFireChain_Implementation(FVector_NetQuantize SpawnLocation, FVector_NetQuantizeNormal Direction)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !ProjectileClass || !CanFire()) return;

	
	FVector SpawnLoc = SpawnLocation;
	if (FVector::DistSquared(SpawnLoc, Pawn->GetActorLocation()) > FMath::Square(300.f))
	{
		SpawnLoc = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * SpawnForwardOffset;
	}

	const FVector Dir = FVector(Direction).GetSafeNormal();
	if (Dir.IsNearlyZero()) return;

	SetState(EAlphaChainState::Firing);

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = Pawn;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AAlphaChainProjectile* Proj = GetWorld()->SpawnActor<AAlphaChainProjectile>(
		ProjectileClass, SpawnLoc, Dir.Rotation(), SpawnParams);

	if (Proj)
	{
		Proj->InitChain(Dir);
	}
	else
	{
		SetState(EAlphaChainState::Idle);
	}
}

	//Diff action

void UAlphaChainComponent::HandleChainMissed()
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) return;
	if (State != EAlphaChainState::Firing) return;
	EndChain();
}

void UAlphaChainComponent::HandleChainHit(ACharacter* Enemy)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) return;
	if (State != EAlphaChainState::Firing || !IsValid(Enemy) || Enemy == GetOwner())
	{
		EndChain();
		return;
	}

	GrabbedTarget = Enemy;

	// Lock 
	if (UCharacterMovementComponent* Move = Enemy->GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	
	// Grab damage.

	if (GrabDamage > 0.0f && IsValid(Enemy) && IsValid(GetOwner()))
	{
		AActor* AttackingActor = GetOwner();

		APawn* AttackingPawn = Cast<APawn>(AttackingActor);

		AController* InstigatorController = nullptr;

		if (AttackingPawn)
		{
			InstigatorController = AttackingPawn->GetController();
		}

		FVector ShotDirection =
			(Enemy->GetActorLocation() - AttackingActor->GetActorLocation()).GetSafeNormal();

		FHitResult DamageHitResult;

		DamageHitResult.Location = Enemy->GetActorLocation();
		DamageHitResult.ImpactPoint = Enemy->GetActorLocation();
		DamageHitResult.ImpactNormal = -ShotDirection;

		UGameplayStatics::ApplyPointDamage(
			Enemy,
			GrabDamage,
			ShotDirection,
			DamageHitResult,
			InstigatorController,
			AttackingActor,
			nullptr
		);
	}

	SetState(EAlphaChainState::Grabbed);

	// Auto-release
	GetWorld()->GetTimerManager().SetTimer(LockTimerHandle, this, &UAlphaChainComponent::ReleaseTarget, LockDuration, false);

	if (bAutoPullOnHit)
	{
		StartPull();
	}
}

void UAlphaChainComponent::RequestPull()
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner)) return;
	if (Owner->HasAuthority())
		StartPull();
	else
		ServerRequestPull();
}

void UAlphaChainComponent::ServerRequestPull_Implementation()
{
	StartPull();
}

void UAlphaChainComponent::StartPull()
{
	if (!GetOwner()->HasAuthority()) return;
	if (State != EAlphaChainState::Grabbed || !IsValid(GrabbedTarget)) return;

	SetState(EAlphaChainState::Pulling);
	SetComponentTickEnabled(true);
}

void UAlphaChainComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AActor* Owner = GetOwner();

	if (!IsValid(Owner) || !Owner->HasAuthority() ||
		State != EAlphaChainState::Pulling)
	{
		return;
	}

	if (!IsValid(GrabbedTarget))
	{
		EndChain();
		return;
	}

	const FVector TargetLoc = GrabbedTarget->GetActorLocation();
	const FVector ToPlayer = GetOwner()->GetActorLocation() - TargetLoc;
	const float Dist = ToPlayer.Size();

	if (Dist <= GrabRange)
	{
		// Arrived
		SetComponentTickEnabled(false);
		SetState(EAlphaChainState::Holding);
		return;
	}

	const float Step = FMath::Min(PullSpeed * DeltaTime, Dist - GrabRange);
	GrabbedTarget->SetActorLocation(TargetLoc + ToPlayer.GetSafeNormal() * Step, true);
}

void UAlphaChainComponent::ReleaseTarget()
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) return;
	if (State == EAlphaChainState::Idle) return;
	EndChain();
}

void UAlphaChainComponent::EndChain()
{
	UWorld* World = GetWorld();

	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(LockTimerHandle);

	LastChainEndTime = World->GetTimeSeconds();

	SetComponentTickEnabled(false);

	if (IsValid(GrabbedTarget))
	{
		if (UCharacterMovementComponent* Move =
			GrabbedTarget->GetCharacterMovement())
		{
			Move->SetMovementMode(MOVE_Falling);
		}
	}

	GrabbedTarget = nullptr;

	SetState(EAlphaChainState::Idle);
}


	// State + replication

void UAlphaChainComponent::SetState(EAlphaChainState NewState)
{
	if (State == NewState) return;
	State = NewState;
	OnRep_State(); 
}

void UAlphaChainComponent::OnRep_State()
{
	OnChainStateChanged.Broadcast(State, GrabbedTarget);
}
