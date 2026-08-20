// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HitboxComponent.generated.h"

/**
 * Server-only, socket-to-socket sweep trace for melee weapons. Deliberately not a
 * simple overlap volume: while active it sweeps a small sphere from each socket's
 * previous-frame position to its current-frame position every tick, which catches
 * fast swings that would tunnel through a target in a single-frame overlap check.
 * Only ticks while a swing is active (enabled by ActivateHitbox / disabled by
 * DeactivateHitbox) to avoid paying tick cost outside attack windows.
 */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class RIPOSTE_API UHitboxComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHitboxComponent();

	/** Socket on the owning weapon's mesh marking one end of the blade. */
	UPROPERTY(EditDefaultsOnly, Category="Hitbox")
	FName TraceStartSocket = "Socket_BladeBase";

	/** Socket on the owning weapon's mesh marking the other end of the blade. */
	UPROPERTY(EditDefaultsOnly, Category="Hitbox")
	FName TraceEndSocket = "Socket_BladeTip";

	UPROPERTY(EditDefaultsOnly, Category="Hitbox")
	float TraceRadius = 6.f;

	/** Set this to a dedicated custom Object/Trace channel in Project Settings > Collision (see notes). */
	UPROPERTY(EditDefaultsOnly, Category="Hitbox")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_GameTraceChannel1;

	/** Opens the hitbox for one swing. Damage dealt to whatever it hits until DeactivateHitbox(). No-op off authority. */
	void ActivateHitbox(float InDamage);

	void DeactivateHitbox();

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void PerformTrace();
	void SweepSegment(const FVector& From, const FVector& To, const FVector& SwingDirection, class AWeaponBase* Weapon);

	bool bHitboxActive = false;
	float PendingDamage = 0.f;

	FVector PrevStartLocation = FVector::ZeroVector;
	FVector PrevEndLocation = FVector::ZeroVector;

	/** Prevents one swing from hitting the same actor multiple times across several trace ticks. */
	UPROPERTY()
	TSet<TObjectPtr<AActor>> AlreadyHitActors;
};
