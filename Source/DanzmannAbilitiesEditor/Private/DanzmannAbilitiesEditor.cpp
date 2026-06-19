// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "DanzmannAbilitiesEditor.h"

#include "AbilitySystemGlobals.h"
#include "DanzmannAbilitySystemGlobals.h"
#include "DanzmannLogDanzmannAbilities.h"
#include "Editor.h"
#include "GameplayAbilitiesDeveloperSettings.h"
#include "GameplayAbilitiesModule.h"

#define LOCTEXT_NAMESPACE "FDanzmannAbilitiesEditorModule"

void FDanzmannAbilitiesEditorModule::StartupModule()
{
	if (GetDefault<UGameplayAbilitiesDeveloperSettings>()->AbilitySystemGlobalsClassName == UDanzmannAbilitySystemGlobals::StaticClass())
	{
		BeginPieDelegateHandle = FEditorDelegates::BeginPIE.AddRaw(this, &FDanzmannAbilitiesEditorModule::HandlePreBeginPie);
	}
	else
	{
		UE_LOG(LogDanzmannAbilities, Warning, TEXT("Project's Ability System Globals Class isn't UDanzmannAbilitySystemGlobals or derived from it. Consider fixing it."));
	}
}

void FDanzmannAbilitiesEditorModule::ShutdownModule()
{
	FEditorDelegates::BeginPIE.Remove(BeginPieDelegateHandle);
}

void FDanzmannAbilitiesEditorModule::HandlePreBeginPie(bool bIsSimulating)
{
	if (bIsSimulating)
	{
		return;
	}

	// Reload Attribute Set Initter data before  starting PIE, so we can pick up any changes
	// in the Curve Tables without needing to restart the Editor
	if (IGameplayAbilitiesModule* GameplayAbilitiesModule = &IGameplayAbilitiesModule::Get(); GameplayAbilitiesModule->IsAbilitySystemGlobalsAvailable())
	{
		Cast<UDanzmannAbilitySystemGlobals>(GameplayAbilitiesModule->GetAbilitySystemGlobals())->ReloadAttributeSetInitterData();	
	}
}

#undef LOCTEXT_NAMESPACE
    
IMPLEMENT_MODULE(FDanzmannAbilitiesEditorModule, DanzmannAbilitiesEditor)
