// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#include "AttributeSets/DanzmannAttributeSet.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemStats.h"
#include "DanzmannLogDanzmannAbilities.h"

#pragma region FDanzmannAttributeSetInitter

	DECLARE_CYCLE_STAT(TEXT("DanzmannInitAttributeSetDefaults"), STAT_DanzmannInitAttributeSetDefaults, STATGROUP_AbilitySystem);

	void FDanzmannAttributeSetInitter::PreloadAttributeSetData(const TArray<UCurveTable*>& CurveData)
	{
		if (CurveData.Num() == 0)
		{
			UE_LOG(LogDanzmannAbilities, Log, TEXT("Attribute Set Initter | Preload | No Curve Tables were defined. Skipping Preload for Attribute Set Initter..."));
			return;
		}

		/**
		 * Get list of Attribute Set classes loaded.
		 */

		TArray<TSubclassOf<UAttributeSet>> AttributeSetClasses;
		
		for (TObjectIterator<UClass> Iterator; Iterator; ++Iterator)
		{
			if (UClass* TestClass = *Iterator; TestClass->IsChildOf(UAttributeSet::StaticClass()))
			{
				AttributeSetClasses.Add(TestClass);
			}
		}

		/*
		 * Loop though the Curve Tables and gather data related to Attributes.
		 */
		
		for (const UCurveTable* AttributesCurveTable : CurveData)
		{
			// Loop through every row to gather data
			for (const TPair<FName, FRealCurve*>& AttributesCurveTableRow : AttributesCurveTable->GetRowMap())
			{
				FString RowName = AttributesCurveTableRow.Key.ToString();
				FString GroupName;
				FString AttributeSetClassName;
				FString AttributeName;
				FString Aux;

				RowName.Split(TEXT("."), &GroupName, &Aux);
				Aux.Split(TEXT("."), &AttributeSetClassName, &AttributeName);
				
				if (GroupName.IsEmpty() || AttributeSetClassName.IsEmpty() || AttributeName.IsEmpty())
				{
					UE_LOG(LogDanzmannAbilities, Warning, TEXT("Attribute Set Initter | Preload | Unable to parse row \"%s\" in %s. Please, make it as \"GroupName.AttributeSetClassName.AttributeName\"."), *RowName, *AttributesCurveTable->GetName());
					continue;
				}

				// Find the Attribute Set class
				TSubclassOf<UAttributeSet> AttributeSetClass = FindBestMatchingAttributeSetClass(AttributeSetClasses, AttributeSetClassName);
				if (!IsValid(AttributeSetClass))
				{
					// This is ok, we may have rows in here that don't correspond directly to attributes
					UE_LOG(LogDanzmannAbilities, Warning, TEXT("Attribute Set Initter | Preload | Unable to find proper matching between any available Attribute Set classes and \"%s\" for row \"%s\" in %s. Please, make it as \"GroupName.AttributeSetClassName.AttributeName\"."), *AttributeSetClassName, *RowName, *AttributesCurveTable->GetName());
					continue;
				}

				// Find the Attribute FProperty
				FProperty* Attribute = FindFProperty<FProperty>(*AttributeSetClass, *AttributeName);
				if (!IsSupportedProperty(Attribute))
				{
					UE_LOG(LogDanzmannAbilities, Warning, TEXT("Attribute Set Initter | Preload | Unable to find Attribute \"%s\" within Attribute Set \"%s\" for row \"%s\" in %s."), *AttributeName, *AttributeSetClassName, *RowName, *AttributesCurveTable->GetName());
					continue;
				}

				const FRealCurve* AttributeRow = AttributesCurveTableRow.Value;
				FName GroupFName = FName(*GroupName);

				FDanzmannAttributeSetInitter_Levels& Group = Groups.FindOrAdd(GroupFName);

				float FirstLevelFloat = 0.0f;
				float LastLevelFloat = 0.0f;
				AttributeRow->GetTimeRange(FirstLevelFloat, LastLevelFloat);

				const int32 FirstLevel = FMath::RoundToInt32(FirstLevelFloat);
				const int32 LastLevel = FMath::RoundToInt32(LastLevelFloat);

				// First Level in table should be 1. Only log these as warnings, as they're not dealbreakers
				if (FirstLevel != 1)
				{
					UE_LOG(LogDanzmannAbilities, Warning, TEXT("Attribute Set Initter | Preload | First Level in %s should be 1."), *AttributesCurveTable->GetName());
					break;
				}

				// Set how many Levels the current Group has
				Group.Levels.SetNum(FMath::Max(LastLevel, Group.Levels.Num()));
				
				// Temporary array to store values of an Attribute for different Levels for logging/debugging purposes 
				TArray<float> AttributeValues;

				// Loop through every Level to gather all possible values for an Attribute
				for (int32 Level = 1; Level <= LastLevel; ++Level)
				{
					// Get Attribute value for given Level
					const float AttributeValue = AttributeRow->Eval(static_cast<float>(Level));

					FDanzmannAttributeSetInitter_AttributeSets& GroupAttributeSets = Group.Levels[Level - 1];

					// Before storing the Attribute and its value in the respective Level, we need
					// to make sure there's an entry for its Attribute Set in the given Level.
					// If there isn't one yet, create it, and then store the Attribute/value pair within it
					
					if (!GroupAttributeSets.AttributeSets.Contains(AttributeSetClass))
					{
						GroupAttributeSets.AttributeSets.Add(AttributeSetClass, FDanzmannAttributeSetInitter_Attributes());
					}

					GroupAttributeSets.AttributeSets.Find(AttributeSetClass)->Attributes.Add({Attribute, AttributeValue});
					
					// Print debug info with all data from current Curve Table row
					if (UE_LOG_ACTIVE(LogDanzmannAbilities, Verbose))
					{
						AttributeValues.Add(AttributeValue);
						
						if (Level == LastLevel)
						{
							TStringBuilder<512> StringBuilder;
							StringBuilder.Append(TEXT("["));
							
							for (int32 Index = 0; Index < AttributeValues.Num(); ++Index)
							{
								StringBuilder.Appendf(TEXT("%d = %.2f"), Index + 1, AttributeValues[Index]);
								
								if (Index < AttributeValues.Num() - 1)
								{
									StringBuilder.Append(TEXT(", "));
								}
							}
							
							StringBuilder.Append(TEXT("]"));
							
							UE_LOG(LogDanzmannAbilities, Verbose, TEXT("Attribute Set Initter | Preload | %s | Group \"%s\" | Attribute Set \"%s\" | Attribute \"%s\" | Levels & Values: %s"), *AttributesCurveTable->GetName(), *GroupName, *AttributeSetClass->GetName(), *AttributeName, StringBuilder.ToString());
						}
					}
				}
			}
		}
	}

	void FDanzmannAttributeSetInitter::InitAttributeSetDefaults(UAbilitySystemComponent* AbilitySystemComponent, FName GroupName, int32 Level, bool bInitialInit) const
	{
		SCOPE_CYCLE_COUNTER(STAT_DanzmannInitAttributeSetDefaults);
		
		checkf(IsValid(AbilitySystemComponent), TEXT("[%hs] Invalid Ability System Component."), __FUNCTION__);

		UE_LOG(LogDanzmannAbilities, Log, TEXT("Attribute Set Initter | Init | Initializing data for \"%s\"..."), *AbilitySystemComponent->GetOwnerActor()->GetName());

		// Try to find data of GroupName. If not found, then try to find data for Group "Default".
		// If not found as well, just return
		
		const FDanzmannAttributeSetInitter_Levels* DefaultGroup = Groups.Find(TEXT("Default"));
		const FDanzmannAttributeSetInitter_Levels* CustomGroup = Groups.Find(GroupName);
		
		const bool bDefaultGroupValid = DefaultGroup != nullptr && DefaultGroup->ContainsLevelData(Level - 1);
		const bool bCustomGroupValid = CustomGroup != nullptr && CustomGroup->ContainsLevelData(Level - 1);
		
		if (!bDefaultGroupValid && !bCustomGroupValid) 
		{
			// No valid data for initialization available
			UE_LOG(LogDanzmannAbilities, Error, TEXT("Attribute Set Initter | Init | No data found for Groups \"Default\" and \"%s\" at Level %d."), *GroupName.ToString(), Level);
			return;	
		}
		
		for (const UAttributeSet* AttributeSet : AbilitySystemComponent->GetSpawnedAttributes())
		{
			/*
			 * Loop through every Attribute in Attribute Set.
			 * For each one, try to find a value within GroupName data.
			 * If none is found, fallback to try to find a value within the Default Group data.
			 */
			TArray<FGameplayAttribute> Attributes;
			AttributeSet->GetAttributesFromSetClass(AttributeSet->GetClass(), Attributes);

			// A value is limited by its maximum, so the new maximum has to come first
			Attributes.StableSort([](const FGameplayAttribute& Left, const FGameplayAttribute& Right)
			{
				return Left.GetName().StartsWith(TEXT("Max")) && !Right.GetName().StartsWith(TEXT("Max"));
			});
			
			UE_LOG(LogDanzmannAbilities, Verbose, TEXT("Attribute Set Initter | Init | Initializing data for Attribute Set \"%s\"..."), *AttributeSet->GetClass()->GetName());
			
			for (const FGameplayAttribute& Attribute : Attributes)
			{
				if (float CustomAttributeValue = 0.0f; bCustomGroupValid && AttributeSet->ShouldInitProperty(bInitialInit, Attribute.GetUProperty()) && CustomGroup->GetAttributeValue(AttributeSet, Attribute, Level, CustomAttributeValue))
				{
					AbilitySystemComponent->SetNumericAttributeBase(Attribute, CustomAttributeValue);
					UE_LOG(LogDanzmannAbilities, Verbose, TEXT("Attribute Set Initter | Init | Initialized Attribute \"%s\" at Level %d with value %.2f from \"%s\" Group."), *Attribute.GetName(), Level, CustomAttributeValue, *GroupName.ToString());
				}
				else if (float DefaultAttributeValue = 0.0f; bDefaultGroupValid && AttributeSet->ShouldInitProperty(bInitialInit, Attribute.GetUProperty()) && DefaultGroup->GetAttributeValue(AttributeSet, Attribute, Level, DefaultAttributeValue))
				{
					AbilitySystemComponent->SetNumericAttributeBase(Attribute, DefaultAttributeValue);
					UE_LOG(LogDanzmannAbilities, Verbose, TEXT("Attribute Set Initter | Init | Initialized Attribute \"%s\" at Level %d with value %.2f from \"Default\" Group."), *Attribute.GetName(), Level, DefaultAttributeValue);
				}
				else
				{
					UE_LOG(LogDanzmannAbilities, Verbose, TEXT("Attribute Set Initter | Init | No data found for Attribute \"%s\" at Level %d in neither \"%s\" nor \"Default\" Group."), *Attribute.GetName(), Level, *GroupName.ToString());
				}
			}
		}
		
		AbilitySystemComponent->ForceReplication();
	}

	void FDanzmannAttributeSetInitter::ApplyAttributeDefault(UAbilitySystemComponent* AbilitySystemComponent, FGameplayAttribute& InAttribute, FName GroupName, int32 Level) const
	{
		SCOPE_CYCLE_COUNTER(STAT_DanzmannInitAttributeSetDefaults);
		
		checkf(IsValid(AbilitySystemComponent), TEXT("[%hs] Invalid Ability System Component."), __FUNCTION__);

		UE_LOG(LogDanzmannAbilities, Log, TEXT("Attribute Set Initter | Apply Attribute Default | Applying %s default value for \"%s\"..."), *InAttribute.GetName(), *AbilitySystemComponent->GetOwnerActor()->GetName());

		// Try to find data of GroupName. If not found, then try to find data for Group "Default".
		// If not found as well, just return
		
		const FDanzmannAttributeSetInitter_Levels* DefaultGroup = Groups.Find(TEXT("Default"));
		const FDanzmannAttributeSetInitter_Levels* CustomGroup = Groups.Find(GroupName);
		
		const bool bDefaultGroupValid = DefaultGroup != nullptr && DefaultGroup->ContainsLevelData(Level - 1);
		const bool bCustomGroupValid = CustomGroup != nullptr && CustomGroup->ContainsLevelData(Level - 1);
		
		if (!bDefaultGroupValid && !bCustomGroupValid) 
		{
			// No valid data available
			UE_LOG(LogDanzmannAbilities, Error, TEXT("Attribute Set Initter | Apply Attribute Default | No default data found for Groups \"Default\" and \"%s\" at Level %d."), *GroupName.ToString(), Level);
			return;	
		}

		const UAttributeSet* AttributeSet = AbilitySystemComponent->GetAttributeSet(InAttribute.GetAttributeSetClass());
			
		if (float CustomAttributeValue = 0.0f; bCustomGroupValid && CustomGroup->GetAttributeValue(AttributeSet, InAttribute, Level, CustomAttributeValue))
		{
			AbilitySystemComponent->SetNumericAttributeBase(InAttribute, CustomAttributeValue);
			UE_LOG(LogDanzmannAbilities, Verbose, TEXT("Attribute Set Initter | Apply Attribute Default | Initialized Attribute \"%s\" at Level %d with value %.2f from \"%s\" Group."), *InAttribute.GetName(), Level, CustomAttributeValue, *GroupName.ToString());
		}
		else if (float DefaultAttributeValue = 0.0f; bDefaultGroupValid && DefaultGroup->GetAttributeValue(AttributeSet, InAttribute, Level, DefaultAttributeValue))
		{
			AbilitySystemComponent->SetNumericAttributeBase(InAttribute, DefaultAttributeValue);
			UE_LOG(LogDanzmannAbilities, Verbose, TEXT("Attribute Set Initter | Apply Attribute Default | Initialized Attribute \"%s\" at Level %d with value %.2f from \"Default\" Group."), *InAttribute.GetName(), Level, DefaultAttributeValue);
		}
		else
		{
			UE_LOG(LogDanzmannAbilities, Verbose, TEXT("Attribute Set Initter | Apply Attribute Default | No data found for Attribute \"%s\" at Level %d in neither \"%s\" nor \"Default\" Group."), *InAttribute.GetName(), Level, *GroupName.ToString());
		}
		
		AbilitySystemComponent->ForceReplication();
	}

	TArray<float> FDanzmannAttributeSetInitter::GetAttributeSetValues(UClass* AttributeSetClass, FProperty* AttributeProperty, FName GroupName) const
	{
		TArray<float> AttributeSetValues;
		
		const FDanzmannAttributeSetInitter_Levels* Group = Groups.Find(GroupName);
		
		if (Group == nullptr)
		{
			UE_LOG(LogDanzmannAbilities, Error, TEXT("Attribute Set Initter | Get Attribute Set Values | Unable to find Group \"%s\" within data stored during Preload."), *GroupName.ToString());
			return TArray<float>();
		}

		for (const FDanzmannAttributeSetInitter_AttributeSets& GroupAttributeSets : Group->Levels)
		{
			const FDanzmannAttributeSetInitter_Attributes* Attributes = GroupAttributeSets.AttributeSets.Find(AttributeSetClass);
			
			if (Attributes != nullptr)
			{
				for (const TPair<FProperty*, float>& Attribute : Attributes->Attributes)
				{
					checkf(Attribute.Key != nullptr, TEXT("[%hs] Invalid Attribute."), __FUNCTION__);
					
					if (Attribute.Key == AttributeProperty)
					{
						AttributeSetValues.Add(Attribute.Value);
					}
				}
			}
		}
		return AttributeSetValues;
	}

	TSubclassOf<UAttributeSet> FDanzmannAttributeSetInitter::FindBestMatchingAttributeSetClass(TArray<TSubclassOf<UAttributeSet>>& AttributeSetClasses, const FString& Name)
	{
		for (UClass* Class : AttributeSetClasses)
		{
			if (Class->GetName().Contains(Name))
			{
				return Class;
			}
		}

		return nullptr;
	}

	bool FDanzmannAttributeSetInitter::IsSupportedProperty(FProperty* Property) const
	{
		return (Property && (CastField<FNumericProperty>(Property) || FGameplayAttribute::IsGameplayAttributeDataProperty(Property)));
	}

#pragma endregion FDanzmannAttributeSetInitter
