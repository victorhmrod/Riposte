// Copyright Epic Games, Inc. All Rights Reserved.

#include "Riposte/Components/HitboxComponent.h"
#include "Riposte/Weapons/WeaponBase.h"
#include "Riposte/Characters/GameCharacterBase.h"
#include "Kismet/GameplayStatics.h"

UHitboxComponent::UHitboxComponent()
{
	// The hitbox ticks only during active attack windows. Tick support is enabled
	// here, but BeginPlay disables it until an anim notify opens the window.
	PrimaryComponentTick.bCanEverTick = true;
}

void UHitboxComponent::BeginPlay()
{
	Super::BeginPlay();

	// Idle weapons should be completely free: no ticking and no collision checks.
	SetComponentTickEnabled(false);
}

void UHitboxComponent::ActivateHitbox(float InDamage)
{
	// Only the authoritative weapon performs sweeps. Clients can play animation and
	// effects, but the server is the only machine allowed to confirm hits.
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	// The component is meant to live on a weapon because it needs weapon sockets
	// to build a moving trace from blade start to blade end.
	const AWeaponBase* Weapon = Cast<AWeaponBase>(GetOwner());
	if (!Weapon || !Weapon->WeaponMesh)
	{
		return;
	}

	PendingDamage = InDamage;

	// Reset per-swing hit memory so a target can be hit again by the next attack,
	// but not repeatedly by every trace frame in the same active window.
	AlreadyHitActors.Reset();
	bHitboxActive = true;

	// Seed previous positions so the first tick sweeps from the activation pose.
	PrevStartLocation = Weapon->WeaponMesh->GetSocketLocation(TraceStartSocket);
	PrevEndLocation = Weapon->WeaponMesh->GetSocketLocation(TraceEndSocket);

	SetComponentTickEnabled(true);
}

void UHitboxComponent::DeactivateHitbox()
{
	// Closing the window immediately stops sweeps; the next activation will rebuild
	// its previous socket positions and hit list from scratch.
	bHitboxActive = false;
	SetComponentTickEnabled(false);
}

void UHitboxComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// During an attack window the weapon traces every frame so fast swings do not
	// skip through targets between animation poses.
	if (bHitboxActive)
	{
		PerformTrace();
	}
}

void UHitboxComponent::PerformTrace()
{
	AWeaponBase* Weapon = Cast<AWeaponBase>(GetOwner());
	if (!Weapon || !Weapon->WeaponMesh)
	{
		return;
	}

	const FVector CurrentStart = Weapon->WeaponMesh->GetSocketLocation(TraceStartSocket);
	const FVector CurrentEnd = Weapon->WeaponMesh->GetSocketLocation(TraceEndSocket);

	// Direction follows the blade from start socket to end socket, giving damage
	// receivers useful impact direction for animation, hit stop, or knockback.
	const FVector SwingDirection = (CurrentEnd - CurrentStart).GetSafeNormal();

	// Sweep both endpoints' paths this frame. Approximates the blade's swept volume
	// without needing a capsule-along-a-moving-line primitive (UE has no such trace).
	SweepSegment(PrevStartLocation, CurrentStart, SwingDirection, Weapon);
	SweepSegment(PrevEndLocation, CurrentEnd, SwingDirection, Weapon);

	PrevStartLocation = CurrentStart;
	PrevEndLocation = CurrentEnd;
}

void UHitboxComponent::SweepSegment(const FVector& From, const FVector& To, const FVector& SwingDirection, AWeaponBase* Weapon)
{
	// Each sphere sweep covers how far one blade endpoint moved this frame.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponHitboxSweep), false);

	// Ignore the weapon actor itself because it owns the mesh/socket data that
	// produces the trace.
	Params.AddIgnoredActor(Weapon);
	if (Weapon->OwningCharacter)
	{
		// Never let a weapon hit the character currently wielding it.
		Params.AddIgnoredActor(Weapon->OwningCharacter);
	}

	TArray<FHitResult> Hits;

	// Sphere sweeps give the hitbox thickness, making the weapon more forgiving
	// than a mathematical line while still following the animated blade.
	GetWorld()->SweepMultiByChannel(Hits, From, To, FQuat::Identity, TraceChannel, FCollisionShape::MakeSphere(TraceRadius), Params);

	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || AlreadyHitActors.Contains(HitActor))
		{
			continue;
		}

		// Record before applying damage so any damage-side callbacks cannot cause
		// recursive or duplicate hits during this same swing window.
		AlreadyHitActors.Add(HitActor);

		// Point damage keeps the impact data available for reactions such as hit sparks or knockback.
		AController* InstigatorController = Weapon->OwningCharacter ? Weapon->OwningCharacter->GetController() : nullptr;
		UGameplayStatics::ApplyPointDamage(HitActor, PendingDamage, SwingDirection, Hit, InstigatorController, Weapon, UDamageType::StaticClass());
	}
}
