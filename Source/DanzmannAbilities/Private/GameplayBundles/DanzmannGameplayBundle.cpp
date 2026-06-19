// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "GameplayBundles/DanzmannGameplayBundle.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "DanzmannAbilitySystemComponent.h"
#include "DanzmannEnhancedInputComponent.h"
#include "DanzmannLogDanzmannAbilities.h"
#include "GameplayAbilities/DanzmannGameplayAbility.h"
#include "GameplayEffects/DanzmannGameplayEffect.h"

const FPrimaryAssetType UDanzmannGameplayBundle::PrimaryAssetType(TEXT("GameplayBundle"));

#pragma region GameplayEffect

	void FDanzmannGameplayBundle_GameplayEffect::PostSerialize(const FArchive& Ar)
	{
		#if WITH_EDITORONLY_DATA
			if (IsValid(GameplayEffectClass))
			{
				FString ClassName = GameplayEffectClass->GetName();
				ClassName.RemoveFromEnd(TEXT("_C"));
				EditorDisplayName = FString::Printf(TEXT("%s | Level %.2f"), *ClassName, Level);	
			}
		#endif
	}

#pragma endregion GameplayEffect

#pragma region GameplayAbility

	void FDanzmannGameplayBundle_GameplayAbility::PostSerialize(const FArchive& Ar)
	{
		#if WITH_EDITORONLY_DATA
			if (IsValid(GameplayAbilityClass))
			{
				FString ClassName = GameplayAbilityClass->GetName();
				ClassName.RemoveFromEnd(TEXT("_C"));
				EditorDisplayName = FString::Printf(TEXT("%s | Level %d"), *ClassName, Level);	
			}
		#endif
	}

#pragma endregion GameplayAbility

#pragma region GrantedHandles

	void FDanzmannGameplayBundle_GrantedHandles::StoreAttributeSet(UAttributeSet* AttributeSet)
	{
		if (IsValid(AttributeSet))
		{
			AttributeSetsGranted.Add(AttributeSet);
		}
	}

	void FDanzmannGameplayBundle_GrantedHandles::StoreGameplayEffectHandle(const FActiveGameplayEffectHandle& Handle)
	{
		if (Handle.IsValid())
		{
			GameplayEffectHandles.Add(Handle);
		}
	}

	void FDanzmannGameplayBundle_GrantedHandles::StoreGameplayAbilitySpecHandle(const FGameplayAbilitySpecHandle& Handle)
	{
		if (Handle.IsValid())
		{
			GameplayAbilitySpecHandles.Add(Handle);
		}
	}

	void FDanzmannGameplayBundle_GrantedHandles::StoreReplicatedLooseGameplayTags(const FGameplayTagContainer& ReplicatedLooseGameplayTags)
	{
		ReplicatedLooseGameplayTagsGranted.AppendTags(ReplicatedLooseGameplayTags);
	}

	void FDanzmannGameplayBundle_GrantedHandles::TakeAwayFromAbilitySystem()
	{
		if (!AbilitySystemComponent.IsValid())
		{
			return;
		}
		
		UDanzmannAbilitySystemComponent* DanzmannAbilitySystemComponent = AbilitySystemComponent.Get();
		
		// Remove any input bindings Gameplay Abilities might have
		if (const AActor* Avatar = DanzmannAbilitySystemComponent->GetAvatarActor(); IsValid(Avatar))
		{
			if (UDanzmannEnhancedInputComponent* EnhancedInputComponent = Cast<UDanzmannEnhancedInputComponent>(Avatar->InputComponent); IsValid(EnhancedInputComponent))
			{
				for (const FGameplayTag& InputGameplayTag : GameplayAbilitiesInputGameplayTags)
				{
					EnhancedInputComponent->RemoveInputActionBindings(InputGameplayTag);
				}
			}
		}

		// Only take away granted handles from Gameplay Bundles in an authoritative context 
		if (!DanzmannAbilitySystemComponent->IsOwnerActorAuthoritative())
		{
			return;
		}
		
		// Take away replicate loose Gameplay Tags from the Ability System Component
		if (!ReplicatedLooseGameplayTagsGranted.IsEmpty())
		{
			UAbilitySystemBlueprintLibrary::RemoveLooseGameplayTags(DanzmannAbilitySystemComponent->GetOwner(), ReplicatedLooseGameplayTagsGranted, true);
		}

		// Take away Gameplay Abilities from the Ability System Component
		for (const FGameplayAbilitySpecHandle& Handle : GameplayAbilitySpecHandles)
		{
			if (Handle.IsValid())
			{
				DanzmannAbilitySystemComponent->ClearAbility(Handle);
			}
		}

		// Take away Gameplay Effects from the Ability System Component
		for (const FActiveGameplayEffectHandle& Handle : GameplayEffectHandles)
		{
			if (Handle.IsValid())
			{
				DanzmannAbilitySystemComponent->RemoveActiveGameplayEffect(Handle);
			}
		}

		// Take away Attribute Sets from the Ability System Component
		for (UAttributeSet* AttributeSet : AttributeSetsGranted)
		{
			DanzmannAbilitySystemComponent->RemoveSpawnedAttribute(AttributeSet);
		}

		GameplayAbilitiesInputGameplayTags.Reset();
		GameplayAbilitySpecHandles.Reset();
		GameplayEffectHandles.Reset();
		AttributeSetsGranted.Reset();
	}

#pragma endregion GrantedHandles

void UDanzmannGameplayBundle::GrantToAbilitySystemComponent(UDanzmannAbilitySystemComponent* AbilitySystemComponent, FDanzmannGameplayBundle_GrantedHandles* Out_GrantedHandles) const
{
	checkf(IsValid(AbilitySystemComponent), TEXT("[%hs] Invalid Danzmann Ability System Component."), __FUNCTION__);
		
	// Only proceed in authoritative context 
	if (!AbilitySystemComponent->IsOwnerActorAuthoritative())
	{
		return;
	}
	
	// Store reference to the Ability System Component that will be granted with Gameplay Bundle
	if (Out_GrantedHandles != nullptr)
	{
		Out_GrantedHandles->AbilitySystemComponent = AbilitySystemComponent;
	}
		
	/*
	 * Group.
	 */
		
	// Look for overriden Group name
	if (bOverrideGroup)
	{
		AbilitySystemComponent->Group = Group;
	}
		
	/*
	 * Level.
	 */
		
	if (bOverrideLevel)
	{
		AbilitySystemComponent->Level = Level;
	}
		
	/*
	 * Attribute Sets.
	 */
	 
	for (int32 Index = 0; Index < AttributeSets.Num(); Index++)
	{
		const UClass* AttributeSetToGrant = AttributeSets[Index];
	 
		// Ensure the Attribute Set is valid
		if (!IsValid(AttributeSetToGrant))
		{
			UE_LOG(LogDanzmannAbilities, Error, TEXT("[%hs] Attribute Set class of index %d on Gameplay Bundle named %s isn't valid."), __FUNCTION__, Index, *GetNameSafe(this));
			continue;
		}
	
		// Create the Attribute Set and grant it
		UAttributeSet* AttributeSet = NewObject<UAttributeSet>(AbilitySystemComponent->GetOwner(), AttributeSetToGrant);
		AbilitySystemComponent->AddAttributeSetSubobject(AttributeSet);
	
		// Store the handle
		if (Out_GrantedHandles != nullptr)
		{
			Out_GrantedHandles->StoreAttributeSet(AttributeSet);
		}
	}
		
	// Update Attributes values through Attribute Set Initter
	AbilitySystemComponent->UpdateAttributesValues();
		
	// Update Attributes with overriden values
	if (bOverrideAttributesValues)
	{
		for (const TPair<FGameplayAttribute, float>& Attribute : OverridenAttributesValues)
		{
			if (!AbilitySystemComponent->HasAttributeSetForAttribute(Attribute.Key))
			{
				continue;
			}
	
			AbilitySystemComponent->SetNumericAttributeBase(Attribute.Key, Attribute.Value);
		}
	}
	
	/*
	 * Gameplay Effects
	 */
	 
	 for (int32 Index = 0; Index < GameplayEffects.Num(); Index++)
	 {
		 const FDanzmannGameplayBundle_GameplayEffect& GameplayEffectToGrant = GameplayEffects[Index];
		 
	 	// Ensure the Gameplay Effect is valid
	 	if (!IsValid(GameplayEffectToGrant.GameplayEffectClass))
	 	{
	 		UE_LOG(LogDanzmannAbilities, Error, TEXT("[%hs] Gameplay Effect class of index %d on Gameplay Bundle named %s isn't valid."), __FUNCTION__, Index, *GetNameSafe(this));
	 		continue;
	 	}
	 	
	 	// Get the Gameplay Effect's CDO and grant the Gameplay Effect
	 	const UDanzmannGameplayEffect* GameplayEffect = GameplayEffectToGrant.GameplayEffectClass->GetDefaultObject<UDanzmannGameplayEffect>();
	 	const FActiveGameplayEffectHandle GameplayEffectHandle = AbilitySystemComponent->ApplyGameplayEffectToSelf(GameplayEffect, GameplayEffectToGrant.Level, AbilitySystemComponent->MakeEffectContext());
	 	
	 	// Store the handle
	 	if (Out_GrantedHandles != nullptr)
	 	{
	 		Out_GrantedHandles->StoreGameplayEffectHandle(GameplayEffectHandle);
	 	}
	 }
	
	/*
	 * Gameplay Abilities
	 */
	 
	 for (int32 Index = 0; Index < GameplayAbilities.Num(); Index++)
	 {
		const FDanzmannGameplayBundle_GameplayAbility& GameplayAbilityToGrant = GameplayAbilities[Index];
		
		// Ensure the Gameplay Ability is valid
		if (!IsValid(GameplayAbilityToGrant.GameplayAbilityClass))
		{
			UE_LOG(LogDanzmannAbilities, Error, TEXT("[%hs] Gameplay Ability class of index %d on Gameplay Bundle named %s isn't valid."), __FUNCTION__, Index, *GetNameSafe(this));
			continue;
		}
		
		// Get the Gameplay Ability's CDO and build its spec
	 	UDanzmannGameplayAbility* GameplayAbilityCdo = GameplayAbilityToGrant.GameplayAbilityClass->GetDefaultObject<UDanzmannGameplayAbility>();
	 	FGameplayAbilitySpec GameplayAbilitySpec = FGameplayAbilitySpec(GameplayAbilityCdo, GameplayAbilityToGrant.Level);

	 	// If present, add Input Gameplay Tag to Gameplay Ability Spec so Danzmann Ability System Component can bind inputs later on
	 	if (GameplayAbilityToGrant.bEnableInputBinding && GameplayAbilityToGrant.InputGameplayTag.IsValid())
	 	{
	 		GameplayAbilitySpec.GetDynamicSpecSourceTags().AddTag(GameplayAbilityToGrant.InputGameplayTag);
	 	}
	 	
	 	const FGameplayAbilitySpecHandle GameplayAbilitySpecHandle = AbilitySystemComponent->GiveAbility(GameplayAbilitySpec);
	 	
	 	// Store the handle
	 	if (Out_GrantedHandles != nullptr)
	 	{
	 		Out_GrantedHandles->StoreGameplayAbilitySpecHandle(GameplayAbilitySpecHandle);
	 	}
	 	
	 	// Check if we should activate just granted Gameplay Ability right away
	 	if (GameplayAbilityToGrant.bActivateImmediately)
	 	{
	 		AbilitySystemComponent->TryActivateAbility(GameplayAbilitySpecHandle);
	 	}
	 }
		
	/*
	 * Gameplay Tags
	 */
		
	// Grant Gameplay Tags
	if (!ReplicatedLooseGameplayTags.IsEmpty())
	{
		UAbilitySystemBlueprintLibrary::AddLooseGameplayTags(AbilitySystemComponent->GetOwner(), ReplicatedLooseGameplayTags, true);
		Out_GrantedHandles->StoreReplicatedLooseGameplayTags(ReplicatedLooseGameplayTags);
	}
}

