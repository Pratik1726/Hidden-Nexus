#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BSTPuzzleComponent.h"
#include "BSTPuzzleWidget.generated.h"

UCLASS()
class HIDDEN_NEXUS_API UBSTPuzzleWidget : public UUserWidget
{
    GENERATED_BODY()

public:

    UFUNCTION(BlueprintCallable, Category = "BST Puzzle")
    void RequestSwap(int32 NodeA, int32 NodeB);

    UFUNCTION(BlueprintCallable, Category = "BST Puzzle UI")
    void SetupGuide(UBSTPuzzleComponent* Comp);

    UFUNCTION(BlueprintImplementableEvent, Category = "BST Puzzle UI")
    void OnNodesUpdated(const TArray<FBSTNode>& InNodes);

    UFUNCTION(BlueprintImplementableEvent, Category = "BST Puzzle UI")
    void OnTimeTick(float Remaining);

    UFUNCTION(BlueprintCallable, Category = "BST Puzzle UI")
    FText GetGuideText() const;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UPROPERTY()
    TObjectPtr<UBSTPuzzleComponent> Bound;

private:
    FTimerHandle TickTimer;

    UFUNCTION()
    void HandleNodesUpdated(const TArray<FBSTNode>& UpdatedNodes);

    void TickCountdown();
    void StopCountdown();
};
