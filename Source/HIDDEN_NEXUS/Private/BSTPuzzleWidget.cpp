#include "BSTPuzzleWidget.h"

#include "Engine/World.h"
#include "TimerManager.h"

void UBSTPuzzleWidget::NativeConstruct()
{
    Super::NativeConstruct();
}

void UBSTPuzzleWidget::SetupGuide(UBSTPuzzleComponent* Comp)
{
    // Remove 
    if (Bound)
    {
        Bound->OnNodesUpdated.RemoveDynamic(
            this,
            &UBSTPuzzleWidget::HandleNodesUpdated
        );
    }

    StopCountdown();
    Bound = Comp;

    if (!Bound)
    {
        OnTimeTick(0.f);
        return;
    }

    Bound->OnNodesUpdated.AddUniqueDynamic(
        this,
        &UBSTPuzzleWidget::HandleNodesUpdated
    );

    OnNodesUpdated(Bound->Nodes);
    TickCountdown();

    if (Bound->IsPuzzleActive())
    {
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().SetTimer(
                TickTimer,
                this,
                &UBSTPuzzleWidget::TickCountdown,
                0.1f,
                true
            );
        }
    }
}

void UBSTPuzzleWidget::NativeDestruct()
{
    if (Bound)
    {
        Bound->OnNodesUpdated.RemoveDynamic(
            this,
            &UBSTPuzzleWidget::HandleNodesUpdated
        );
    }

    StopCountdown();
    Bound = nullptr;

    Super::NativeDestruct();
}

void UBSTPuzzleWidget::HandleNodesUpdated(const TArray<FBSTNode>& UpdatedNodes)
{
    OnNodesUpdated(UpdatedNodes);
}

void UBSTPuzzleWidget::TickCountdown()
{
    if (!IsValid(Bound) || !Bound->IsPuzzleActive())
    {
        OnTimeTick(0.f);
        StopCountdown();
        return;
    }

    const float Remaining = Bound->GetRemainingPuzzleTime();
    OnTimeTick(Remaining);

    if (Remaining <= 0.f)
    {
        StopCountdown();
    }
}

void UBSTPuzzleWidget::StopCountdown()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(TickTimer);
    }
}

FText UBSTPuzzleWidget::GetGuideText() const
{
    return FText::FromString(
        TEXT("Swap the glowing nodes to sort them into a valid BST. Root + fixed nodes can't move.")
    );
}
void UBSTPuzzleWidget::RequestSwap(int32 NodeA, int32 NodeB)
{
    if (Bound && Bound->IsPuzzleActive())
    {
        Bound->Server_TrySwap(NodeA, NodeB);
    }
}
