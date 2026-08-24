// Copyright Epic Games, Inc. All Rights Reserved.

#include "Riposte/Weapons/WeaponBase.h"
#include "Riposte/Components/HitboxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Riposte/Characters/GameCharacterBase.h"

AWeaponBase::AWeaponBase()
{
	// Weapons do not need their own tick. The attached hitbox component enables
	// ticking only while an attack montage opens an active damage window.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	// The mesh is visual-only for combat. Damage comes from explicit server sweeps,
	// which keeps hit detection predictable and independent from physics collision.
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	SetRootComponent(WeaponMesh);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetCollisionProfileName(TEXT("NoCollision"));

	HitboxComponent = CreateDefaultSubobject<UHitboxComponent>(TEXT("HitboxComponent"));
}

void AWeaponBase::SetOwningCharacter(AGameCharacterBase* NewOwner)
{
	OwningCharacter = NewOwner;
	// Unreal's Owner drives replication relevancy and damage instigator relationships.
	SetOwner(NewOwner);
}

void AWeaponBase::ActivateHitbox(float Damage) const
{
	// The weapon is a thin facade: animation notifies call the weapon, and the
	// hitbox component owns the actual trace/damage implementation.
	if (HitboxComponent)
	{
		HitboxComponent->ActivateHitbox(Damage);
	}
}

void AWeaponBase::DeactivateHitbox() const
{
	// Deactivation follows the same path as activation so montage windows remain
	// the single source of truth for when the blade can hurt targets.
	if (HitboxComponent)
	{
		HitboxComponent->DeactivateHitbox();
	}
}
