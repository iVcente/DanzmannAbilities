// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "AttributeSets/DanzmannAttributeSet_Health.h"

#include "GameplayEffectExtension.h"
#include "GameplayTags/DanzmannGameplayTags_GameplayCues.h"
#include "MathUtil.h"
#include "Net/UnrealNetwork.h"

void UDanzmannAttributeSet_Health::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	// Params.bIsPushBased = true; // Push Model
	Params.Condition = COND_None;

	// Replicated to all
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, Health, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MaxHealth, Params);
}

void UDanzmannAttributeSet_Health::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	if (Attribute == GetHealthAttribute() && GetMaxHealth() > 0.0f)
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, TMathUtilConstants<float>::MaxReal);
	}
	
	Super::PreAttributeChange(Attribute, NewValue);
}

void UDanzmannAttributeSet_Health::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	/*
	 * Example:
	 * if (Attribute == GetMaxHealthAttribute())
	 * {
	 *     GetOwningAbilitySystemComponent()->ApplyModToAttribute(GetHealthAttribute(), EGameplayModOp::Override, NewValue);
	 * }
	 */
}

void UDanzmannAttributeSet_Health::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	
	if (Data.EvaluatedData.Attribute == GetDamageAttribute())
	{
		ApplyDamageMetaAttribute(Data);
	}

}

void UDanzmannAttributeSet_Health::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Health, OldHealth);
}

void UDanzmannAttributeSet_Health::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHealth, OldMaxHealth);
}

void UDanzmannAttributeSet_Health::ApplyDamageMetaAttribute(const FGameplayEffectModCallbackData& Data)
{
	// Convert into -Health and then clamp
	const float DamageValue = GetDamage();
	const float OldHealthValue = GetHealth();
	const float MaxHealthValue = GetMaxHealth();
	const float NewHealthValue = FMath::Clamp(OldHealthValue - DamageValue, 0.0f, MaxHealthValue);
	
	// Execute Gameplay Cue "Damage Caused"
    if (UAbilitySystemComponent* OwningAbilitySystemComponent = GetOwningAbilitySystemComponent(); IsValid(OwningAbilitySystemComponent))
    {
    	FGameplayCueParameters DamageCausedParams;
    	DamageCausedParams.NormalizedMagnitude = 1.0f;
    	DamageCausedParams.RawMagnitude = DamageValue;
    	DamageCausedParams.EffectContext = Data.EffectSpec.GetEffectContext();
    	OwningAbilitySystemComponent->ExecuteGameplayCue(Danzmann::GameplayTags::GameplayCue_DamageCaused, DamageCausedParams);
    }
	 
	if (OldHealthValue != NewHealthValue)
	{
		// Set the new Health after clamping to min/max
		SetHealth(NewHealthValue);

		// Execute Gameplay Cue "Damage Applied"
		if (UAbilitySystemComponent* OwningAbilitySystemComponent = GetOwningAbilitySystemComponent(); IsValid(OwningAbilitySystemComponent))
		{
			// Broadcast an "actual Damage applied" -- it respects min and max Health -- Gameplay Cue on the owning Actor.
			// Triggered on server, executes on all clients
			const float DamageNumber = OldHealthValue - NewHealthValue;

			FGameplayCueParameters DamageAppliedParams;
			DamageAppliedParams.NormalizedMagnitude = 1.0f;
			DamageAppliedParams.RawMagnitude = DamageNumber;
			DamageAppliedParams.EffectContext = Data.EffectSpec.GetEffectContext();
			OwningAbilitySystemComponent->ExecuteGameplayCue(Danzmann::GameplayTags::GameplayCue_DamageApplied, DamageAppliedParams);
		}

		if (!bHasDepleted && NewHealthValue <= 0.0f)
		{
			bHasDepleted = true;
			AActor* OwnerActor = GetOwningActor();
			AActor* InstigatorActor = Data.EffectSpec.GetEffectContext().GetInstigator();
			OnHealthDepleted.Broadcast(OwnerActor, InstigatorActor);
		}
	}

	// Clear the meta attribute that temporarily held Damage
	SetDamage(0.0f);
}
