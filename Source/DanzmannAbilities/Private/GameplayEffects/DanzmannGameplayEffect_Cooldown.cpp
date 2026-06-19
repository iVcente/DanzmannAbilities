// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "GameplayEffects/DanzmannGameplayEffect_Cooldown.h"

#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "GameplayTags/DanzmannGameplayTags_GameplayEffects.h"
#include "GameplayTags/DanzmannGameplayTags_GameplayParameters.h"

UDanzmannGameplayEffect_Cooldown::UDanzmannGameplayEffect_Cooldown()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	StackingType = EGameplayEffectStackingType::AggregateByTarget;
	StackLimitCount = 1;
}

void UDanzmannGameplayEffect_Cooldown::PostLoad()
{
	Super::PostLoad();
	ConfigureCooldown();
}

void UDanzmannGameplayEffect_Cooldown::PostInitProperties()
{
	Super::PostInitProperties();
	ConfigureCooldown();
}

void UDanzmannGameplayEffect_Cooldown::ConfigureCooldown()
{
	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = Danzmann::GameplayTags::GameplayParameter_CooldownDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	UAssetTagsGameplayEffectComponent& AssetTagsComponent = FindOrAddComponent<UAssetTagsGameplayEffectComponent>();
	FInheritedTagContainer AssetTags;
	AssetTags.AddTag(Danzmann::GameplayTags::GameplayEffect_Type_Cooldown);
	AssetTagsComponent.SetAndApplyAssetTagChanges(AssetTags);
}
