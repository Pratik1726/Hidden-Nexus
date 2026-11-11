#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GammaCombatInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UGammaCombatInterface : public UInterface
{
    GENERATED_BODY()
};

class HIDDEN_NEXUS_API IGammaCombatInterface
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Gamma")
    float GetDefensePoints() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Gamma")
    void ApplyHeal(float Amount);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Gamma")
    void ApplyStun(float Duration);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Gamma")
    void SetGammaLocked(bool bNewLocked);
};
