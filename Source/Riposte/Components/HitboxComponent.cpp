// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/HitboxComponent.h"
#include "Weapons/WeaponBase.h"
#include "Characters/GameCharacterBase.h"
#include "Kismet/GameplayStatics.h"

UHitboxComponent::UHitboxComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHitboxComponent::BeginPlay()
{
	Super::BeginPlay();
	SetComponentTickEnabled(false);
}

void UHitboxComponent::ActivateHitbox(float InDamage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const AWeaponBase* Weapon = Cast<AWeaponBase>(GetOwner());
	if (!Weapon || !Weapon->WeaponMesh)
	{
		return;
	}

	PendingDamage = InDamage;
	AlreadyHitActors.Reset();
	bHitboxActive = true;

	PrevStartLocation = Weapon->WeaponMesh->GetSocketLocation(TraceStartSocket);
	PrevEndLocation = Weapon->WeaponMesh->GetSocketLocation(TraceEndSocket);

	SetComponentTickEnabled(true);
}

void UHitboxComponent::DeactivateHitbox()
{
	bHitboxActive = false;
	SetComponentTickEnabled(false);
}

void UHitboxComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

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
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponHitboxSweep), false);
	Params.AddIgnoredActor(Weapon);
	if (Weapon->OwningCharacter)
	{
		Params.AddIgnoredActor(Weapon->OwningCharacter);
	}

	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByChannel(Hits, From, To, FQuat::Identity, TraceChannel, FCollisionShape::MakeSphere(TraceRadius), Params);

	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || AlreadyHitActors.Contains(HitActor))
		{
			continue;
		}
		AlreadyHitActors.Add(HitActor);

		AController* InstigatorController = Weapon->OwningCharacter ? Weapon->OwningCharacter->GetController() : nullptr;
		UGameplayStatics::ApplyPointDamage(HitActor, PendingDamage, SwingDirection, Hit, InstigatorController, Weapon, UDamageType::StaticClass());
	}
}
