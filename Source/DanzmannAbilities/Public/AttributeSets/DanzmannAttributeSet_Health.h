// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "AbilitySystemComponent.h"
#include "DanzmannAttributeSet.h"
#include "CoreMinimal.h"

#include "DanzmannAttributeSet_Health.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FDanzmannOnHealthDepleted, AActor* /*Owner*/, AActor* /*Instigator*/);

/**
 * This Attribute Set contains Attributes related to Health. Any Actor that takes damage will need this Attribute Set.
 * 
 * Contains:
 * - Health: How much Health the Actor has at this moment.
 * - Maximum Health: The maximum amount of Health the Actor can have.
 * - Health Regeneration: How much Health is gained per period of Regeneration. // TODO
 * 
 * - Damage: A Meta Attribute that negatively changes the value of Health.
 * - Healing: A Meta Attribute that positively changes the value of Health. // TODO
 * 
 * Health shouldn't be modified directly from Gameplay Effects.
 */
UCLASS()
class DANZMANNABILITIES_API UDanzmannAttributeSet_Health : public UDanzmannAttributeSet
{
	GENERATED_BODY()

	public:
		/**
		 * @see more info in UObject.h.
		 */
		virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

		/**
		 * Clamp a given Attribute to a min/max value before actually applying it.
		 * For example, if Health changes, ensure it doesn't exceed MaxHealth, or
		 * ensure it's not a negative value.
		 * @see more info in AttributeSet.h.
		 */
		virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

		/**
		 * Clamp Attributes after changing min/max values of a given Attribute.
		 * For example, if MaxHealth changes, update Health to the same value.
		 * @see more info in AttributeSet.h.
		 */
		virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
		
		/**
		 * Check whether the executed GE set a Damage value. If so, use it to
		 * update current Health, and then reset Damage to 0. If you have a
		 * mechanic where damage goes to shields before affecting health, here's
		 * a great place to implement it.
		 * @see more info in AttributeSet.h.
		 */
		virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

		/**
		 * Attribute to hold value for Health.
		 */
		UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Danzmann|Abilities", Meta = (HideFromModifiers))
		FGameplayAttributeData Health = -1.0f;
		ATTRIBUTE_ACCESSORS_BASIC(ThisClass, Health)

		/**
		 * Attribute to hold value for Max Health. 
		 */
		UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Danzmann|Abilities")
		FGameplayAttributeData MaxHealth = -1.0f;
		ATTRIBUTE_ACCESSORS_BASIC(ThisClass, MaxHealth)
		
		/**
		 * Damage value calculated during a Gameplay Effect. Meta Attribute.
		 */
		UPROPERTY(VisibleAnywhere)
		FGameplayAttributeData Damage = 0.0f;
		ATTRIBUTE_ACCESSORS_BASIC(ThisClass, Damage);

		/**
		 * Broadcast on the authoritative side the first time Health reaches zero. Listeners should
		 * trigger death side-effects (disable AI, play montage, spawn cues, destroy actor). Reset
		 * is not supported -- the flag is one-shot per attribute-set lifetime.
		 */
		FDanzmannOnHealthDepleted OnHealthDepleted;

	protected:
		/**
		 * OnRep function to be called when Health is updated.
		 * @param OldHealth Previous value of Health.
		 */
		UFUNCTION()
		void OnRep_Health(const FGameplayAttributeData& OldHealth);

		/**
		 * OnRep function to be called when MaxHealth is updated.
		 * @param OldMaxHealth Previous value of MaxHealth.
		 */
		UFUNCTION()
		void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);
		
	private:
		/**
		 * Apply Damage Meta Attribute.
		 * @param Data Gameplay Effect data.
		 */
		void ApplyDamageMetaAttribute(const FGameplayEffectModCallbackData& Data);

		/**
		 * Latches once OnHealthDepleted has fired so duplicate damage events don't re-broadcast death.
		 */
		bool bHasDepleted = false;
};
