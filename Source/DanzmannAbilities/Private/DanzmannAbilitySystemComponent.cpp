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
		if (GetOwnerActor() == Owner && GetAvatarActor() == Avatar)
		{
			// Only the Controller can differ here, and a full init would also reset the replicated montage
			RefreshAbilityActorInfo();
		}
		else
		{
			InitAbilityActorInfo(Owner, Avatar);
		}

		// Set Group default name. Get owner class name whether BP (without _C suffix) or C++ class.
		// A Group that is already set may be an override from a Gameplay Bundle
		if (Group.IsNone())
		{
			FString ClassName = GetOwner()->GetClass()->GetName();
			ClassName.RemoveFromEnd(TEXT("_C"));
			Group = FName(ClassName);
		}

		if (!IsOwnerActorAuthoritative() || bInitialized)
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
		const FPrimaryAssetId GameplayBundleAssetId = GameplayBundleToGrant->GetPrimaryAssetId();

		if (!IsOwnerActorAuthoritative())
		{
			UE_LOG(LogDanzmannAbilities, Warning, TEXT("[%hs] Ignoring \"%s\" for \"%s\" on non-authority."), __FUNCTION__, *GameplayBundleAssetId.ToString(), *GetNameSafe(GetOwner()));
			return;
		}

		// The asset ID can only name one grant, so a second one could never be revoked
		if (GameplayBundleGrantIds.Contains(GameplayBundleAssetId))
		{
			UE_LOG(LogDanzmannAbilities, Warning, TEXT("[%hs] \"%s\" is already granted to \"%s\"."), __FUNCTION__, *GameplayBundleAssetId.ToString(), *GetNameSafe(GetOwner()));
			return;
		}

		GameplayBundleGrantIds.Add(GameplayBundleAssetId, AddGameplayBundleGrant(GameplayBundleToGrant, nullptr));
	}

	int32 UDanzmannAbilitySystemComponent::GrantGameplayBundleFromSource(const UDanzmannGameplayBundle* GameplayBundleToGrant, UObject* SourceObject)
	{
		if (!IsOwnerActorAuthoritative() || !IsValid(GameplayBundleToGrant) || !IsValid(SourceObject))
		{
			UE_LOG(LogDanzmannAbilities, Warning, TEXT("[%hs] Ignoring \"%s\" from source \"%s\" for \"%s\". It needs authority, a Gameplay Bundle and a source."), __FUNCTION__, *GetNameSafe(GameplayBundleToGrant), *GetNameSafe(SourceObject), *GetNameSafe(GetOwner()));
			return INDEX_NONE;
		}

		return AddGameplayBundleGrant(GameplayBundleToGrant, SourceObject);
	}

	void UDanzmannAbilitySystemComponent::RevokeGameplayBundle(const FPrimaryAssetId& GameplayBundleAssetId)
	{
		int32 GrantId = INDEX_NONE;
		if (GameplayBundleGrantIds.RemoveAndCopyValue(GameplayBundleAssetId, GrantId))
		{
			RevokeGameplayBundleGrant(GrantId);
		}
	}

	bool UDanzmannAbilitySystemComponent::RevokeGameplayBundleGrant(const int32 GrantId)
	{
		// Cancelled Gameplay Abilities can call back into this Component, so the record has to be gone before the work starts
		FDanzmannGameplayBundle_GrantedHandles GrantedHandles;
		if (!GameplayBundleGrants.RemoveAndCopyValue(GrantId, GrantedHandles))
		{
			UE_LOG(LogDanzmannAbilities, Warning, TEXT("[%hs] \"%s\" has no grant %d."), __FUNCTION__, *GetNameSafe(GetOwner()), GrantId);
			return false;
		}

		GrantedHandles.TakeAwayFromAbilitySystem();
		UE_LOG(LogDanzmannAbilities, Verbose, TEXT("[%hs] Revoked grant %d from \"%s\" in world \"%s\". %d grants remain."), __FUNCTION__, GrantId, *GetNameSafe(GetOwner()), *GetNameSafe(GetWorld()), GameplayBundleGrants.Num());

		NotifyAttributeSetsChanged();
		return true;
	}

	void UDanzmannAbilitySystemComponent::RevokeAllGrantedGameplayBundles()
	{
		GameplayBundleGrantIds.Empty();

		TArray<int32> GrantIds;
		GameplayBundleGrants.GetKeys(GrantIds);
		for (const int32 GrantId : GrantIds)
		{
			// A callback of an earlier revoke may have revoked this one
			if (GameplayBundleGrants.Contains(GrantId))
			{
				RevokeGameplayBundleGrant(GrantId);
			}
		}
	}

	TArray<FGameplayAbilitySpecHandle> UDanzmannAbilitySystemComponent::GetGrantedAbilitySpecHandles(const int32 GrantId) const
	{
		const FDanzmannGameplayBundle_GrantedHandles* GrantedHandles = GameplayBundleGrants.Find(GrantId);
		return GrantedHandles != nullptr ? GrantedHandles->GetGameplayAbilitySpecHandles() : TArray<FGameplayAbilitySpecHandle>();
	}

	void UDanzmannAbilitySystemComponent::OnGiveAbility(FGameplayAbilitySpec& AbilitySpec)
	{
		Super::OnGiveAbility(AbilitySpec);

		OnAbilitySpecsChangedDelegate.Broadcast();
	}

	int32 UDanzmannAbilitySystemComponent::AddGameplayBundleGrant(const UDanzmannGameplayBundle* GameplayBundleToGrant, UObject* SourceObject)
	{
		const int32 GrantId = ++LastGameplayBundleGrantId;

		FDanzmannGameplayBundle_GrantedHandles GrantedHandles;
		GameplayBundleToGrant->GrantToAbilitySystemComponent(this, &GrantedHandles, SourceObject);
		GameplayBundleGrants.Add(GrantId, MoveTemp(GrantedHandles));
		UE_LOG(LogDanzmannAbilities, Verbose, TEXT("[%hs] Granted \"%s\" from source \"%s\" to \"%s\" in world \"%s\" as grant %d."), __FUNCTION__, *GetNameSafe(GameplayBundleToGrant), *GetNameSafe(SourceObject), *GetNameSafe(GetOwner()), *GetNameSafe(GetWorld()), GrantId);

		NotifyAttributeSetsChanged();
		return GrantId;
	}

	bool UDanzmannAbilitySystemComponent::IsAttributeSetHeldByGrant(const UAttributeSet* AttributeSet) const
	{
		for (const TPair<int32, FDanzmannGameplayBundle_GrantedHandles>& Grant : GameplayBundleGrants)
		{
			if (Grant.Value.HoldsAttributeSet(AttributeSet))
			{
				return true;
			}
		}

		return false;
	}

	bool UDanzmannAbilitySystemComponent::IsGameplayEffectHeldByGrant(const FActiveGameplayEffectHandle& Handle) const
	{
		for (const TPair<int32, FDanzmannGameplayBundle_GrantedHandles>& Grant : GameplayBundleGrants)
		{
			if (Grant.Value.HoldsGameplayEffect(Handle))
			{
				return true;
			}
		}

		return false;
	}

#pragma endregion GameplayBundle

#pragma region Attributes

	void UDanzmannAbilitySystemComponent::PostRepNotifies()
	{
		Super::PostRepNotifies();

		NotifyAttributeSetsChanged();
		OnAbilitySpecsChangedDelegate.Broadcast();
	}

	void UDanzmannAbilitySystemComponent::NotifyAttributeSetsChanged()
	{
		TArray<TWeakObjectPtr<const UAttributeSet>> CurrentAttributeSets;
		for (const UAttributeSet* AttributeSet : GetSpawnedAttributes())
		{
			CurrentAttributeSets.Add(AttributeSet);
		}

		if (CurrentAttributeSets == LastNotifiedAttributeSets)
		{
			return;
		}

		LastNotifiedAttributeSets = MoveTemp(CurrentAttributeSets);
		OnAttributeSetsChangedDelegate.Broadcast();
	}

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

	void UDanzmannAbilitySystemComponent::InitializeAttributeSets(const TArray<UAttributeSet*>& AttributeSets)
	{
		if (AttributeSets.IsEmpty())
		{
			return;
		}

		if (GetDefault<UGameplayAbilitiesDeveloperSettings>()->GlobalAttributeSetDefaultsTableNames.IsEmpty())
		{
			UE_LOG(LogDanzmannAbilities, Warning, TEXT("Attribute Set Initter | Initialize Attribute Sets | No Curve Table set for \"Global Attribute Set Defaults Tables\" in Project Settings. Skipping..."));
			return;
		}

		const FAttributeSetInitter* AttributeSetInitter = IGameplayAbilitiesModule::Get().GetAbilitySystemGlobals()->GetAttributeSetInitter();
		for (const UAttributeSet* AttributeSet : AttributeSets)
		{
			TArray<FGameplayAttribute> Attributes;
			UAttributeSet::GetAttributesFromSetClass(AttributeSet->GetClass(), Attributes);

			for (FGameplayAttribute& Attribute : Attributes)
			{
				// Values are written to the first Attribute Set that has the Attribute, which can be an older one that is in use
				const bool bIsProvidedByAttributeSet = GetAttributeSet(Attribute.GetAttributeSetClass()) == AttributeSet;
				if (bIsProvidedByAttributeSet && AttributeSet->ShouldInitProperty(true, Attribute.GetUProperty()))
				{
					AttributeSetInitter->ApplyAttributeDefault(this, Attribute, Group, Level);
				}
			}
		}

		bAttributesValuesAlreadyUpdatedOnce = true;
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
