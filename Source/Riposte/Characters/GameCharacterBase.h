// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameCharacterBase.generated.h"

class UHealthComponent;
class UCombatComponent;
class AWeaponBase;

/**
 * Shared base for anything that fights (player and enemy). Kept intentionally
 * thin: it only holds the components both share and the two pieces of glue code
 * that must live on the Character itself (TakeDamage override, weapon spawn on
 * a skeletal mesh socket) rather than a component. Everything else lives in
 * UHealthComponent / UCombatComponent so player- and AI-specific subclasses stay
 * pure composition on top of this one shared layer.
 */
UCLASS(Abstract)
class RIPOSTE_API AGameCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AGameCharacterBase();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	TObjectPtr<UCombatComponent> CombatComponent;

	UPROPERTY(EditDefaultsOnly, Category="Combat")
	TSubclassOf<AWeaponBase> WeaponClass;

	/** Must match a socket on this character's skeletal mesh. Set per-skeleton in the Blueprint subclass. */
	UPROPERTY(EditDefaultsOnly, Category="Combat")
	FName WeaponSocketName = "WeaponSocket_R";

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Combat")
	TObjectPtr<AWeaponBase> EquippedWeapon;

	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Called by UAnimNotifyState_WeaponHitbox; no-ops off authority so only the server ever traces/deals damage. */
	void ActivateWeaponHitbox(float Damage);
	void DeactivateWeaponHitbox();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SpawnAndAttachWeapon();
};
