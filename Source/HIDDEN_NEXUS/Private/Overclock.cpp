#include "Overclock.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

UOverclockComponent::UOverclockComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);
}

void UOverclockComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UOverclockComponent, Meter);
	DOREPLIFETIME(UOverclockComponent, bOverclockActive);
}

void UOverclockComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UOverclockComponent::HandleOwnerTakeDamage);
	}
}

void UOverclockComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ActiveVFX) { ActiveVFX->DestroyComponent(); ActiveVFX = nullptr; }
	Super::EndPlay(EndPlayReason);
}



void UOverclockComponent::HandleOwnerTakeDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f) return;

	
	AddMeterFromDamageTaken(Damage);

	
	AActor* Attacker = InstigatedBy ? InstigatedBy->GetPawn() : DamageCauser;
	if (Attacker && Attacker != GetOwner())
	{
		if (UOverclockComponent* AttackerOC = Attacker->FindComponentByClass<UOverclockComponent>())
		{
			AttackerOC->AddMeterFromDamageDealt(Damage);
		}
	}
}

void UOverclockComponent::AddMeterFromDamageDealt(float Damage)
{
	if (!GetOwner()->HasAuthority() || bOverclockActive || Damage <= 0.f) return;
	SetMeter(Meter + Damage * DealtFillRatio);
}

void UOverclockComponent::AddMeterFromDamageTaken(float Damage)
{
	if (!GetOwner()->HasAuthority() || bOverclockActive || Damage <= 0.f) return;
	SetMeter(Meter + Damage * ReceivedFillRatio);
}

void UOverclockComponent::SetMeter(float NewValue)
{
	Meter = FMath::Clamp(NewValue, 0.f, MaxMeter);
	OnRep_Meter();
}

void UOverclockComponent::OnRep_Meter()
{
	OnMeterChanged.Broadcast(GetMeterPercent());
}



void UOverclockComponent::TryActivate()
{
	if (GetOwner()->HasAuthority())
	{
		if (CanActivate()) ActivateInternal();
	}
	else
	{
		Server_TryActivate();
	}
}

void UOverclockComponent::Server_TryActivate_Implementation()
{
	if (CanActivate()) ActivateInternal(); 
}

void UOverclockComponent::ForceActivate()
{
	if (GetOwner()->HasAuthority() && !bOverclockActive)
	{
		Meter = MaxMeter;
		ActivateInternal();
	}
}

void UOverclockComponent::ActivateInternal()
{
	bOverclockActive = true;
	SetComponentTickEnabled(true);
	OnRep_OverclockActive(); 
}

void UOverclockComponent::DeactivateInternal()
{
	bOverclockActive = false;
	Meter = 0.f;
	SetComponentTickEnabled(false);
	OnRep_Meter();
	OnRep_OverclockActive();
}

void UOverclockComponent::OnRep_OverclockActive()
{
	UpdateVisuals();
	OnStateChanged.Broadcast(bOverclockActive);
}

void UOverclockComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bOverclockActive || !GetOwner()->HasAuthority()) return;


	const float DrainPerSec = (Duration > 0.f) ? MaxMeter / Duration : MaxMeter;
	SetMeter(Meter - DrainPerSec * DeltaTime);

	if (Meter <= 0.f)
	{
		DeactivateInternal();
	}
}



float UOverclockComponent::ApplyCooldownReduction(float BaseCooldown) const
{
	if (!bOverclockActive) return BaseCooldown;
	return FMath::Max(0.f, BaseCooldown - FMath::FRandRange(CooldownReductionMin, CooldownReductionMax));
}


void UOverclockComponent::UpdateVisuals()
{
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Char ? Char->GetMesh() : nullptr;

	if (bOverclockActive)
	{
		if (OverclockVFX && Mesh && !ActiveVFX)
		{
			ActiveVFX = UNiagaraFunctionLibrary::SpawnSystemAttached(
				OverclockVFX, Mesh, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator,
				EAttachLocation::SnapToTarget, false);
		}
		if (Mesh && OverclockOverlayMaterial)
		{
			Mesh->SetOverlayMaterial(OverclockOverlayMaterial);
		}
	}
	else
	{
		if (ActiveVFX) { ActiveVFX->DestroyComponent(); ActiveVFX = nullptr; }
		if (Mesh) { Mesh->SetOverlayMaterial(nullptr); }
	}
}