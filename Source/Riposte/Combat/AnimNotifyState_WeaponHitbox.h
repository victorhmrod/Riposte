// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_WeaponHitbox.generated.h"

/**
 * Placed on attack montages to mark the active hit window. Damage is set per
 * placement (EditAnywhere on the notify instance in the montage editor) so
 * designers can tune light vs. heavy attack damage without touching C++.
 * Fires on every machine playing the montage, but only the server's call
 * actually traces/deals damage (see AGameCharacterBase::ActivateWeaponHitbox) —
 * clients still get the Begin/End events for local VFX hooks later.
 */
UCLASS(meta=(DisplayName="Weapon Hitbox Window"))
class RIPOSTE_API UAnimNotifyState_WeaponHitbox : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category="Hitbox")
	float Damage = 10.f;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
