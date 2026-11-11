#include "BSTPuzzleComponent.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "GameFramework/Pawn.h"

namespace
{
    constexpr int32 BSTNodeCount = 15;
}

UBSTPuzzleComponent::UBSTPuzzleComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UBSTPuzzleComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UBSTPuzzleComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(TimerHnd);
    }

    Super::EndPlay(EndPlayReason);
}

void UBSTPuzzleComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UBSTPuzzleComponent, Nodes);
    DOREPLIFETIME(UBSTPuzzleComponent, bActive);
    DOREPLIFETIME(UBSTPuzzleComponent, PuzzleEndServerTime);
}

void UBSTPuzzleComponent::GenTree()
{
    // Puzzle generation is server ruling party
    if (GetOwner() && !GetOwner()->HasAuthority())
    {
        return;
    }

    Nodes.Reset();
    SwapIDs.Reset();

    const int32 FixedCount = FMath::Clamp(NumFixed, 1, BSTNodeCount - 1);

    for (int32 Idx = 0; Idx < BSTNodeCount; ++Idx)
    {
        FBSTNode Node;
        Node.NodeID = Idx;
        Node.Lvl = FMath::FloorLog2(Idx + 1);
        Node.LeftID = (Idx * 2 + 1 < BSTNodeCount) ? (Idx * 2 + 1) : INDEX_NONE;
        Node.RightID = (Idx * 2 + 2 < BSTNodeCount) ? (Idx * 2 + 2) : INDEX_NONE;
        Node.bFixed = Idx < FixedCount;

        if (!Node.bFixed)
        {
            SwapIDs.Add(Idx);
        }

        Nodes.Add(Node);
    }

    // Assign 1..15 inorder traversal.
    int32 NextValue = 1;
    TFunction<void(int32)> AssignInOrder = [&](int32 NodeID)
    {
        if (!Nodes.IsValidIndex(NodeID))
        {
            return;
        }

        AssignInOrder(Nodes[NodeID].LeftID);
        Nodes[NodeID].Val = NextValue++;
        AssignInOrder(Nodes[NodeID].RightID);
    };
    AssignInOrder(0);

    // Shuffle
    TArray<int32> ShuffledValues;
    ShuffledValues.Reserve(SwapIDs.Num());

    for (const int32 NodeID : SwapIDs)
    {
        ShuffledValues.Add(Nodes[NodeID].Val);
    }

    for (int32 Index = ShuffledValues.Num() - 1; Index > 0; --Index)
    {
        const int32 OtherIndex = FMath::RandRange(0, Index);
        ShuffledValues.Swap(Index, OtherIndex);
    }

    for (int32 Index = 0; Index < SwapIDs.Num(); ++Index)
    {
        Nodes[SwapIDs[Index]].Val = ShuffledValues[Index];
    }

    if (SwapIDs.Num() > 1 && CheckSolved())
    {
        Swap(Nodes[SwapIDs[0]].Val, Nodes[SwapIDs[1]].Val);
    }

    OnNodesUpdated.Broadcast(Nodes);
    if (GetOwner())
    {
        GetOwner()->ForceNetUpdate();
    }
}

void UBSTPuzzleComponent::StartPuzzle()
{
    if (GetOwner() && !GetOwner()->HasAuthority())
    {
        return;
    }

    if (bActive || !GetWorld())
    {
        return;
    }

    GenTree();
    bActive = true;

    const float SafePuzzleTime = FMath::Max(0.1f, PuzzleTime);
    if (const AGameStateBase* GameState = GetWorld()->GetGameState())
    {
        PuzzleEndServerTime = GameState->GetServerWorldTimeSeconds() + SafePuzzleTime;
    }
    else
    {
        PuzzleEndServerTime = GetWorld()->GetTimeSeconds() + SafePuzzleTime;
    }

    GetWorld()->GetTimerManager().SetTimer(
        TimerHnd,
        this,
        &UBSTPuzzleComponent::OnTimeUp,
        SafePuzzleTime,
        false
    );

    OnRep_PuzzleState();
    if (GetOwner())
    {
        GetOwner()->ForceNetUpdate();
    }
}

bool UBSTPuzzleComponent::TrySwap(int32 NodeA, int32 NodeB)
{
    // The puzzle belongs to the target leader
    if (GetOwner() && !GetOwner()->HasAuthority())
    {
        return false;
    }

    if (!bActive || NodeA == NodeB ||
        !Nodes.IsValidIndex(NodeA) || !Nodes.IsValidIndex(NodeB) ||
        !SwapIDs.Contains(NodeA) || !SwapIDs.Contains(NodeB))
    {
        return false;
    }

    Swap(Nodes[NodeA].Val, Nodes[NodeB].Val);
    OnNodesUpdated.Broadcast(Nodes);

    if (CheckSolved())
    {
        bActive = false;
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().ClearTimer(TimerHnd);
        }

        OnRep_PuzzleState();
        OnSuccess.Broadcast();
    }

    if (GetOwner())
    {
        GetOwner()->ForceNetUpdate();
    }

    return true;
}

bool UBSTPuzzleComponent::CheckSolved() const
{
    if (Nodes.Num() != BSTNodeCount)
    {
        return false;
    }

    TArray<int32> InOrderValues;
    InOrderValues.Reserve(Nodes.Num());

    TFunction<bool(int32)> WalkInOrder = [&](int32 NodeID) -> bool
    {
        if (NodeID == INDEX_NONE)
        {
            return true;
        }

        if (!Nodes.IsValidIndex(NodeID))
        {
            return false;
        }

        const FBSTNode& Node = Nodes[NodeID];
        if (!WalkInOrder(Node.LeftID))
        {
            return false;
        }

        InOrderValues.Add(Node.Val);
        return WalkInOrder(Node.RightID);
    };

    if (!WalkInOrder(0) || InOrderValues.Num() != BSTNodeCount)
    {
        return false;
    }

    for (int32 Index = 1; Index < InOrderValues.Num(); ++Index)
    {
        
        if (InOrderValues[Index] <= InOrderValues[Index - 1])
        {
            return false;
        }
    }

    return true;
}

float UBSTPuzzleComponent::GetRemainingPuzzleTime() const
{
    if (!bActive || !GetWorld())
    {
        return 0.f;
    }

    float CurrentServerTime = GetWorld()->GetTimeSeconds();
    if (const AGameStateBase* GameState = GetWorld()->GetGameState())
    {
        CurrentServerTime = GameState->GetServerWorldTimeSeconds();
    }

    return FMath::Max(0.f, PuzzleEndServerTime - CurrentServerTime);
}

void UBSTPuzzleComponent::OnTimeUp()
{
    if (!bActive)
    {
        return;
    }

    bActive = false;
    PuzzleEndServerTime = 0.f;
    OnRep_PuzzleState();

    if (GetOwner())
    {
        GetOwner()->ForceNetUpdate();
    }

    OnFail.Broadcast();
}

void UBSTPuzzleComponent::OnRep_Nodes()
{
    OnNodesUpdated.Broadcast(Nodes);
}

void UBSTPuzzleComponent::OnRep_PuzzleState()
{
    OnPuzzleStateChanged.Broadcast(bActive);
}

void UBSTPuzzleComponent::Server_TrySwap_Implementation(
    int32 NodeA,
    int32 NodeB)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }
    if (!bActive)
    {
        return;
    }
    TrySwap(NodeA, NodeB);
}

