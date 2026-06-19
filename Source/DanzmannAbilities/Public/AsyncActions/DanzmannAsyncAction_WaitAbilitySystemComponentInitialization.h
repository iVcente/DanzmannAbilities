// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/CancellableAsyncAction.h"

#include "DanzmannAsyncAction_WaitAbilitySystemComponentInitialization.generated.h"

class UDanzmannAbilitySystemComponent;

/**
 * Async Action to notify Danzmann Ability System Component initialization.
 */
UCLASS(MinimalAPI)
class UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization final : public UCancellableAsyncAction
{
	GENERATED_BODY()

	public:
		/**
		 * Wait for Ability System Component initialization. If it's already initialized,
		 * trigger immediately.
		 * @param DanzmannAbilitySystemComponent Danzmann Ability System Component to listen for its initialization.
		 * @return Async Action.
		 */
		UFUNCTION(BlueprintCallable, DisplayName = "Wait Ability System Component Initialization", Category = "Danzmann|Abilities", Meta = (BlueprintInternalUseOnly = true))
		static UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization* WaitAbilitySystemComponentInitialization(UDanzmannAbilitySystemComponent* DanzmannAbilitySystemComponent);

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
			DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInitialization);
					
			/**
			 * Execution pin to notify Danzmann Ability System Component initialization.
			 */
			UPROPERTY(BlueprintAssignable)
			FOnInitialization OnInitialization;
			
	#pragma endregion Pins

	private:
		/**
		 * Reference to Danzmann Ability System Component to watch for its initialization.
		 */
		UPROPERTY()
		TObjectPtr<UDanzmannAbilitySystemComponent> DanzmannAbilitySystemComponent = nullptr;

		/**
		 * Delegate handle
		 */
		FDelegateHandle DelegateHandle;
};
