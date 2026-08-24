// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Riposte/Characters/GameCharacterBase.h"
#include "TrainingDummyCharacter.generated.h"

/**
 * Minimal concrete target for testing hit detection/damage in isolation, before
 * the combo, dodge, or AI layers exist. No WeaponClass assigned, so it never
 * spawns a weapon and only ever receives damage, never deals it.
 */
UCLASS()
class RIPOSTE_API ATrainingDummyCharacter : public AGameCharacterBase
{
	GENERATED_BODY()
};
