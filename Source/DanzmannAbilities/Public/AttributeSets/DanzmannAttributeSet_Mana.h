// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "AbilitySystemComponent.h"
#include "DanzmannAttributeSet.h"
#include "CoreMinimal.h"

#include "DanzmannAttributeSet_Mana.generated.h"

/**
 * This Attribute Set contains Attributes related to Mana.
 * 
 * Contains:
 * - Mana: How much Mana the Actor has at this moment.
 * - Maximum Mana: The maximum amount of Mana the Actor can have.
 */
UCLASS()
class DANZMANNABILITIES_API UDanzmannAttributeSet_Mana : public UDanzmannAttributeSet
{
	GENERATED_BODY()

	public:
		/**
		 * @see more info in UObject.h.
		 */
		virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
		
		/**
		 * Clamp a given Attribute to a min/max value before actually applying it.
		 * For example, if Mana changes, ensure it doesn't exceed MaxMana, or
		 * ensure it's not a negative value.
		 * @see more info in AttributeSet.h.
		 */
		virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

		/**
		 * Attribute to hold value for Mana.
		 */
		UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "Danzmann|Abilities")
		FGameplayAttributeData Mana = -1.0f;
		ATTRIBUTE_ACCESSORS_BASIC(ThisClass, Mana)

		/**
		 * Attribute to hold value for Max Mana. 
		 */
		UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "Danzmann|Abilities")
		FGameplayAttributeData MaxMana = -1.0f;
		ATTRIBUTE_ACCESSORS_BASIC(ThisClass, MaxMana)

	protected:
		/**
		 * OnRep function to be called when Mana is updated.
		 * @param OldMana Previous value of Mana.
		 */
		UFUNCTION()
		void OnRep_Mana(const FGameplayAttributeData& OldMana);

		/**
		 * OnRep function to be called when MaxMana is updated.
		 * @param OldMaxMana Previous value of MaxMana.
		 */
		UFUNCTION()
		void OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana);
};
