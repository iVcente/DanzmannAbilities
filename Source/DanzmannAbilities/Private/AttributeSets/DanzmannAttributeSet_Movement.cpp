// Copyright (C) 2026 Dancing Man Games. All Rights Reserved.

#include "AttributeSets/DanzmannAttributeSet_Movement.h"

#include "MathUtil.h"
#include "Net/UnrealNetwork.h"

void UDanzmannAttributeSet_Movement::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	FDoRepLifetimeParams Params;
	// Params.bIsPushBased = true; // Push Model
	Params.Condition = COND_None;

	// Replicated to all
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MovementSpeedMultiplier, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, Stamina, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MaxStamina, Params);
}

void UDanzmannAttributeSet_Movement::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	if (Attribute == GetStaminaAttribute() && GetMaxStamina() > 0.0f)
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxStamina());
	}
	else if (Attribute == GetMaxStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, TMathUtilConstants<float>::MaxReal);
	}
	
	Super::PreAttributeChange(Attribute, NewValue);
}

void UDanzmannAttributeSet_Movement::OnRep_MovementSpeedMultiplier(const FGameplayAttributeData& OldMovementSpeedMultiplier)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MovementSpeedMultiplier, OldMovementSpeedMultiplier);
}

void UDanzmannAttributeSet_Movement::OnRep_Stamina(const FGameplayAttributeData& OldStamina)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Stamina, OldStamina);
}

void UDanzmannAttributeSet_Movement::OnRep_MaxStamina(const FGameplayAttributeData& OldMaxStamina)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxStamina, OldMaxStamina);
}
