// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/WeaponBase.h"
#include "Components/HitboxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Characters/GameCharacterBase.h"

AWeaponBase::AWeaponBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	SetRootComponent(WeaponMesh);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetCollisionProfileName(TEXT("NoCollision"));

	HitboxComponent = CreateDefaultSubobject<UHitboxComponent>(TEXT("HitboxComponent"));
}

void AWeaponBase::SetOwningCharacter(AGameCharacterBase* NewOwner)
{
	OwningCharacter = NewOwner;
	SetOwner(reinterpret_cast<AActor*>(NewOwner));
}

void AWeaponBase::ActivateHitbox(float Damage) const
{
	if (HitboxComponent)
	{
		HitboxComponent->ActivateHitbox(Damage);
	}
}

void AWeaponBase::DeactivateHitbox() const
{
	if (HitboxComponent)
	{
		HitboxComponent->DeactivateHitbox();
	}
}
