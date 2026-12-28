// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "AttributeSets/DanzmannAttributeSet_Mana.h"

#include "MathUtil.h"
#include "Net/UnrealNetwork.h"

void UDanzmannAttributeSet_Mana::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	// Params.bIsPushBased = true; // Push Model
	Params.Condition = COND_None;

	// Replicated to all
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, Mana, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MaxMana, Params);
}

void UDanzmannAttributeSet_Mana::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	if (Attribute == GetManaAttribute() && GetMaxMana() > 0.0f)
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
	}
	else if (Attribute == GetMaxManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, TMathUtilConstants<float>::MaxReal);
	}
	
	Super::PreAttributeChange(Attribute, NewValue);
}

void UDanzmannAttributeSet_Mana::OnRep_Mana(const FGameplayAttributeData& OldMana)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Mana, OldMana);
}

void UDanzmannAttributeSet_Mana::OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxMana, OldMaxMana);
}
