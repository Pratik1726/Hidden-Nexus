#include "AlphaChainProjectile.h"
#include "AlphaChainComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/Character.h"

AAlphaChainProjectile::AAlphaChainProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	SetReplicateMovement(true);

	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComp"));
	CollisionComp->InitSphereRadius(15.f);
	CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionComp->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	CollisionComp->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	CollisionComp->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	SetRootComponent(CollisionComp);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionComp;
	ProjectileMovement->InitialSpeed = ChainSpeed;
	ProjectileMovement->MaxSpeed = ChainSpeed;
	ProjectileMovement->ProjectileGravityScale = 0.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bAutoActivate = false; 
}

void AAlphaChainProjectile::BeginPlay()
{
	Super::BeginPlay();

	//owner guard
	if (AActor* OwnerActor = GetOwner())
	{
		CollisionComp->IgnoreActorWhenMoving(OwnerActor, true);
	}

	if (HasAuthority())
	{
		CollisionComp->OnComponentHit.AddDynamic(this, &AAlphaChainProjectile::OnChainHit);

		// despawn 
		SetLifeSpan(FMath::Max(0.1f, MaxRange / FMath::Max(ChainSpeed, 1.f)));
	}
}

void AAlphaChainProjectile::InitChain(const FVector& Direction)
{
	const FVector Dir = Direction.GetSafeNormal();
	SetActorRotation(Dir.Rotation());

	ProjectileMovement->InitialSpeed = ChainSpeed;
	ProjectileMovement->MaxSpeed = ChainSpeed;
	ProjectileMovement->Velocity = Dir * ChainSpeed;
	ProjectileMovement->Activate(true);
}

void AAlphaChainProjectile::OnChainHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bResolved || !HasAuthority()) return;
	if (!OtherActor || OtherActor == GetOwner()) return;

	bResolved = true;
	AActor* OwnerActor = GetOwner();

	if (!IsValid(OwnerActor) || OwnerActor->IsActorBeingDestroyed())
	{
		Destroy();
		return;
	}

	UAlphaChainComponent* ChainComp =
		OwnerActor->FindComponentByClass<UAlphaChainComponent>();

	if (!IsValid(ChainComp))
	{
		Destroy();
		return;
	}

	ACharacter* Enemy = Cast<ACharacter>(OtherActor);

	if (Enemy && ChainComp)
	{
		ChainComp->HandleChainHit(Enemy);

		if (IsValid(Enemy))
		{
			OnChainHitEnemy(Enemy, Hit);
		}
	}
	else if (ChainComp)
	{

		ChainComp->HandleChainMissed();
	}

	Destroy();
}

void AAlphaChainProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority() &&
		!bResolved &&
		EndPlayReason == EEndPlayReason::Destroyed)
	{
		bResolved = true;
		AActor* OwnerActor = GetOwner();
		if (IsValid(OwnerActor) && !OwnerActor->IsActorBeingDestroyed())
		{
			if (UAlphaChainComponent* ChainComp =
				OwnerActor->FindComponentByClass<UAlphaChainComponent>())
			{
				ChainComp->HandleChainMissed();
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}