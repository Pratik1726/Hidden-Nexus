#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BSTPuzzleComponent.h"
#include "GammaAbilityComponent.generated.h"
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGammaCooldownChanged, bool, bIsOnCooldown);

class UDamageType;

UCLASS(ClassGroup = (Custom), Blueprintable, meta = (BlueprintSpawnableComponent))
class HIDDEN_NEXUS_API UGammaAbilityComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UGammaAbilityComponent();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float Cd = 25.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float StunDur = 15.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float DrainAmt = 20.f;



    UPROPERTY(BlueprintAssignable, Category = "Gamma")
    FGammaCooldownChanged OnCooldownChanged;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float DrainTick = 4.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float FailDmg = 40.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float FailStun = 1.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float SuccessHeal = 50.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float ApplierStunOnSuccess = 2.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Tuning")
    float FailPenalty = 70.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Valid Target", meta = (ClampMin = "0.0"))
    float MaxRange = 350.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Valid Target", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
    float MinFacingDot = 0.5f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gamma|Damage")
    TSubclassOf<UDamageType> GammaDamageType;

    UFUNCTION(BlueprintCallable, Category = "Gamma")
    void Ability_Gamma(AActor* Target);

    UFUNCTION(Client, Reliable)
    void Client_CooldownStarted(float Duration);

    UFUNCTION(Client, Reliable)
    void Client_CooldownEnded();
    
    UFUNCTION(BlueprintCallable, Category = "Gamma")
    void ResetDPBreakLock();


    UFUNCTION(BlueprintCallable, Category = "Gamma|Puzzle")
    void RequestPuzzleSwap(AActor* Target, int32 NodeA, int32 NodeB);

    UFUNCTION(BlueprintPure, Category = "Gamma")
    bool IsOnCooldown() const { return bOnCd; }

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gamma")
    bool bLocked = false;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gamma")
    bool bOnCd = false;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    enum class EGammaResult : uint8
    {
        Success,
        Fail,
        Aborted
    };

    UFUNCTION(Server, Reliable)
    void Server_Ability_Gamma(AActor* Target);

    UFUNCTION(Server, Reliable)
    void Server_RequestPuzzleSwap(AActor* Target, int32 NodeA, int32 NodeB);

    void RunGamma(AActor* Target);

    bool bDPBreakUsed = false;
    float PreviousPuzzleTime = 15.f;

    TWeakObjectPtr<UBSTPuzzleComponent> PuzzleComp;
    TWeakObjectPtr<AActor> LockedTarget;
    TWeakObjectPtr<AActor> Applier;

    FTimerHandle CdTimer;
    FTimerHandle DrainTimer;

    bool CheckValidTarget(AActor* Target) const;
    bool CheckDPZero(AActor* Target);

    void FailToLand();
    void EndPuzzle(EGammaResult Result);
    void StartCooldown();
    void DealDamage(AActor* To, float Amount);
    void DrainTick_Internal();
    void EndCooldown();

    static bool CanTalkTo(const AActor* Actor);
    static void SetLockedOn(AActor* Actor, bool bNewLocked);

    UFUNCTION()
    void HandleSuccess();

    UFUNCTION()
    void HandleFail();
};
