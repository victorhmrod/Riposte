// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHealthChanged, UHealthComponent*, HealthComponent, float, NewHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDeath);

/**
 * Replicated hit points for any combatant (player or AI). Server-authoritative:
 * ApplyDamage() is a no-op unless the owner has authority. Invincibility is a
 * single shared flag toggled by whichever system needs an i-frame window
 * (currently UDodgeComponent), checked here so every damage source respects it
 * without each caller needing to know why.
 */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class RIPOSTE_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health")
	float MaxHealth = 100.f;

	UPROPERTY(BlueprintAssignable, Category="Health")
	FOnHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category="Health")
	FOnDeath OnDeath;

	/** Server-only entry point. Returns the actual damage applied (0 if dead/invincible). */
	float ApplyDamage(float DamageAmount, AController* InstigatedBy, AActor* DamageCauser);

	UFUNCTION(BlueprintPure, Category="Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealthPercent() const { return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsInvincible() const { return bIsInvincible; }

	/** Server-only. Toggled by systems that grant temporary invincibility (e.g. dodge i-frames). */
	void SetInvincible(bool bNewInvincible);

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing=OnRep_CurrentHealth, VisibleInstanceOnly, BlueprintReadOnly, Category="Health")
	float CurrentHealth = 0.f;

	UPROPERTY(Replicated)
	bool bIsInvincible = false;

	bool bIsDead = false;

	/**
	 * Shared by the real RepNotify (fires on clients automatically) and by a manual
	 * call on the server right after ApplyDamage (the server never receives its own
	 * RepNotify), so death/UI logic only has to live in one place.
	 */
	UFUNCTION()
	void OnRep_CurrentHealth(float OldHealth);
};
