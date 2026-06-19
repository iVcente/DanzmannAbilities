// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "AbilitySystemComponent.h"
#include "CoreMinimal.h"
#include "DanzmannInputBinderInterface.h"
#include "GameplayBundles/DanzmannGameplayBundle.h"

#include "DanzmannAbilitySystemComponent.generated.h"

class UDanzmannEnhancedInputComponent;
class UDanzmannGameplayBundle;
class UDanzmannInputProfile;

/**
 * A class that expands the Ability System Component.
 * It aims to be used with Gameplay Bundles. These can be granted during initialization,
 * or at any other moment. They contain data such as: Gameplay Abilities, Gameplay Effects,
 * Attribute Sets, replicated loose Gameplay Tags, and more.
 * 
 * Attributes values can be overriden with Gameplay Bundles data. Otherwise,
 * they are initialized through Attribute Set Initter. Check DanzmannAttributeSet.h for more info.
 */
UCLASS(Blueprintable, ClassGroup = "Danzmann", HideCategories = ("Activation", "AssetUserData", "AttributeTest", "ComponentTick", "ComponentReplication", "Cooking", "Navigation", "Replication", "Skills"), Meta = (BlueprintSpawnableComponent))
class DANZMANNABILITIES_API UDanzmannAbilitySystemComponent : public UAbilitySystemComponent, public IDanzmannInputBinderInterface
{
	GENERATED_BODY()

	public:
		UDanzmannAbilitySystemComponent();
		
		friend class UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization;
		friend class UDanzmannGameplayBundle;
		
		/**
		 * @note see more info in Object.h.
		 */
		virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	#pragma region Initialization
	
		public:
			/**
			 * Initialize Danzmann Ability System Component. This should be
			 * called on both the server and client.
			 * @param Owner The Actor that logically owns this component. What
		     * persistently represents the player, bot or entity.
			 * @param Avatar What physical Actor in the world we are acting on and
			 * represents it.
			 * @note Usually, you'd set the possessed Pawn as both the Owner and Avatar,
			 * or even the Player State as the Owner so persistence is kept across multiple
			 * possessed Pawns.
			 */
			UFUNCTION(BlueprintCallable)
			virtual void Initialize(AActor* Owner, AActor* Avatar);
		
			/**
			 * Whether the Component has been already initialized.
			 * @return Danzmann Ability System Component initialization state.
			 */
			UFUNCTION(BlueprintPure)
			bool IsInitialized() const
			{
				return bInitialized;
			}

			/**
			 * Notify about Danzmann Ability System Component initialization.
			 * In case Component has already been initialized, trigger callback right away.
			 * Otherwise, wait until initialization.
			 * @param Delegate Callback to notify initialization.
			 * @note C++ version. For BP, use WaitAbilitySystemComponentInitialization().
			 */
			void OnInitialization(FSimpleMulticastDelegate::FDelegate&& Delegate);

		private:
			/**
			 * Delegate to internally notify about Danzmann Ability System Component initialization.
			 */
			FSimpleMulticastDelegate OnInitializedDelegate;
	
			/**
			 * Whether the Danzmann Ability System Component has been already initialized on the server.
			 */
			UPROPERTY(ReplicatedUsing = OnRep_bInitialized)
			bool bInitialized = false;
	
			/**
			 * OnRep function to notify initialization.
			 * @param PreviousValue Previous value of bInitialized.
			 */
			UFUNCTION()
			void OnRep_bInitialized(const bool PreviousValue) const
			{
				if (bInitialized)
				{
					OnInitializedDelegate.Broadcast();
				}
			}

	#pragma endregion Initialization

	#pragma region Input
		
		public:
			/**
			 * @see more info in AbilitySystemComponent.h.
			 */
			virtual void AbilitySpecInputPressed(FGameplayAbilitySpec& Spec) override;
		
			/**
			 * @see more info in AbilitySystemComponent.h.
			 */
			virtual void AbilitySpecInputReleased(FGameplayAbilitySpec& Spec) override;

		private:
			/**
			 * Callback to when an input bound to a Gameplay Ability been pressed.
			 * @param InputGameplayTag Gameplay Tag corresponding to Gameplay Ability input pressed.
			 */
			void OnGameplayAbilityInputPressed(FGameplayTag InputGameplayTag);

			/**
			 * Callback to when an input bound to a Gameplay Ability been released.
			 * @param InputGameplayTag Gameplay Tag corresponding to Gameplay Ability input released.
			 */
			void OnGameplayAbilityInputReleased(FGameplayTag InputGameplayTag);

	#pragma endregion Input

	#pragma region IDanzmannInputBinderInterface

		public:
			/**
			 * @see more info in DanzmannInputBinderInterface.h.
			 */
			virtual void BindInputActions(UDanzmannEnhancedInputComponent* EnhancedInputComponent, const UDanzmannInputProfile* InputProfile) override;

	#pragma endregion IDanzmannInputBinderInterface

	#pragma region GameplayBundle

		public:
			/**
			 * Grant a Gameplay Bundle to this Ability System Component and
			 * store its granted handles.
			 * @param GameplayBundleToGrant Gameplay Bundle to grant.
			 */
			void GrantGameplayBundle(const UDanzmannGameplayBundle* GameplayBundleToGrant);

			/**
			 * Remove a Gameplay Bundle and its granted handles.
			 * @param GameplayBundleAssetId Primary Asset Id of the Gameplay Bundle asset to revoke.
			 */
			void RevokeGameplayBundle(const FPrimaryAssetId& GameplayBundleAssetId);

			/**
			 * Revoke all Gameplay Bundles and their granted handles.
			 */
			void RevokeAllGrantedGameplayBundles();

		private:
			/**
			 * Granted handles by Gameplay Bundles, keyed by FPrimaryAssetId so the identifier
			 * vocabulary matches Experiences and PawnData.
			 */
			TMap<FPrimaryAssetId, FDanzmannGameplayBundle_GrantedHandles> GameplayBundlesGrantedHandles;

	#pragma endregion GameplayBundle
		
	#pragma region Attributes

		public:
			/**
			 * Update Attributes values using Attribute Set Initter.
			 * @note Current level of the Danzmann Ability System Component
			 * is taken into account.
			 * @note Should be called only on the server.
			 */
			UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
			void UpdateAttributesValues();
		
		private:
			/**
			 * Whether Attributes values have already been updated once.
			 */ 
			bool bAttributesValuesAlreadyUpdatedOnce = false; 

	#pragma endregion Attributes
		
	#pragma region Level

		public:
			/**
			 * Set a new level for the Danzmann Ability System Component.
			 * @param NewLevel New level for this Danzmann Ability System Component instance.
			 * @param bUpdateAttributes Whether Attributes should be updated automatically
			 * as well through Attribute Set Initter according to new Level.
			 * @note Should be called only on the server.
			 */
			UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
			void SetLevel(const int32 NewLevel = 1, const bool bUpdateAttributes = true);

			/**
			 * Get the current level of the Danzmann Ability System Component.
			 * @return Current level for this Danzmann Ability System Component instance.
			 */
			UFUNCTION(BlueprintPure)
			int32 GetLevel() const
			{
				return Level;
			}

		protected:
			/**
			 * OnRep function to notify Level changes.
			 * @param OldLevel Previous value of Level.
			 */
			UFUNCTION()
			void OnRep_Level(const int32 OldLevel);
		
			/**
		 	 * The Level of the Danzmann Ability System Component.
		     * This is used primarily to update Attributes status
		     * following the Curve Tables from Attribute Set Initter.
			 */
			UPROPERTY(ReplicatedUsing = OnRep_Level)
			int32 Level = 1;

	#pragma endregion Level
		
	#pragma region Group
		
		public:
			/**
			 * Get the Group this Danzmann Ability System Component
			 * belongs to.
			 * @return Danzmann Ability System Component's Group.
			 */
			UFUNCTION(BlueprintPure)
			FName GetGroup() const
			{
				return Group;
			}
	
		protected:
			/**
			 * Group this Danzmann Ability System Component
		     * belongs to. Used by Attribute Set Initter.
			 */
			UPROPERTY(Replicated)
			FName Group = NAME_None;

	#pragma endregion Group
};
