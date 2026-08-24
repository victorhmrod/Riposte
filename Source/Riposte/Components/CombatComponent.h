// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"

class AGameCharacterBase;
class UAnimMontage;

UENUM(BlueprintType)
enum class ECombatState : uint8
{
	Idle,
	Attacking
};

/**
 * Drives melee attacks for whoever owns it (player input or an AI behavior tree
 * task call the same TryLightAttack(), neither knows or cares which). Stage 1
 * scope: a single attack, no combo/cancel yet (that's layered on in stage 2
 * without changing this request/replicate flow).
 *
 * Networking model: client calls TryLightAttack() -> Server RPC validates state
 * and is the sole authority on CombatState -> Server multicasts the montage to
 * play on every machine (including itself, which is also where the hitbox trace
 * runs). No client-side prediction: on a listen server the host's own attacks are
 * already zero-latency, and predicting for remote clients is a deliberate
 * out-of-scope simplification for this stage (noted as a future enhancement).
 */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class RIPOSTE_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatComponent();

	UPROPERTY(EditDefaultsOnly, Category="Combat")
	TObjectPtr<UAnimMontage> LightAttackMontage;

	UFUNCTION(BlueprintCallable, Category="Combat")
	void TryLightAttack();

	UFUNCTION(BlueprintPure, Category="Combat")
	ECombatState GetCombatState() const { return CombatState; }

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(Server, Reliable)
	void Server_RequestLightAttack();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayAttackMontage(UAnimMontage* Montage);

	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(Replicated)
	ECombatState CombatState = ECombatState::Idle;

	UPROPERTY()
	TObjectPtr<AGameCharacterBase> OwnerCharacter;
};
