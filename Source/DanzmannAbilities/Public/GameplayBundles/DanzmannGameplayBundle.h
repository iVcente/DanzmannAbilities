// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "AttributeSet.h"
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

#include "DanzmannGameplayBundle.generated.h"

class UDanzmannAbilitySystemComponent;
class UGameplayAbility;
class UGameplayEffect;
struct FActiveGameplayEffectHandle;
struct FGameplayAbilitySpecHandle;

#pragma region GameplayEffect

	/**
	 * Data for a Gameplay Effect stored within a Gameplay Bundle.
	 */
	USTRUCT(BlueprintType)
	struct FDanzmannGameplayBundle_GameplayEffect
	{
		GENERATED_BODY()

		/**
		 * Gameplay Effect class to grant.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
		TSubclassOf<UGameplayEffect> GameplayEffectClass = nullptr;

		/**
		 * Level of the Gameplay Effect to grant.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
		float Level = 1.0f;

		#if WITH_EDITORONLY_DATA
			/**
			 * Editor Display Name to improve struct readability in the Editor.
			 * @note VisibleAnywhere (or similar) is required so the TitleProperty specifier code path can find this property.
			 * EditCondition and EditConditionHides is just to keep this property hidden to the user. 
			 */
			UPROPERTY(VisibleAnywhere, Meta = (EditCondition = false, EditConditionHides))
			FString EditorDisplayName;
		#endif

		/**
		 * Format EditorDisplayName here.
		 * @see more info in Class.h.
		 */
		void PostSerialize(const FArchive& Ar);
	};

	/**
	 * Boilerplate so PostSerialize() is called.
	 */
	template<>
	struct TStructOpsTypeTraits<FDanzmannGameplayBundle_GameplayEffect> : public TStructOpsTypeTraitsBase2<FDanzmannGameplayBundle_GameplayEffect>
	{
		enum
		{
			WithPostSerialize = true,
		};
	};

#pragma endregion GameplayEffect

#pragma region GameplayAbility

	/**
	 * Data for a Gameplay Ability stored within a Gameplay Bundle.
	 */
	USTRUCT(BlueprintType)
	struct FDanzmannGameplayBundle_GameplayAbility
	{
		GENERATED_BODY()

		/**
		 * Gameplay Ability class to grant.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
		TSubclassOf<UGameplayAbility> GameplayAbilityClass = nullptr;
		
		/**
		 * Whether this Gameplay Ability should have an input binding.
		 */
		UPROPERTY(EditAnywhere, Meta = (InlineEditConditionToggle))
		bool bEnableInputBinding = false;

		/**
		 * Input that should activate this Gameplay Ability.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Meta = (Categories = "InputAction", EditCondition = bEnableInputBinding))
		FGameplayTag InputGameplayTag;

		/**
		 * Level of the Gameplay Ability to grant.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
		int32 Level = 1;
		
		/**
		 * Whether the Gameplay Ability should be activated as soon as it's been granted.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
		bool bActivateImmediately = false;

		#if WITH_EDITORONLY_DATA
			/**
			 * Editor Display Name to improve struct readability in the Editor.
			 * @note VisibleAnywhere (or similar) is required so the TitleProperty specifier code path can find this property.
			 * EditCondition and EditConditionHides is just to keep this property hidden to the user. 
			 */
			UPROPERTY(VisibleAnywhere, Meta = (EditCondition = false, EditConditionHides))
			FString EditorDisplayName;
		#endif

		/**
		 * Format EditorDisplayName here.
		 * @see more info in Class.h.
		 */
		void PostSerialize(const FArchive& Ar);
	};

	/**
	 * Boilerplate so PostSerialize() is called.
	 */
	template<>
	struct TStructOpsTypeTraits<FDanzmannGameplayBundle_GameplayAbility> : public TStructOpsTypeTraitsBase2<FDanzmannGameplayBundle_GameplayAbility>
	{
		enum
		{
			WithPostSerialize = true,
		};
	};

#pragma endregion GameplayAbility

#pragma region GrantedHandles

	/**
	 * Data used to store Ability System Component's handles granted by the Gameplay Bundle.
	 */
	USTRUCT(BlueprintType)
	struct FDanzmannGameplayBundle_GrantedHandles
	{
		GENERATED_BODY()

		public:
			/**
			 * Store an Attribute Set in granted handles.
			 * @param AttributeSet Attribute Set to store in granted handles.
			 */
			void StoreAttributeSet(UAttributeSet* AttributeSet);
			
			/**
			 * Store a Gameplay Effect handle in granted handles.
			 * @param Handle Handle to store in granted handles.
			 */
			void StoreGameplayEffectHandle(const FActiveGameplayEffectHandle& Handle);
			
			/**
			 * Store a Gameplay Ability Spec handle in granted handles.
			 * @param Handle Handle to store in granted handles.
			 */
			void StoreGameplayAbilitySpecHandle(const FGameplayAbilitySpecHandle& Handle);
			
			/**
			 * Store Gameplay Tags in granted handles.
			 * @param ReplicatedLooseGameplayTags Gameplay Tags to store in granted handles.
			 */
			void StoreReplicatedLooseGameplayTags(const FGameplayTagContainer& ReplicatedLooseGameplayTags);

			/**
			 * Check whether this grant holds an Attribute Set.
			 * @param AttributeSet Attribute Set to look for.
			 * @return Whether the Attribute Set is part of this grant.
			 */
			bool HoldsAttributeSet(const UAttributeSet* AttributeSet) const;

			/**
			 * Check whether this grant holds a Gameplay Effect.
			 * @param Handle Handle to look for.
			 * @return Whether the Gameplay Effect is part of this grant.
			 */
			bool HoldsGameplayEffect(const FActiveGameplayEffectHandle& Handle) const;

			/**
			 * Get the handles to the granted Gameplay Abilities.
			 * @return Gameplay Ability Spec handles of this grant.
			 */
			const TArray<FGameplayAbilitySpecHandle>& GetGameplayAbilitySpecHandles() const
			{
				return GameplayAbilitySpecHandles;
			}

			/**
			 * Take away all granted handles from the Ability System Component
			 * they were previously granted to. Cancel active Gameplay Abilities first, and leave Attribute Sets and
			 * stacked Gameplay Effects that another grant still holds.
			 * @note Remove this grant from the Ability System Component's records first, or it counts as its own other
			 * holder.
			 */
			void TakeAwayFromAbilitySystem();

			/**
			 * Reference to which Ability System Component was granted
			 * with this Gameplay Bundle.
			 */
			TWeakObjectPtr<UDanzmannAbilitySystemComponent> AbilitySystemComponent;

		private:
			/**
			 * Granted Attribute Sets.
			 */
			UPROPERTY()
			TArray<TObjectPtr<UAttributeSet>> AttributeSetsGranted;
			
			/**
			 * Handles to the granted Gameplay Effects.
			 */
			UPROPERTY()
			TArray<FActiveGameplayEffectHandle> GameplayEffectHandles;
			
			/**
			 * Handles to the granted Gameplay Abilities.
			 */
			UPROPERTY()
			TArray<FGameplayAbilitySpecHandle> GameplayAbilitySpecHandles;

			/**
			 * Input Gameplay Tags associated to granted Gameplay Abilities.
			 */
			TArray<FGameplayTag> GameplayAbilitiesInputGameplayTags;

			/**
			 * Granted replicated loose Gameplay Tags.
			 */
			FGameplayTagContainer ReplicatedLooseGameplayTagsGranted;
	};

#pragma endregion GrantedHandles

/**
 * Data Asset that stores different types of data that are
 * granted to an Ability System Component. 
 * Such data includes: Gameplay Abilities, Gameplay Effects,
 * Attribute Sets, replicated loose Gameplay Tags, and more.
 * 
 * Attributes values can be set with Curve Tables in 
 * Global Attribute Set Defaults Tables within Project Settings.
 * They can also be specifically overriden -- which will have a higher priority.
 */
UCLASS(BlueprintType)
class DANZMANNABILITIES_API UDanzmannGameplayBundle : public UPrimaryDataAsset
{
	GENERATED_BODY()

	public:
		/**
		 * @see more info in Object.h.
		 */
		virtual FPrimaryAssetId GetPrimaryAssetId() const override
		{
			return FPrimaryAssetId(PrimaryAssetType, GetFName());
		}

		/**
		 * Primary Asset Type used to identify Gameplay Bundles in the Asset Manager and as the
		 * type qualifier of FPrimaryAssetId values keyed by this asset (e.g. as ASC grant tracking
		 * keys). Kept explicit -- as opposed to relying on the default UPrimaryDataAsset behavior of
		 * using the class FName -- so subclasses share one identifier namespace.
		 */
		static const FPrimaryAssetType PrimaryAssetType;

		/**
		 * Grant the Gameplay Bundle to a given Ability System Component.
		 * The returned handles can be used later to take away anything that was granted.
		 * An Attribute Set class that is already present is shared instead of added twice, so its values stay.
		 * @param AbilitySystemComponent Ability System Component to grant Gameplay Bundle.
		 * @param Out_GrantedHandles Granted handles that can be used later to take away what was granted.
		 * @param SourceObject Object the grant belongs to, such as a weapon, or nullptr. It becomes the source of the
		 * Gameplay Abilities and Gameplay Effects.
		 * @note A grant with a source has to be reversible. It skips the Group and Level overrides, and only overrides
		 * Attributes of the Attribute Sets it adds.
		 */
		void GrantToAbilitySystemComponent(UDanzmannAbilitySystemComponent* AbilitySystemComponent, FDanzmannGameplayBundle_GrantedHandles* Out_GrantedHandles, UObject* SourceObject = nullptr) const;

		/**
		 * Attribute Sets to grant when this Gameplay Bundle is granted.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
		TArray<TSubclassOf<UAttributeSet>> AttributeSets;

		/**
		 * Gameplay Effects to grant when this Gameplay Bundle is granted.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Meta = (TitleProperty = "{EditorDisplayName}"))
		TArray<FDanzmannGameplayBundle_GameplayEffect> GameplayEffects;

		/**
		 * Gameplay Abilities to grant when this Gameplay Bundle is granted.
		 */
		UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Meta = (TitleProperty = "{EditorDisplayName}"))
		TArray<FDanzmannGameplayBundle_GameplayAbility> GameplayAbilities;
		
		/**
		 * A container of replicated loose Gameplay Tags to grant when this Gameplay Bundle is granted.
		 */
		UPROPERTY(BlueprintReadWrite, EditAnywhere)
		FGameplayTagContainer ReplicatedLooseGameplayTags;
		
		/**
		 * Whether Attributes base values should be manually overriden.
		 */
		UPROPERTY(EditAnywhere, Meta = (InlineEditConditionToggle))
		bool bOverrideAttributesValues = false;

		/**
		 * Default base values for Attributes are set according to Attribute Set Initter.
		 * For whatever reason, you can override any Attribute base value here.
		 */
		UPROPERTY(BlueprintReadOnly, EditAnywhere, Meta = (ForceInlineRow, EditCondition = bOverrideAttributesValues))
		TMap<FGameplayAttribute, float> OverridenAttributesValues;
		
		/**
		 * Whether default Group should be overriden.
		 */
		UPROPERTY(EditAnywhere, Meta = (InlineEditConditionToggle))
		bool bOverrideGroup = false;
		
		/**
		 * Used internally to initialize Attributes values through
		 * Attribute Set Initter. By default, it is the name of the
		 * Ability System Component's owner class.
		 */
		UPROPERTY(EditAnywhere, Meta = (EditCondition = bOverrideGroup))
		FName Group = NAME_None;
		
		/**
		 * Whether default Level should be overriden.
		 */
		UPROPERTY(EditAnywhere, Meta = (InlineEditConditionToggle))
		bool bOverrideLevel = false;
		
		/**
		 * The Level of the Danzmann Ability System Component.
		 * This is used primarily to update Attributes status
		 * following the Curve Tables from Attribute Set Initter.
		 */
		UPROPERTY(EditAnywhere, Meta = (EditCondition = bOverrideLevel))
		int32 Level = 1;
};
