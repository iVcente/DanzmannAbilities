// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "AttributeSet.h"
#include "CoreMinimal.h"

#include "DanzmannAttributeSet.generated.h"

#pragma region FDanzmannAttributeSetInitter

	/**
	 * Attribute Set Initter tables must have a row name with the following format:
	 * "GroupName.AttributeSetClassName.AttributeName". Like so:
	 *
	 * |------------------------------------------------------------------------------|
	 * |                  Row Name                      |  1  |  2  |  3  |  4  |  5  |
	 * |------------------------------------------------------------------------------|
	 * | Default.DanzmannAttributeSet_Health.Health     | 111 | 222 | 333 | 444 | 555 |
	 * | MyCharacter.DanzmannAttributeSet_Health.Health | 100 | 150 | 200 | 250 | 300 |
	 * |------------------------------------------------------------------------------|
	 *
	 * Levels should start at 1. Omitting a discrete Level (such as missing a Level 4 in a table with Levels 1, 2, 3 and 5) will
	 * automatically infer the value for that given Level taking into account the interpolation
	 * method chosen for the Curve Table when creating/importing it.
	 * 
	 * If specified Group is present, then their value will be used for a given Attribute. Otherwise, go with
	 * "Default" Group values.
	 * 
	 * @see more info in AttributeSet.h.
	 */
	struct FDanzmannAttributeSetInitter : public FAttributeSetInitter
	{
		public:
			/**
			 * @see more info in FAttributeSetInitter within AttributeSet.h.
			 */
			virtual void PreloadAttributeSetData(const TArray<UCurveTable*>& CurveData) override;

			/**
			 * @see more info in FAttributeSetInitter within AttributeSet.h.
			 */
			virtual void InitAttributeSetDefaults(UAbilitySystemComponent* AbilitySystemComponent, FName GroupName, int32 Level, bool bInitialInit) const override;

			/**
			 * @see more info in FAttributeSetInitter within AttributeSet.h.
			 */
			virtual void ApplyAttributeDefault(UAbilitySystemComponent* AbilitySystemComponent, FGameplayAttribute& InAttribute, FName GroupName, int32 Level) const override;

			/**
			 * @see more info in FAttributeSetInitter within AttributeSet.h.
			 */
			virtual TArray<float> GetAttributeSetValues(UClass* AttributeSetClass, FProperty* AttributeProperty, FName GroupName) const override;

		
		private:
			/**
			 * Find best matching Attribute Set class giving a name or partial one.
			 * @param AttributeSetClasses Classes to search.
			 * @param Name Name to find match.
			 * @return Best matching Attribute Set class.
			 */
			TSubclassOf<UAttributeSet> FindBestMatchingAttributeSetClass(TArray<TSubclassOf<UAttributeSet>>& AttributeSetClasses, const FString& Name);

			/**
			 * Check if given Property is part of the Attribute Set.
			 * @param Property Attribute as FProperty.
			 * @return Whether Property is part of the Attribute Set.
			 */
			bool IsSupportedProperty(FProperty* Property) const;

			/**
			 * Attributes and their values for a given Level are stored here.
			 */
			struct FDanzmannAttributeSetInitter_Attributes
			{
				/**
				 * Attribute and its value pairs. 
				 */
				TArray<TPair<FProperty*, float>> Attributes;
			};

			/**
			 * Attribute Sets and their Attributes for given Level are stored here. 
			 */
			struct FDanzmannAttributeSetInitter_AttributeSets
			{
				/**
				 * Attribute Sets and their Attributes.
				 */
				TMap<TSubclassOf<UAttributeSet>, FDanzmannAttributeSetInitter_Attributes> AttributeSets;
			};

			/**
			 * Levels for Attribute Sets/Attributes are stored here. 
			 */
			struct FDanzmannAttributeSetInitter_Levels
			{
				/**
				 * Levels for Attribute Sets/Attributes.
				 */
				TArray<FDanzmannAttributeSetInitter_AttributeSets> Levels;

				/**
				 * Check if there's data for given Level.
				 * @param Level Level to check.
				 * @return Whether there's data for Level.
				 */
				bool ContainsLevelData(const int32 Level) const
				{
					return Levels.IsValidIndex(Level);
				}

				/**
				 * Check if there's data for given Attribute Set at a given Level.
				 * @param AttributeSet Attribute Set class to check.
				 * @param Level Level to check, starting at 1.
				 * @return Whether there's data for Attribute Class at Level.
				 */
				bool ContainsAttributeSetData(const UAttributeSet* AttributeSet, const int32 Level) const
				{
					return ContainsLevelData(Level - 1) && Levels[Level - 1].AttributeSets.Contains(AttributeSet->GetClass());
				}

				/**
				 * Get the value of given Attribute at a given Level.
				 * @param AttributeSet Attribute Set that the Attribute is part of.
				 * @param Attribute Attribute to try to get value.
				 * @param Level Level of given Attribute, starting at 1.
				 * @param Value Value for given Attribute.
				 * @return Whether a value for Attribute was successfully obtained or not.
				 */
				bool GetAttributeValue(const UAttributeSet* AttributeSet, const FGameplayAttribute& Attribute, const int32 Level, float& Value) const
				{
					Value = -1.0f;

					// Rows can have different numbers of Levels, so an Attribute Set may have no data at a Level the Group has
					if (ContainsAttributeSetData(AttributeSet, Level))
					{
						const TPair<FProperty*, float>* AttributeKeyValue = Levels[Level - 1].AttributeSets.Find(AttributeSet->GetClass())->Attributes.FindByPredicate(
							[Attribute]
						    (const TPair<FProperty*, float> Pair)
							{
								return Pair.Key == Attribute.GetUProperty();
							}
						);
						
						if (AttributeKeyValue != nullptr)
						{
							Value = AttributeKeyValue->Value;	
							return true;
						}
					}
					
					return false;
				}
			};

			/**
			 * Levels, Attribute Sets and Attributes data are segmented and stored by Groups.
			 */
			TMap<FName, FDanzmannAttributeSetInitter_Levels> Groups;
	};

#pragma endregion FDanzmannAttributeSetInitter

/**
 * Base class for all Attribute Sets.
 */
UCLASS()
class DANZMANNABILITIES_API UDanzmannAttributeSet : public UAttributeSet
{
	GENERATED_BODY()
};
