// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "Abilities/GameplayAbility.h"
#include "CoreMinimal.h"

#include "DanzmannGameplayAbility.generated.h"

/**
 * Base class for all Gameplay Abilities.
 */
UCLASS()
class DANZMANNABILITIES_API UDanzmannGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()
	
	public:
		UDanzmannGameplayAbility();

	#pragma region Cooldown
	
		public:
			/**
			 * @see more info in GameplayAbility.h.
			 */
			virtual const FGameplayTagContainer* GetCooldownTags() const override;

			/**
			 * @see more info in GameplayAbility.h.
			 */
			virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;

		protected:
			/**
			 * Cooldown duration for the Gameplay Ability.
			 */
			UPROPERTY(EditDefaultsOnly, Category = "Cooldown", Meta = (ClampMin = 0.0f, UIMin = 0.0f, Units = "s"))
			FScalableFloat CooldownDuration = 0.0f;

			/**
			 * Cooldown Gameplay Tags for the Gameplay Ability.
			 */
			UPROPERTY(EditDefaultsOnly, Category = "Cooldown")
			FGameplayTagContainer CooldownGameplayTags;

	#pragma endregion Cooldown
};
