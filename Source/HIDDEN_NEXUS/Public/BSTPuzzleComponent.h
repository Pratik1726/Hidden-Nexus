#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BSTPuzzleTypes.h"

#include "BSTPuzzleComponent.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleFail);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBSTNodesUpdated, const TArray<FBSTNode>&, UpdatedNodes);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPuzzleStateChanged,bool,bIsActive);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class HIDDEN_NEXUS_API UBSTPuzzleComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UBSTPuzzleComponent();

    UPROPERTY(BlueprintAssignable, Category = "BST Puzzle")
    FOnPuzzleSuccess OnSuccess;


    UPROPERTY(BlueprintAssignable, Category = "BST Puzzle")
    FOnPuzzleStateChanged OnPuzzleStateChanged;

    UPROPERTY(BlueprintAssignable, Category = "BST Puzzle")
    FOnPuzzleFail OnFail;

    UPROPERTY(BlueprintAssignable, Category = "BST Puzzle")
    FOnBSTNodesUpdated OnNodesUpdated;

    UPROPERTY(ReplicatedUsing = OnRep_Nodes, BlueprintReadOnly, Category = "BST Puzzle")
    TArray<FBSTNode> Nodes;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BST Puzzle|Settings")
    float PuzzleTime = 15.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BST Puzzle|Settings", meta = (ClampMin = "1", ClampMax = "14"))
    int32 NumFixed = 3;

    UFUNCTION(BlueprintCallable, Category = "BST Puzzle")
    void GenTree();

    UFUNCTION(BlueprintCallable, Category = "BST Puzzle")
    void StartPuzzle();

    UFUNCTION(BlueprintCallable, Category = "BST Puzzle")
    bool TrySwap(int32 NodeA, int32 NodeB);

    UFUNCTION(Server, Reliable)
    void Server_TrySwap(int32 NodeA, int32 NodeB);

    UFUNCTION(BlueprintPure, Category = "BST Puzzle")
    bool CheckSolved() const;

    UFUNCTION(BlueprintPure, Category = "BST Puzzle")
    bool IsPuzzleActive() const { return bActive; }

    UFUNCTION(BlueprintPure, Category = "BST Puzzle")
    float GetRemainingPuzzleTime() const;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY(ReplicatedUsing = OnRep_PuzzleState)
    bool bActive = false;

    UPROPERTY(Replicated)
    float PuzzleEndServerTime = 0.f;

    FTimerHandle TimerHnd;
    TArray<int32> SwapIDs;

    UFUNCTION()
    void OnRep_Nodes();

    UFUNCTION()
    void OnRep_PuzzleState();

    void OnTimeUp();
};
