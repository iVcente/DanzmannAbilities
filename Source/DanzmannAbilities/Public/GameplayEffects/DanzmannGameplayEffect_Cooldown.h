// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DanzmannGameplayEffect.h"

#include "DanzmannGameplayEffect_Cooldown.generated.h"

/**
 * Generic Cooldown Gameplay Effect.
 */
UCLASS()
class DANZMANNABILITIES_API UDanzmannGameplayEffect_Cooldown : public UDanzmannGameplayEffect
{
	GENERATED_BODY()

	public:
		/**
		 * Keep one cooldown stack per target.
		 */
		UDanzmannGameplayEffect_Cooldown();

		/**
		 * @see more info in UObject.h.
		 */
		virtual void PostLoad() override;
		
		/**
		 * @see more info in UObject.h.
		 */
		virtual void PostInitProperties() override;

	private:
		/**
		 * Applies shared cooldown configuration so every subclass inherits the same duration and asset tag wiring.
		 */
		void ConfigureCooldown();
};
