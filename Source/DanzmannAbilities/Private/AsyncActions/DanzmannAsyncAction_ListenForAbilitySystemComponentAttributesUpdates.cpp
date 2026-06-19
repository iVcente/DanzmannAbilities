// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "AsyncActions/DanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates.h"

#include "AbilitySystemComponent.h"

UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates* UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates::ListenForAbilitySystemComponentAttributesUpdates(UAbilitySystemComponent* AbilitySystemComponent, const TArray<FGameplayAttribute>& Attributes)
{
	const UWorld* World = GEngine->GetWorldFromContextObject(AbilitySystemComponent, EGetWorldErrorMode::LogAndReturnNull);
	
	if (!IsValid(World))
	{
		return nullptr;
	}
	
	UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates* AsyncAction = NewObject<UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates>();
	AsyncAction->AbilitySystemComponent = AbilitySystemComponent;
	AsyncAction->AttributesToListenForUpdates = Attributes;
	AsyncAction->RegisterWithGameInstance(World);
	
	return AsyncAction;
}

void UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates::Activate()
{
	Super::Activate();
	
	if (!IsValid(AbilitySystemComponent))
    {
		return;
    }
	
    for (const FGameplayAttribute& Attribute : AttributesToListenForUpdates)
    {
    	if (Attribute.IsValid())
    	{
    		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates::OnAttributeUpdated);
    	}
	}
}

void UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates::OnAttributeUpdated(const FOnAttributeChangeData& AttributeData) const
{
	OnAttributeUpdatedDelegate.Broadcast(AttributeData.Attribute, AttributeData.OldValue, AttributeData.NewValue);
}

void UDanzmannAsyncAction_ListenForAbilitySystemComponentAttributesUpdates::SetReadyToDestroy()
{
	if (IsValid(AbilitySystemComponent))
	{
		for (const FGameplayAttribute& Attribute : AttributesToListenForUpdates)
		{
			AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).RemoveAll(this);
		}
	}
	
	Super::SetReadyToDestroy();
}
