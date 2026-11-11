
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AlphaChainProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class ACharacter;
class UPrimitiveComponent;
struct FHitResult;


UCLASS()
class HIDDEN_NEXUS_API AAlphaChainProjectile : public AActor
{
	GENERATED_BODY()

public:
	AAlphaChainProjectile();

	  
	void InitChain(const FVector& Direction);

	/// Server - only.
	UFUNCTION(BlueprintImplementableEvent, Category = "Alpha|Chain")
	void OnChainHitEnemy(ACharacter* Enemy, const FHitResult& Hit);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnChainHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		FVector NormalImpulse, const FHitResult& Hit);

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alpha|Components")
	TObjectPtr<USphereComponent> CollisionComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alpha|Components")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	// Travel speed 
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Alpha|Chain")
	float ChainSpeed = 4000.f;

	// Max dis
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Alpha|Chain")
	float MaxRange = 2500.f;

private:
	
	bool bResolved = false;
};
