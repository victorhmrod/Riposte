// Copyright Epic Games, Inc. All Rights Reserved.

#include "Riposte/Characters/GameCharacterBase.h"
#include "Riposte/Components/HealthComponent.h"
#include "Riposte/Components/CombatComponent.h"
#include "Riposte/Weapons/WeaponBase.h"
#include "Net/UnrealNetwork.h"

AGameCharacterBase::AGameCharacterBase()
{
	// This base character is intentionally component-driven. Health and combat are
	// composed here once, then reused by player characters and simple AI/test targets.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	CombatComponent = CreateDefaultSubobject<UCombatComponent>(TEXT("CombatComponent"));
}

void AGameCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// Weapons are spawned only on the server, then replicated with the character.
	if (HasAuthority())
	{
		SpawnAndAttachWeapon();
	}
}

void AGameCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// The equipped weapon is spawned on the server and replicated so clients can
	// see the same weapon actor attached to the same socket.
	DOREPLIFETIME(AGameCharacterBase, EquippedWeapon);
}

void AGameCharacterBase::SpawnAndAttachWeapon()
{
	if (!WeaponClass || !GetWorld() || !GetMesh())
	{
		return;
	}

	// Spawn at the socket transform so the first replicated frame already matches the attachment target.
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AWeaponBase* Weapon = GetWorld()->SpawnActor<AWeaponBase>(WeaponClass, GetMesh()->GetSocketTransform(WeaponSocketName), SpawnParams);
	if (!Weapon)
	{
		return;
	}

	Weapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, WeaponSocketName);

	// Keep both Unreal's built-in ownership and our typed pointer in sync: SetOwner
	// supports engine systems, while OwningCharacter keeps combat code explicit.
	Weapon->SetOwningCharacter(this);
	EquippedWeapon = Weapon;
}

float AGameCharacterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// Unreal routes all damage through TakeDamage. The character receives that
	// engine-level event, then forwards the final amount to the reusable health component.
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (HealthComponent)
	{
		HealthComponent->ApplyDamage(ActualDamage, EventInstigator, DamageCauser);
	}

	return ActualDamage;
}

void AGameCharacterBase::ActivateWeaponHitbox(float Damage)
{
	// Anim notifies can fire on clients too; only authority traces and applies damage.
	if (HasAuthority() && EquippedWeapon)
	{
		EquippedWeapon->ActivateHitbox(Damage);
	}
}

void AGameCharacterBase::DeactivateWeaponHitbox()
{
	// Deactivation mirrors activation and stays authority-only so clients never
	// decide when a weapon stops being able to damage another actor.
	if (HasAuthority() && EquippedWeapon)
	{
		EquippedWeapon->DeactivateHitbox();
	}
}
