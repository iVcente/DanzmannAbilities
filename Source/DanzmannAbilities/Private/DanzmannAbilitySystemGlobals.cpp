// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "DanzmannAbilitySystemGlobals.h"

#include "AbilitySystemComponent.h"
#include "AttributeSets/DanzmannAttributeSet.h"
#include "GameFramework/PlayerState.h"

void UDanzmannAbilitySystemGlobals::ReloadAttributeSetInitterData()
{
	ReloadAttributeDefaults();
}

UAbilitySystemComponent* UDanzmannAbilitySystemGlobals::GetAbilitySystemComponentFromPawnOrPlayerState(const APawn* Pawn)
{
	if (!IsValid(Pawn))
	{
		return nullptr;
	}

	// Try to get Ability System Component from Pawn
	if (UAbilitySystemComponent* PawnAbilitySystem = GetAbilitySystemComponentFromActor(Pawn); IsValid(PawnAbilitySystem))
	{
		return PawnAbilitySystem;
	}

	// Try to get Ability System Component from Player State
	if (UAbilitySystemComponent* PlayerStateAbilitySystem = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn->GetPlayerState()); IsValid(PlayerStateAbilitySystem))
	{
		return PlayerStateAbilitySystem;
	}

	return nullptr;
}

void UDanzmannAbilitySystemGlobals::AllocAttributeSetInitter()
{
	GlobalAttributeSetInitter = MakeShared<FDanzmannAttributeSetInitter>();
}
