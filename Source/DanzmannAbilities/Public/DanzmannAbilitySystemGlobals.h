// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemGlobals.h"

#include "DanzmannAbilitySystemGlobals.generated.h"

/**
 * Custom Ability System Globals to expand GAS default behavior.
 */
UCLASS()
class DANZMANNABILITIES_API UDanzmannAbilitySystemGlobals : public UAbilitySystemGlobals
{
	GENERATED_BODY()

	public:
		/**
		 * Reload Attribute Set Initter data. Useful to pick up any changes
	     * in the Curve Tables without needing to restart the Editor.
		 */
		void ReloadAttributeSetInitterData();

		/**
		 * Get Ability System Component from given Pawn. If not found, try to get it
		 * from Pawn's associated Player State.
		 * @param Pawn Pawn to get its Ability System Component.
		 * @return Ability System Component reference if found -- nullptr otherwise.
		 */
		static UAbilitySystemComponent* GetAbilitySystemComponentFromPawnOrPlayerState(const APawn* Pawn);

	protected:
		/**
		 * @see more info in AbilitySystemGlobals.h.
		 */
		virtual void AllocAttributeSetInitter() override;
};
