// Copyright (C) 2026 Dancing Man Games. All Rights Reserved.

#pragma once

#include "AbilitySystemComponent.h"
#include "CoreMinimal.h"
#include "DanzmannAttributeSet.h"
#include "DanzmannAttributeSet_Movement.generated.h"

/**
 * This Attribute Set contains Attributes related to Movement. It is read by UDanzmannMoverComponent at runtime.
 * 
 * Contains:
 * - Movement Speed Multiplier: a multiplier for Mover Component's Base Max Walk Speed.
 * - Stamina: How much Stamina the Actor has at this moment.
 * - Maximum Stamina: The maximum amount of Stamina the Actor can have.
 */
UCLASS()
class DANZMANNABILITIES_API UDanzmannAttributeSet_Movement : public UDanzmannAttributeSet
{
	GENERATED_BODY()
	
	public:
		/**
		 * @see more info in UObject.h.
		 */
		virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
		
		/**
		 * Clamp a given Attribute to a min/max value before actually applying it.
		 * For example, if Stamina changes, ensure it doesn't exceed MaxStamina, or
		 * ensure it's not a negative value.
		 * @see more info in AttributeSet.h.
		 */
		virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
		
		/**
		 * Attribute to hold value for Movement Speed Multiplier.
		 */
		UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MovementSpeedMultiplier, Category = "Danzmann|Abilities")
		FGameplayAttributeData MovementSpeedMultiplier = 1.0f;
		ATTRIBUTE_ACCESSORS_BASIC(ThisClass, MovementSpeedMultiplier)
		
		/**
		 * Attribute to hold value for Stamina.
		 */
		UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Stamina, Category = "Danzmann|Abilities")
		FGameplayAttributeData Stamina = -1.0f;
		ATTRIBUTE_ACCESSORS_BASIC(ThisClass, Stamina)

		/**
		 * Attribute to hold value for Max Stamina. 
		 */
		UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxStamina, Category = "Danzmann|Abilities")
		FGameplayAttributeData MaxStamina = -1.0f;
		ATTRIBUTE_ACCESSORS_BASIC(ThisClass, MaxStamina)
		
	protected:
		/**
		 * OnRep function to be called when MovementSpeedMultiplier is set.
		 * @param OldMovementSpeedMultiplier Previous value of MovementSpeedMultiplier.
		 */
		UFUNCTION()
		void OnRep_MovementSpeedMultiplier(const FGameplayAttributeData& OldMovementSpeedMultiplier);
		
		/**
		 * OnRep function to be called when Stamina is updated.
		 * @param OldStamina Previous value of Stamina.
		 */
		UFUNCTION()
		void OnRep_Stamina(const FGameplayAttributeData& OldStamina);

		/**
		 * OnRep function to be called when MaxStamina is updated.
		 * @param OldMaxStamina Previous value of MaxStamina.
		 */
		UFUNCTION()
		void OnRep_MaxStamina(const FGameplayAttributeData& OldMaxStamina);
};

