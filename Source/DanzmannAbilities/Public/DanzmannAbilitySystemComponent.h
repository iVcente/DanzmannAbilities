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
			 * @note Safe to repeat. Call it again after possession changes to refresh the
			 * Player Controller in the actor info. Listeners are only notified the first time.
			 */
			UFUNCTION(BlueprintCallable)
			virtual void Initialize(AActor* Owner, AActor* Avatar);
		
			/**
			 * Whether the Component has been already initialized on the server. This says that actor info is set.
			 * It doesn't say that Gameplay Bundles are granted, or that their Attribute Sets have replicated.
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
			 * @note Server only. A Gameplay Bundle that is already granted this way is ignored. Grants from
			 * GrantGameplayBundleFromSource() are separate and don't count.
			 */
			void GrantGameplayBundle(const UDanzmannGameplayBundle* GameplayBundleToGrant);

			/**
			 * Grant a Gameplay Bundle on behalf of a source, such as a weapon. Every call is a grant of its own, even when
			 * the Gameplay Bundle or the source repeats.
			 * @param GameplayBundleToGrant Gameplay Bundle to grant.
			 * @param SourceObject Object that becomes the source of the granted Gameplay Abilities and Gameplay Effects.
			 * @return ID for RevokeGameplayBundleGrant(), or INDEX_NONE if nothing was granted. IDs are never reused.
			 * @note Server only.
			 */
			[[nodiscard]] int32 GrantGameplayBundleFromSource(const UDanzmannGameplayBundle* GameplayBundleToGrant, UObject* SourceObject);

			/**
			 * Remove a Gameplay Bundle and its granted handles.
			 * @param GameplayBundleAssetId Primary Asset Id of the Gameplay Bundle asset to revoke.
			 * @note Grants from GrantGameplayBundleFromSource() stay. Revoke those by their ID.
			 */
			void RevokeGameplayBundle(const FPrimaryAssetId& GameplayBundleAssetId);

			/**
			 * Revoke exactly one grant. Cancel its active Gameplay Abilities, and leave whatever other grants still hold.
			 * @param GrantId ID from GrantGameplayBundleFromSource().
			 * @return Whether the grant existed and was revoked.
			 */
			bool RevokeGameplayBundleGrant(int32 GrantId);

			/**
			 * Revoke all Gameplay Bundles and their granted handles.
			 */
			void RevokeAllGrantedGameplayBundles();

			/**
			 * Get the Gameplay Abilities of one grant. Their specs can still be pending while Gameplay Abilities are being
			 * iterated, so find a spec before relying on it.
			 * @param GrantId ID from GrantGameplayBundleFromSource().
			 * @return Gameplay Ability Spec handles, or an empty array if the grant doesn't exist.
			 */
			[[nodiscard]] TArray<FGameplayAbilitySpecHandle> GetGrantedAbilitySpecHandles(int32 GrantId) const;

			/**
			 * Get the delegate broadcast when Gameplay Ability Specs may have changed on this machine. It is raised after a
			 * spec was given, including a delayed one, and after replication updated this Component.
			 * @return Delegate to subscribe to.
			 * @note It can be raised without a change, and while Gameplay Abilities are being iterated.
			 */
			FSimpleMulticastDelegate& OnAbilitySpecsChanged()
			{
				return OnAbilitySpecsChangedDelegate;
			}

		protected:
			/**
			 * Notify about the new Gameplay Ability Spec.
			 * @see more info in AbilitySystemComponent.h.
			 */
			virtual void OnGiveAbility(FGameplayAbilitySpec& AbilitySpec) override;

		private:
			friend struct FDanzmannGameplayBundle_GrantedHandles;

			/**
			 * Grant a Gameplay Bundle and record it under a new ID.
			 * @param GameplayBundleToGrant Gameplay Bundle to grant.
			 * @param SourceObject Object the grant belongs to, or nullptr.
			 * @return ID of the grant.
			 */
			int32 AddGameplayBundleGrant(const UDanzmannGameplayBundle* GameplayBundleToGrant, UObject* SourceObject);

			/**
			 * Check whether any recorded grant holds an Attribute Set.
			 * @param AttributeSet Attribute Set to look for.
			 * @return Whether a grant holds it.
			 */
			bool IsAttributeSetHeldByGrant(const UAttributeSet* AttributeSet) const;

			/**
			 * Check whether any recorded grant holds a Gameplay Effect.
			 * @param Handle Handle to look for.
			 * @return Whether a grant holds it.
			 */
			bool IsGameplayEffectHeldByGrant(const FActiveGameplayEffectHandle& Handle) const;

			/**
			 * Granted handles of every grant, keyed by grant ID.
			 */
			UPROPERTY(Transient)
			TMap<int32, FDanzmannGameplayBundle_GrantedHandles> GameplayBundleGrants;

			/**
			 * Grant IDs of the Gameplay Bundles granted without a source, keyed by FPrimaryAssetId so the identifier
			 * vocabulary matches Experiences and PawnData.
			 */
			TMap<FPrimaryAssetId, int32> GameplayBundleGrantIds;

			/**
			 * ID of the latest grant.
			 */
			int32 LastGameplayBundleGrantId = 0;

			/**
			 * Delegate to notify that Gameplay Ability Specs may have changed.
			 */
			FSimpleMulticastDelegate OnAbilitySpecsChangedDelegate;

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

			/**
			 * Set the initial Attributes values of newly added Attribute Sets using Attribute Set Initter, and leave every
			 * other Attribute as it is.
			 * @param AttributeSets Attribute Sets that were just added to this Ability System Component.
			 * @note An Attribute that another Attribute Set already provides keeps its value.
			 * @note Should be called only on the server.
			 */
			void InitializeAttributeSets(const TArray<UAttributeSet*>& AttributeSets);

			/**
			 * Get the delegate broadcast when Attribute Sets are added or removed on this machine. Attribute Sets can
			 * arrive on a client before or after IsInitialized() turns true, so wait for this before reading an
			 * Attribute whose set may be missing.
			 * @return Delegate to subscribe to.
			 */
			FSimpleMulticastDelegate& OnAttributeSetsChanged()
			{
				return OnAttributeSetsChangedDelegate;
			}

			/**
			 * Notify about Attribute Sets and Gameplay Ability Specs that were replicated.
			 * @see more info in Object.h.
			 */
			virtual void PostRepNotifies() override;

		private:
			/**
			 * Broadcast OnAttributeSetsChangedDelegate if the Attribute Sets differ from the last broadcast.
			 */
			void NotifyAttributeSetsChanged();

			/**
			 * Delegate to notify that Attribute Sets were added or removed.
			 */
			FSimpleMulticastDelegate OnAttributeSetsChangedDelegate;

			/**
			 * Attribute Sets present at the last broadcast. A replicated entry is null until its object arrives.
			 */
			TArray<TWeakObjectPtr<const UAttributeSet>> LastNotifiedAttributeSets;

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
