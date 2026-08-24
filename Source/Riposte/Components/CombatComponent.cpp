// Copyright Epic Games, Inc. All Rights Reserved.

#include "Riposte/Components/CombatComponent.h"
#include "Riposte/Characters/GameCharacterBase.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Net/UnrealNetwork.h"

UCombatComponent::UCombatComponent()
{
	// Combat is event-driven by input and montage callbacks, so there is no reason
	// to tick this component every frame.
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	// Cache the typed owner once so every combat path can stay explicit about the
	// expected owner type instead of repeatedly casting generic actors.
	OwnerCharacter = Cast<AGameCharacterBase>(GetOwner());
}

void UCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// Replicating only the state keeps the network surface small. Animation playback
	// is sent as an event through the multicast RPC when an attack begins.
	DOREPLIFETIME(UCombatComponent, CombatState);
}

void UCombatComponent::TryLightAttack()
{
	// Cheap client-side gate: only meaningful for a locally-authoritative owner
	// (listen server host controlling their own pawn). Remote clients' CombatState
	// stays whatever it last replicated to; the server re-validates regardless, so
	// this never causes a correctness issue, only saves a few redundant RPCs.
	if (CombatState != ECombatState::Idle || !OwnerCharacter)
	{
		return;
	}

	// All attack requests enter through the server RPC. On a client this crosses
	// the network; on the listen server host it resolves locally through the same path.
	Server_RequestLightAttack();
}

void UCombatComponent::Server_RequestLightAttack_Implementation()
{
	if (CombatState != ECombatState::Idle || !LightAttackMontage || !OwnerCharacter)
	{
		return;
	}

	// The server owns attack state and tells every proxy to play the same montage.
	CombatState = ECombatState::Attacking;
	Multicast_PlayAttackMontage(LightAttackMontage);
}

void UCombatComponent::Multicast_PlayAttackMontage_Implementation(UAnimMontage* Montage)
{
	// Multicast makes every copy of the character play the montage: server for
	// authoritative hit detection, clients for visuals and future local effects.
	if (!OwnerCharacter || !Montage)
	{
		return;
	}

	// The montage must be played on the mesh anim instance because the component
	// itself has no animation graph.
	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh() ? OwnerCharacter->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}

	AnimInstance->Montage_Play(Montage);

	// Each machine binds locally because montage delegates are not replicated state.
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &UCombatComponent::OnAttackMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, Montage);
}

void UCombatComponent::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// Server is the sole owner of CombatState; this callback also fires on every
	// client's own copy of the montage (each machine played it via the multicast
	// above) but only the authoritative instance is allowed to mutate state.
	if (OwnerCharacter && OwnerCharacter->HasAuthority())
	{
		CombatState = ECombatState::Idle;
	}
}
