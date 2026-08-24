// Copyright Epic Games, Inc. All Rights Reserved.

#include "Riposte/Combat/AnimNotifyState_WeaponHitbox.h"
#include "Riposte/Characters/GameCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotifyState_WeaponHitbox::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	// The notify is placed on the montage window where the weapon should deal damage.
	// Animation drives the combat timing here: designers move the notify in the
	// montage, and C++ reacts by opening the server-side hitbox window.
	if (AGameCharacterBase* Character = MeshComp ? Cast<AGameCharacterBase>(MeshComp->GetOwner()) : nullptr)
	{
		Character->ActivateWeaponHitbox(Damage);
	}
}

void UAnimNotifyState_WeaponHitbox::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	// Closing the window stops per-frame sweeps, even if no hit happened.
	// This keeps gameplay timing authored in animation instead of hard-coded timers.
	if (AGameCharacterBase* Character = MeshComp ? Cast<AGameCharacterBase>(MeshComp->GetOwner()) : nullptr)
	{
		Character->DeactivateWeaponHitbox();
	}
}
