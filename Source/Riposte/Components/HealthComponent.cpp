// Copyright Epic Games, Inc. All Rights Reserved.

#include "Riposte/Components/HealthComponent.h"
#include "Net/UnrealNetwork.h"

UHealthComponent::UHealthComponent()
{
	// Health changes only when gameplay events occur, so this component replicates
	// state without spending a per-frame tick.
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	// Runtime health starts from the editable maximum, allowing Blueprints to tune
	// different character classes without changing C++.
	CurrentHealth = MaxHealth;
}

void UHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// CurrentHealth drives UI/reaction updates on clients; invincibility also
	// replicates so remote machines agree about whether damage should be ignored.
	DOREPLIFETIME(UHealthComponent, CurrentHealth);
	DOREPLIFETIME(UHealthComponent, bIsInvincible);
}

float UHealthComponent::ApplyDamage(float DamageAmount, AController* InstigatedBy, AActor* DamageCauser)
{
	// Damage is accepted only on the server. Clients learn the result through
	// replicated health instead of being trusted to modify gameplay state.
	if (!GetOwner() || !GetOwner()->HasAuthority() || bIsDead || bIsInvincible || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	// Clamp prevents overheal/negative health, while ActualDamage reports the real
	// amount applied after armor, invincibility, or low remaining health rules.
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
	// Invincibility is authority-owned for the same reason as health: gameplay
	// protection should not be decided by a remote client.
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		bIsInvincible = bNewInvincible;
	}
}

void UHealthComponent::OnRep_CurrentHealth(float OldHealth)
{
	// Broadcast a single health-change signal for both UI and gameplay listeners.
	OnHealthChanged.Broadcast(this, CurrentHealth, CurrentHealth - OldHealth);

	if (CurrentHealth <= 0.f && !bIsDead)
	{
		// Death fires once per component lifetime even if multiple replication
		// updates arrive after health has already reached zero.
		bIsDead = true;
		OnDeath.Broadcast();
	}
}
