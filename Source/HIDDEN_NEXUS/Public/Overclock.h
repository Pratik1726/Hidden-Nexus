#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Overclock.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UMaterialInterface;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOverclockMeterChanged, float, MeterPercent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOverclockStateChanged, bool, bOverclockActive);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class HIDDEN_NEXUS_API UOverclockComponent : public UActorComponent  
{
	GENERATED_BODY()

public:
	UOverclockComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Meter")
	float MaxMeter = 100.f;

	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Meter")
	float DealtFillRatio = 0.66f;

	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Meter")
	float ReceivedFillRatio = 0.33f;


	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Buff")
	float Duration = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Buff")
	float DamageDealtMultiplier = 1.10f;  

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Buff")
	float DamageTakenMultiplier = 0.90f;   

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Buff")
	float BonusDefensePoints = 100.f;     

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Buff")
	float CooldownReductionMin = 4.f;      

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|Buff")
	float CooldownReductionMax = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|VFX")
	TObjectPtr<UNiagaraSystem> OverclockVFX;         


	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overclock|VFX")
	TObjectPtr<UMaterialInterface> OverclockOverlayMaterial;


	UPROPERTY(BlueprintAssignable, Category = "Overclock")
	FOnOverclockMeterChanged OnMeterChanged;

	
	UPROPERTY(BlueprintAssignable, Category = "Overclock")
	FOnOverclockStateChanged OnStateChanged;

	UFUNCTION(BlueprintCallable, Category = "Overclock")
	void TryActivate();

	
	UFUNCTION(BlueprintCallable, Category = "Overclock")
	void ForceActivate();

	UFUNCTION(BlueprintCallable, Category = "Overclock")
	void AddMeterFromDamageDealt(float Damage);

	UFUNCTION(BlueprintCallable, Category = "Overclock")
	void AddMeterFromDamageTaken(float Damage);

	UFUNCTION(BlueprintPure, Category = "Overclock")
	float GetMeterPercent() const { return MaxMeter > 0.f ? (Meter / MaxMeter) * 100.f : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Overclock")
	bool IsOverclockActive() const { return bOverclockActive; }

	UFUNCTION(BlueprintPure, Category = "Overclock")
	bool CanActivate() const { return !bOverclockActive && Meter >= MaxMeter - KINDA_SMALL_NUMBER; }


	UFUNCTION(BlueprintPure, Category = "Overclock")
	float ModifyOutgoingDamage(float Damage) const { return bOverclockActive ? Damage * DamageDealtMultiplier : Damage; }


	UFUNCTION(BlueprintPure, Category = "Overclock")
	float ModifyIncomingDamage(float Damage) const { return bOverclockActive ? Damage * DamageTakenMultiplier : Damage; }


	UFUNCTION(BlueprintPure, Category = "Overclock")
	float GetBonusDefensePoints() const { return bOverclockActive ? BonusDefensePoints : 0.f; }


	UFUNCTION(BlueprintCallable, Category = "Overclock")
	float ApplyCooldownReduction(float BaseCooldown) const;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(Server, Reliable)
	void Server_TryActivate();

	UFUNCTION()
	void HandleOwnerTakeDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* InstigatedBy, AActor* DamageCauser);

	UFUNCTION()
	void OnRep_Meter();

	UFUNCTION()
	void OnRep_OverclockActive();

private:
	UPROPERTY(ReplicatedUsing = OnRep_Meter)
	float Meter = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_OverclockActive)
	bool bOverclockActive = false;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveVFX;

	void SetMeter(float NewValue);
	void ActivateInternal();
	void DeactivateInternal();
	void UpdateVisuals();
};