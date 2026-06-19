// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "AsyncActions/DanzmannAsyncAction_WaitAbilitySystemComponentInitialization.h"

#include "DanzmannAbilitySystemComponent.h"

UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization* UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization::WaitAbilitySystemComponentInitialization(UDanzmannAbilitySystemComponent* DanzmannAbilitySystemComponent)
{
	const UWorld* World = GEngine->GetWorldFromContextObject(DanzmannAbilitySystemComponent, EGetWorldErrorMode::LogAndReturnNull);
	
	if (!IsValid(World))
	{
		return nullptr;
	}
	
	UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization* AsyncAction = NewObject<UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization>();
	AsyncAction->DanzmannAbilitySystemComponent = DanzmannAbilitySystemComponent;
	AsyncAction->RegisterWithGameInstance(World);
	
	return AsyncAction;
}

void UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization::Activate()
{
	if (!IsValid(DanzmannAbilitySystemComponent))
	{
		SetReadyToDestroy();
		return;
	}

	// Danzmann Ability System Component is already initialized. Broadcast delegate immediately
	if (DanzmannAbilitySystemComponent->IsInitialized())
	{
		OnInitialization.Broadcast();
		SetReadyToDestroy();
		return;
	}

	// Danzmann Ability System Component isn't initialized yet. Listen for updates
	DelegateHandle = DanzmannAbilitySystemComponent->OnInitializedDelegate.AddWeakLambda(
		this,
		[this]
		()
		{
			OnInitialization.Broadcast();
			SetReadyToDestroy();
		}
	);
}

void UDanzmannAsyncAction_WaitAbilitySystemComponentInitialization::SetReadyToDestroy()
{
	if (IsValid(DanzmannAbilitySystemComponent) && DelegateHandle.IsValid())
	{
		DanzmannAbilitySystemComponent->OnInitializedDelegate.Remove(DelegateHandle);
	}
	
	Super::SetReadyToDestroy();
}
