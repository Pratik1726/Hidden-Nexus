
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "AlphaChainOrbitActor.generated.h"

class USkeletalMeshComponent;
class UAnimSequence;
class ACharacter;
class USceneComponent;

UCLASS(Blueprintable)
class HIDDEN_NEXUS_API AAlphaChainOrbitActor : public AActor
{
	GENERATED_BODY()

public:
	AAlphaChainOrbitActor();

	UFUNCTION(BlueprintCallable, Category = "Alpha|Chain")
	void StartOrbit(ACharacter* Target);

	UFUNCTION(BlueprintCallable, Category = "Alpha|Chain")
	void StartReturn();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alpha|Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alpha|Components")
	TObjectPtr<USkeletalMeshComponent> ChainMesh;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Alpha|Anim")
	TObjectPtr<UAnimSequence> SeparateAnim;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Alpha|Anim")
	TObjectPtr<UAnimSequence> OrbitAnim;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Alpha|Anim")
	TObjectPtr<UAnimSequence> ReturnAnim;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Alpha|Chain")
	float HeightOffset = 0.f;

private:
	void PlayOrbitLoop();
	void FinishReturn();

	FTimerHandle PhaseTimer;
};
