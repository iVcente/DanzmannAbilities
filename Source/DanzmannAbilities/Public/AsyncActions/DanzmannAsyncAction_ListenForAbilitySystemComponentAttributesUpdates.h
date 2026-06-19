// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "AttributeSet.h"
#include "CoreMinimal.h"
#include "Engine/CancellableAsyncAction.h"

#include "DanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates.generated.h"

class UAbilitySystemComponent;
struct FOnAttributeChangeData;

/**
 * Async Action to notify updates in Ability System Component's Attributes values.
 */
UCLASS(MinimalAPI)
class UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates final : public UCancellableAsyncAction
{
	GENERATED_BODY()
	
	public:
		/**
		 * Listen for Attributes values updates from an Ability System Component.
		 * @param AbilitySystemComponent Ability System Component to listen for Attributes updates.
		 * @param Attributes Attributes to listen for updates.
		 * @return Async Action.
		 */
		UFUNCTION(BlueprintCallable, DisplayName = "Listen for Ability System Component Attributes Updates", Category = "Danzmann|Abilities", Meta = (BlueprintInternalUseOnly = true))
		static UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates* ListenForAbilitySystemComponentAttributesUpdates(UAbilitySystemComponent* AbilitySystemComponent, const TArray<FGameplayAttribute>& Attributes);

		/**
		 * @see more info in BlueprintAsyncActionBase.h.
		 */
		virtual void Activate() override;
		
		/**
		 * @see more info in BlueprintAsyncActionBase.h.
		 */
		virtual void SetReadyToDestroy() override;
		
	#pragma region Pins
				
		private:
			/**
			 * Internal delegate to expose as node execution pin.
			 */
			DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAttributeUpdated, const FGameplayAttribute&, Attribute, const float, OldValue, const float, NewValue);
						
			/**
			 * Execution pin to notify Attribute updated values.
			 */
			UPROPERTY(BlueprintAssignable, DisplayName = "On Attribute Updated")
			FOnAttributeUpdated OnAttributeUpdatedDelegate;
				
	#pragma endregion Pins

	private:
		/**
		 * Reference to Danzmann Ability System Component to listen for Attributes updates.
		 */
		UPROPERTY()
		TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent = nullptr;
		
		/**
		 * Attributes to listen for updates.
		 */
		TArray<FGameplayAttribute> AttributesToListenForUpdates;

		/**
		 * Delegate handle
		 */
		FDelegateHandle DelegateHandle;

		/**
		 * Callback to whenever an Attribute data is updated.
		 * @param AttributeData Attribute data.
		 */
		void OnAttributeUpdated(const FOnAttributeChangeData& AttributeData) const;
};
