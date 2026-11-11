// Hidden Nexus - Alpha: Binary Chain (ability logic)
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AlphaChainComponent.generated.h"

class AAlphaChainProjectile;
class ACharacter;

UENUM(BlueprintType)
enum class EAlphaChainState : uint8
{
	Idle,       
	Firing,     
	Grabbed,  
	Pulling,  
	Holding     
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAlphaChainStateChanged, EAlphaChainState, NewState, ACharacter*, Target);


UCLASS(Blueprintable, ClassGroup = (HiddenNexus), meta = (BlueprintSpawnableComponent))
class HIDDEN_NEXUS_API UAlphaChainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAlphaChainComponent();


	UFUNCTION(BlueprintCallable, Category = "Alpha|Chain")
	void FireChain();

	UFUNCTION(BlueprintCallable, Category = "Alpha|Chain")
	void FireChainTowards(FVector AimPoint);

	UFUNCTION(BlueprintCallable, Category = "Alpha|Chain")
	void RequestPull();


	UFUNCTION(BlueprintCallable, Category = "Alpha|Chain")
	void ReleaseTarget();

	UFUNCTION(BlueprintPure, Category = "Alpha|Chain")
	EAlphaChainState GetChainState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Alpha|Chain")
	ACharacter* GetGrabbedTarget() const { return GrabbedTarget; }

	UFUNCTION(BlueprintPure, Category = "Alpha|Chain")
	bool CanFire() const;

	
	UPROPERTY(BlueprintAssignable, Category = "Alpha|Chain")
	FAlphaChainStateChanged OnChainStateChanged;


	void HandleChainHit(ACharacter* Enemy);
	void HandleChainMissed();

	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Setup")
	TSubclassOf<AAlphaChainProjectile> ProjectileClass;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Setup")
	FName SpawnSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Setup")
	float SpawnForwardOffset = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Setup")
	float AimTraceDistance = 5000.f;

	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Chain")
	bool bAutoPullOnHit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Chain")
	float GrabDamage = 35.f;

	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Chain")
	float LockDuration = 4.f;

	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Chain")
	float PullSpeed = 2200.f;

	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Chain")
	float GrabRange = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alpha|Chain")
	float CooldownSeconds = 3.f;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerFireChain(FVector_NetQuantize SpawnLocation, FVector_NetQuantizeNormal Direction);

	UFUNCTION(Server, Reliable)
	void ServerRequestPull();

	UFUNCTION()
	void OnRep_State();

private:
	void SetState(EAlphaChainState NewState);
	void StartPull();
	void EndChain();

	UPROPERTY(ReplicatedUsing = OnRep_State)
	EAlphaChainState State = EAlphaChainState::Idle;

	UPROPERTY(Replicated)
	TObjectPtr<ACharacter> GrabbedTarget = nullptr;

	FTimerHandle LockTimerHandle;
	float LastChainEndTime = -1000.f;
};
