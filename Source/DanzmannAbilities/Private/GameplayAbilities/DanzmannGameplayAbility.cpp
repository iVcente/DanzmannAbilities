// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "GameplayAbilities/DanzmannGameplayAbility.h"

#include "GameplayEffects/DanzmannGameplayEffect_Cooldown.h"
#include "GameplayTags/DanzmannGameplayTags_GameplayParameters.h"

UDanzmannGameplayAbility::UDanzmannGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	CooldownGameplayEffectClass = UDanzmannGameplayEffect_Cooldown::StaticClass();
}

#pragma region Cooldown

	const FGameplayTagContainer* UDanzmannGameplayAbility::GetCooldownTags() const
	{
		return &CooldownGameplayTags;
	}

	void UDanzmannGameplayAbility::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
	{
		if (const UGameplayEffect* CooldownGameplayEffect = GetCooldownGameplayEffect())
		{
			const FGameplayEffectSpecHandle GameplayEffectSpecHandle = MakeOutgoingGameplayEffectSpec(CooldownGameplayEffect->GetClass(), GetAbilityLevel());
		
			GameplayEffectSpecHandle.Data.Get()->DynamicGrantedTags.AppendTags(CooldownGameplayTags);
			const float CooldownDurationValue = CooldownDuration.GetValueAtLevel(GetAbilityLevel());
			GameplayEffectSpecHandle.Data.Get()->SetSetByCallerMagnitude(Danzmann::GameplayTags::GameplayParameter_CooldownDuration, CooldownDurationValue);
		
			ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, GameplayEffectSpecHandle);
		}
	}

#pragma endregion Cooldown
