// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FDanzmannAbilitiesEditorModule : public IModuleInterface
{
	public:
		/**
		 * @see more info in ModuleInterface.h. 
		 */
		virtual void StartupModule() override;

		/**
		 * @see more info in ModuleInterface.h. 
		 */
		virtual void ShutdownModule() override;

	private:
		/**
		 * Callback to before PIE begins.
		 * Primarily used to reload Attribute Set Initter data by
		 * looking up at the already loaded Curve Tables. This allows
		 * modifying the Curve Tables and using updated values without
		 * needing to restart the Editor.
		 * @param bIsSimulating Whether Simulate is active or not.
		 */
		void HandlePreBeginPie(bool bIsSimulating);

		/**
		 * Handle to store BeginPIE delegate bind.
		 */
		FDelegateHandle BeginPieDelegateHandle;
};
