// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

class UStaticMeshComponent;
class UHitboxComponent;
class AGameCharacterBase;

/**
 * A weapon actor equipped and attached to a character's hand socket. Owns the
 * hitbox component that traces between its own mesh's sockets, keeping the
 * "where does this weapon deal damage" logic with the weapon rather than the
 * character that happens to be holding it (so swapping weapons later doesn't
 * require touching character code).
 */
UCLASS()
class RIPOSTE_API AWeaponBase : public AActor
{
	GENERATED_BODY()

public:
	AWeaponBase();

	UPROPERTY(VisibleAnywhere, Category="Weapon")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	UPROPERTY(VisibleAnywhere, Category="Weapon")
	TObjectPtr<UHitboxComponent> HitboxComponent;

	/** The character this weapon is currently equipped by. Used for damage instigation and self-hit ignoring. */
	UPROPERTY(BlueprintReadOnly, Category="Weapon")
	TObjectPtr<AGameCharacterBase> OwningCharacter;

	void SetOwningCharacter(AGameCharacterBase* NewOwner);

	/** Forwarded from the character (via the attack anim notify) into the hitbox component. */
	void ActivateHitbox(float Damage) const;
	void DeactivateHitbox() const;
};
