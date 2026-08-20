// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/HealthComponent.h"
#include "Net/UnrealNetwork.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
}

void UHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UHealthComponent, CurrentHealth);
	DOREPLIFETIME(UHealthComponent, bIsInvincible);
}

float UHealthComponent::ApplyDamage(float DamageAmount, AController* InstigatedBy, AActor* DamageCauser)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || bIsDead || bIsInvincible || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.f, MaxHealth);
	const float ActualDamage = OldHealth - CurrentHealth;

	if (ActualDamage > 0.f)
	{
		// Server doesn't get a RepNotify for its own writes, so drive the shared
		// broadcast/death logic manually here. Clients get it "for free" via OnRep.
		OnRep_CurrentHealth(OldHealth);
	}

	return ActualDamage;
}

void UHealthComponent::SetInvincible(bool bNewInvincible)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		bIsInvincible = bNewInvincible;
	}
}

void UHealthComponent::OnRep_CurrentHealth(float OldHealth)
{
	OnHealthChanged.Broadcast(this, CurrentHealth, CurrentHealth - OldHealth);

	if (CurrentHealth <= 0.f && !bIsDead)
	{
		bIsDead = true;
		OnDeath.Broadcast();
	}
}
