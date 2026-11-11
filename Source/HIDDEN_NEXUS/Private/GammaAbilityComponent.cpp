#include "GammaAbilityComponent.h"

#include "GammaCombatInterface.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "TimerManager.h"

UGammaAbilityComponent::UGammaAbilityComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UGammaAbilityComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UGammaAbilityComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (GetOwner() && GetOwner()->HasAuthority() && bLocked)
    {
        EndPuzzle(EGammaResult::Aborted);
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearAllTimersForObject(this);
    }

    Super::EndPlay(EndPlayReason);
}

void UGammaAbilityComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UGammaAbilityComponent, bLocked);
    DOREPLIFETIME(UGammaAbilityComponent, bOnCd);
}

void UGammaAbilityComponent::Ability_Gamma(AActor* Target)
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return;
    }

    if (Owner->HasAuthority())
    {
        RunGamma(Target);
    }
    else
    {
        Server_Ability_Gamma(Target);
    }
}

void UGammaAbilityComponent::Server_Ability_Gamma_Implementation(AActor* Target)
{
    RunGamma(Target);
}

void UGammaAbilityComponent::RequestPuzzleSwap(AActor* Target, int32 NodeA, int32 NodeB)
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return;
    }

    if (Owner->HasAuthority())
    {
        Server_RequestPuzzleSwap_Implementation(Target, NodeA, NodeB);
    }
    else
    {
        Server_RequestPuzzleSwap(Target, NodeA, NodeB);
    }
}

void UGammaAbilityComponent::Server_RequestPuzzleSwap_Implementation(AActor* Target, int32 NodeA, int32 NodeB)
{
    if (!bLocked || !IsValid(Target) || Target != LockedTarget.Get())
    {
        return;
    }

    UBSTPuzzleComponent* Puzzle = PuzzleComp.Get();
    if (!IsValid(Puzzle) || Puzzle->GetOwner() != Target || !Puzzle->IsPuzzleActive())
    {
        return;
    }

    Puzzle->TrySwap(NodeA, NodeB);
}

void UGammaAbilityComponent::RunGamma(AActor* Target)
{
    AActor* Owner = GetOwner();
    if (!Owner || !Owner->HasAuthority() || bOnCd || bLocked)
    {
        return;
    }

    const bool bDPZero = CheckDPZero(Target);
    if (bDPZero && bDPBreakUsed)
    {
        return;
    }

    const bool bValidTarget = CheckValidTarget(Target);
    if (!bDPZero || !bValidTarget)
    {
        StartCooldown();
        return;
    }

    UBSTPuzzleComponent* Puzzle = Target->FindComponentByClass<UBSTPuzzleComponent>();
    if (!Puzzle || Puzzle->IsPuzzleActive())
    {
        return;
    }

    if (!GetWorld())
    {
        return;
    }

    LockedTarget = Target;
    Applier = Owner;
    PuzzleComp = Puzzle;
    PreviousPuzzleTime = Puzzle->PuzzleTime;

    bLocked = true;
    bDPBreakUsed = true;

    SetLockedOn(Target, true);
    SetLockedOn(Owner, true);

    Puzzle->OnSuccess.AddUniqueDynamic(this, &UGammaAbilityComponent::HandleSuccess);
    Puzzle->OnFail.AddUniqueDynamic(this, &UGammaAbilityComponent::HandleFail);
    Puzzle->PuzzleTime = FMath::Max(0.1f, StunDur);
    Puzzle->StartPuzzle();

    GetWorld()->GetTimerManager().SetTimer(
        DrainTimer,
        this,
        &UGammaAbilityComponent::DrainTick_Internal,
        FMath::Max(0.1f, DrainTick),
        true
    );

    StartCooldown();
    Owner->ForceNetUpdate();
}

bool UGammaAbilityComponent::CanTalkTo(const AActor* Actor)
{
    return IsValid(Actor) && Actor->Implements<UGammaCombatInterface>();
}

bool UGammaAbilityComponent::CheckValidTarget(AActor* Target) const
{
    const AActor* Owner = GetOwner();
    if (!IsValid(Target) || !Owner || Target == Owner || !CanTalkTo(Target))
    {
        return false;
    }

    const UBSTPuzzleComponent* Puzzle = Target->FindComponentByClass<UBSTPuzzleComponent>();
    if (!Puzzle || Puzzle->IsPuzzleActive())
    {
        return false;
    }

    const FVector ToTarget = Target->GetActorLocation() - Owner->GetActorLocation();
    if (ToTarget.SizeSquared() > FMath::Square(FMath::Max(0.f, MaxRange)))
    {
        return false;
    }

    if (MinFacingDot > -1.f)
    {
        const FVector Forward = Owner->GetActorForwardVector().GetSafeNormal2D();
        const FVector Direction = ToTarget.GetSafeNormal2D();
        if (FVector::DotProduct(Forward, Direction) < MinFacingDot)
        {
            return false;
        }
    }

    return true;
}

bool UGammaAbilityComponent::CheckDPZero(AActor* Target)
{
    if (!CanTalkTo(Target))
    {
        return false;
    }

    const float DefensePoints = IGammaCombatInterface::Execute_GetDefensePoints(Target);
    if (DefensePoints > 0.f)
    {
        bDPBreakUsed = false;
        return false;
    }

    return true;
}

void UGammaAbilityComponent::ResetDPBreakLock()
{
    if (GetOwner() && GetOwner()->HasAuthority())
    {
        bDPBreakUsed = false;
    }
}

void UGammaAbilityComponent::FailToLand()
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return;
    }

    DealDamage(Owner, FailDmg);
    if (CanTalkTo(Owner))
    {
        IGammaCombatInterface::Execute_ApplyStun(Owner, FailStun);
    }
}

void UGammaAbilityComponent::HandleSuccess()
{
    EndPuzzle(EGammaResult::Success);
}

void UGammaAbilityComponent::HandleFail()
{
    EndPuzzle(EGammaResult::Fail);
}

void UGammaAbilityComponent::EndPuzzle(EGammaResult Result)
{
    if (!bLocked || !GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    bLocked = false;

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(DrainTimer);
    }

    AActor* Target = LockedTarget.Get();
    AActor* ApplierActor = Applier.Get();
    UBSTPuzzleComponent* Puzzle = PuzzleComp.Get();

    if (Puzzle)
    {
        Puzzle->OnSuccess.RemoveDynamic(this, &UGammaAbilityComponent::HandleSuccess);
        Puzzle->OnFail.RemoveDynamic(this, &UGammaAbilityComponent::HandleFail);
        Puzzle->PuzzleTime = PreviousPuzzleTime;
    }

    SetLockedOn(Target, false);
    SetLockedOn(ApplierActor, false);

    switch (Result)
    {
    case EGammaResult::Success:
        if (CanTalkTo(Target))
        {
            IGammaCombatInterface::Execute_ApplyHeal(Target, SuccessHeal);
        }
        if (CanTalkTo(ApplierActor))
        {
            IGammaCombatInterface::Execute_ApplyStun(ApplierActor, ApplierStunOnSuccess);
        }
        break;

    case EGammaResult::Fail:
        DealDamage(Target, FailPenalty);
        break;

    case EGammaResult::Aborted:
    default:
        break;
    }

    LockedTarget.Reset();
    Applier.Reset();
    PuzzleComp.Reset();

    if (AActor* Owner = GetOwner())
    {
        Owner->ForceNetUpdate();
    }
}

void UGammaAbilityComponent::DrainTick_Internal()
{
    if (!bLocked || !GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    AActor* Target = LockedTarget.Get();
    if (!IsValid(Target))
    {
        EndPuzzle(EGammaResult::Aborted);
        return;
    }

    DealDamage(Target, DrainAmt);
}

void UGammaAbilityComponent::StartCooldown()
{
    if (!GetWorld())
    {
        return;
    }

    bOnCd = true;
    OnCooldownChanged.Broadcast(true);
    Client_CooldownStarted(Cd);
    GetWorld()->GetTimerManager().ClearTimer(CdTimer);
    GetWorld()->GetTimerManager().SetTimer(
        CdTimer,
        this,
        &UGammaAbilityComponent::EndCooldown,
        FMath::Max(0.f, Cd),
        false
    );

    if (AActor* Owner = GetOwner())
    {
        Owner->ForceNetUpdate();
    }
}

void UGammaAbilityComponent::EndCooldown()
{
    bOnCd = false;
    Client_CooldownEnded();
    OnCooldownChanged.Broadcast(false);
    if (AActor* Owner = GetOwner())
    {
        Owner->ForceNetUpdate();
    }
}

void UGammaAbilityComponent::DealDamage(AActor* TargetActor, float DamageAmount)
{
    if (!IsValid(TargetActor))
    {
        return;
    }

    if (DamageAmount <= 0.0f)
    {
        return;
    }

    AController* InstigatorController = nullptr;

    AActor* AttackingActor = GetOwner();

    if (APawn* AttackingPawn = Cast<APawn>(AttackingActor))
    {
        InstigatorController = AttackingPawn->GetController();
    }

    FHitResult DamageHitResult;

    DamageHitResult.Location = TargetActor->GetActorLocation();
    DamageHitResult.ImpactPoint = TargetActor->GetActorLocation();
    DamageHitResult.ImpactNormal = FVector::ZeroVector;

    UGameplayStatics::ApplyPointDamage(
        TargetActor,
        DamageAmount,
        FVector::ZeroVector,
        DamageHitResult,
        InstigatorController,
        AttackingActor,
        GammaDamageType
    );
}

void UGammaAbilityComponent::SetLockedOn(AActor* Actor, bool bNewLocked)
{
    if (CanTalkTo(Actor))
    {
        IGammaCombatInterface::Execute_SetGammaLocked(Actor, bNewLocked);
    }
}
void UGammaAbilityComponent::Client_CooldownStarted_Implementation(float Duration)
{
    OnCooldownChanged.Broadcast(true);
}
void UGammaAbilityComponent::Client_CooldownEnded_Implementation()
{
    OnCooldownChanged.Broadcast(false);
}