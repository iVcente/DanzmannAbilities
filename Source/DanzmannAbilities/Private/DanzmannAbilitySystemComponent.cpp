// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "DanzmannAbilitySystemComponent.h"

#include "AbilitySystemGlobals.h"
#include "AttributeSets/DanzmannAttributeSet.h"
#include "DanzmannEnhancedInputComponent.h"
#include "DanzmannInputActionConfig.h"
#include "DanzmannInputProfile.h"
#include "DanzmannLogDanzmannAbilities.h"
#include "GameplayAbilities/DanzmannGameplayAbility.h"
#include "GameplayAbilitiesDeveloperSettings.h"
#include "GameplayAbilitiesModule.h"
#include "GameplayBundles/DanzmannGameplayBundle.h"
#include "Net/UnrealNetwork.h"

UDanzmannAbilitySystemComponent::UDanzmannAbilitySystemComponent()
{
	// Set the Ability System Component to use "Mixed" replication mode.
	// This will replicate minimal Gameplay Effects to Simulated Proxies and full info to everyone else
	ReplicationMode = EGameplayEffectReplicationMode::Mixed;

	// Explicitly set the Ability System Component to replicate
	SetIsReplicatedByDefault(true);
}

void UDanzmannAbilitySystemComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	// Params.bIsPushBased = true; // Push Model
	Params.Condition = COND_None;

	// Replicated to all
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, Level, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bInitialized, Params);
	
	// Replicated to owner
	Params.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, Group, Params);
}

#pragma region Initialization

	void UDanzmannAbilitySystemComponent::Initialize(AActor* Owner, AActor* Avatar)
	{
		InitAbilityActorInfo(Owner, Avatar);
	
		// Set Group default name. Get owner class name whether BP (without _C suffix) or C++ class
		FString ClassName = GetOwner()->GetClass()->GetName();
		ClassName.RemoveFromEnd(TEXT("_C"));
		Group = FName(ClassName);
	
		if (!IsOwnerActorAuthoritative())
		{
			return;
		}
		
		const bool OldValue = bInitialized;
		bInitialized = true;
		// MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bInitialized, this); // Push Model
		OnRep_bInitialized(OldValue);
	}

	void UDanzmannAbilitySystemComponent::OnInitialization(FSimpleMulticastDelegate::FDelegate&& Delegate)
	{
		if (IsInitialized())
		{
			Delegate.Execute();
		}
		else
		{
			OnInitializedDelegate.Add(MoveTemp(Delegate));
		}
	}

#pragma endregion Initialization

#pragma region Input

	void UDanzmannAbilitySystemComponent::AbilitySpecInputPressed(FGameplayAbilitySpec& Spec)
	{
		Super::AbilitySpecInputPressed(Spec);
		
		// We don't support UGameplayAbility::bReplicateInputDirectly.
		// Use replicated events instead so that the WaitInputRelease Ability Task works
		
		if (!Spec.IsActive())
		{
			return;
		}
			
		for (const UGameplayAbility* GameplayAbilityInstance : Spec.GetAbilityInstances())
		{
			if (GameplayAbilityInstance->IsActive())
			{
				const FPredictionKey PredictionKey = GameplayAbilityInstance->GetCurrentActivationInfo().GetActivationPredictionKey();		
						
				// Invoke the InputReleased event. This is not replicated here. If someone is listening, they may replicate the InputReleased event to the server
				InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, Spec.Handle, PredictionKey);
			}
		}
	}

	void UDanzmannAbilitySystemComponent::AbilitySpecInputReleased(FGameplayAbilitySpec& Spec)
	{
		Super::AbilitySpecInputReleased(Spec);
		
		// We don't support UGameplayAbility::bReplicateInputDirectly.
		// Use replicated events instead so that the WaitInputRelease Ability Task works
		
		if (!Spec.IsActive())
		{
			return;
		}
		
		for (const UGameplayAbility* GameplayAbilityInstance : Spec.GetAbilityInstances())
		{
			if (GameplayAbilityInstance->IsActive())
			{
				const FPredictionKey PredictionKey = GameplayAbilityInstance->GetCurrentActivationInfo().GetActivationPredictionKey();		
					
				// Invoke the InputReleased event. This is not replicated here. If someone is listening, they may replicate the InputReleased event to the server
				InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputReleased, Spec.Handle, PredictionKey);
			}
		}
	}

	void UDanzmannAbilitySystemComponent::OnGameplayAbilityInputPressed(const FGameplayTag InputGameplayTag)
	{
		if (!InputGameplayTag.IsValid())
		{
			return;
		}
		
		// Find the Gameplay Ability Spec based on the passed information
		for (FGameplayAbilitySpec& GameplayAbilitySpec : ActivatableAbilities.Items)
		{
			if (IsValid(GameplayAbilitySpec.Ability) && GameplayAbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputGameplayTag))
			{
				GameplayAbilitySpec.InputPressed = true;
				
				if (!GameplayAbilitySpec.IsActive())
				{
					// Gameplay Ability is not active, so try to activate it
					TryActivateAbility(GameplayAbilitySpec.Handle);
					continue;
				}

				// Gameplay Ability is already active so pass along the input event
				AbilitySpecInputPressed(GameplayAbilitySpec);
			}
		}
	}

	void UDanzmannAbilitySystemComponent::OnGameplayAbilityInputReleased(const FGameplayTag InputGameplayTag)
	{
		if (!InputGameplayTag.IsValid())
		{
			return;
		}
			
		// Find the Gameplay Ability Spec based on the passed information
		for (FGameplayAbilitySpec& GameplayAbilitySpec : ActivatableAbilities.Items)
		{
			if (IsValid(GameplayAbilitySpec.Ability) && GameplayAbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputGameplayTag))
			{
				GameplayAbilitySpec.InputPressed = false;
					
				if (GameplayAbilitySpec.IsActive())
				{
					// Gameplay Ability is active so pass along the input event.
					AbilitySpecInputReleased(GameplayAbilitySpec);
				}
			}
		}
	}

#pragma endregion Input

#pragma region IDanzmannInputBinderInterface

	void UDanzmannAbilitySystemComponent::BindInputActions(UDanzmannEnhancedInputComponent* EnhancedInputComponent, const UDanzmannInputProfile* InputProfile)
	{
		if (!IsValid(EnhancedInputComponent) || !IsValid(InputProfile))
		{
			return;
		}

		for (const FDanzmannInputActionConfig& InputActionConfig : InputProfile->GameplayAbilityInputActions)
		{
			EnhancedInputComponent->BindGameplayAbilityInputAction(InputProfile, InputActionConfig.InputGameplayTag, ETriggerEvent::Triggered, this, &ThisClass::OnGameplayAbilityInputPressed);
			EnhancedInputComponent->BindGameplayAbilityInputAction(InputProfile, InputActionConfig.InputGameplayTag, ETriggerEvent::Completed, this, &ThisClass::OnGameplayAbilityInputReleased);
		}
	}

#pragma endregion IDanzmannInputBinderInterface

#pragma region GameplayBundle

	void UDanzmannAbilitySystemComponent::GrantGameplayBundle(const UDanzmannGameplayBundle* GameplayBundleToGrant)
	{
		FDanzmannGameplayBundle_GrantedHandles GrantedHandles;
		GameplayBundleToGrant->GrantToAbilitySystemComponent(this, &GrantedHandles);
		GameplayBundlesGrantedHandles.Add(GameplayBundleToGrant->GetPrimaryAssetId(), GrantedHandles);
	}

	void UDanzmannAbilitySystemComponent::RevokeGameplayBundle(const FPrimaryAssetId& GameplayBundleAssetId)
	{
		if (GameplayBundlesGrantedHandles.Contains(GameplayBundleAssetId))
		{
			GameplayBundlesGrantedHandles.Find(GameplayBundleAssetId)->TakeAwayFromAbilitySystem();
			GameplayBundlesGrantedHandles.Remove(GameplayBundleAssetId);
		}
	}

	void UDanzmannAbilitySystemComponent::RevokeAllGrantedGameplayBundles()
	{
		for (TPair<FPrimaryAssetId, FDanzmannGameplayBundle_GrantedHandles> GrantedHandles : GameplayBundlesGrantedHandles)
		{
			GrantedHandles.Value.TakeAwayFromAbilitySystem();
		}

		GameplayBundlesGrantedHandles.Empty();
	}

#pragma endregion GameplayBundle

#pragma region Attributes

	void UDanzmannAbilitySystemComponent::UpdateAttributesValues()
	{
		if (!GetDefault<UGameplayAbilitiesDeveloperSettings>()->GlobalAttributeSetDefaultsTableNames.IsEmpty())
		{
			IGameplayAbilitiesModule::Get().GetAbilitySystemGlobals()->GetAttributeSetInitter()->InitAttributeSetDefaults(this, Group, Level, !bAttributesValuesAlreadyUpdatedOnce);
			bAttributesValuesAlreadyUpdatedOnce = true;
		}
		else
		{
			UE_LOG(LogDanzmannAbilities, Warning, TEXT("Attribute Set Initter | Update Attributes | No Curve Table set for \"Global Attribute Set Defaults Tables\" in Project Settings. Skipping..."));
		}
	}

#pragma endregion Attributes

#pragma region Level

	void UDanzmannAbilitySystemComponent::SetLevel(const int32 NewLevel, const bool bUpdateAttributes)
	{
		const int32 OldValue = Level;
		Level = NewLevel;
		// MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, Level, this); // Push Model
		OnRep_Level(OldValue);

		if (bUpdateAttributes)
		{
			UpdateAttributesValues();
		}
	}

	void UDanzmannAbilitySystemComponent::OnRep_Level(const int32 OldLevel)
	{
	}

#pragma endregion Level
