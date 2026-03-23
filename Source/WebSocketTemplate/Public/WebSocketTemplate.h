// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

struct FPluginTemplateDescription;

class FWebSocketTemplateModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	
private:
	/** Register WebSocket IPC plugin template */
	void RegisterPluginTemplates();
	
	/** Unregister WebSocket IPC plugin template */
	void UnregisterPluginTemplates();

private:
	/** Plugin template description for registration */
	TSharedPtr<FPluginTemplateDescription> PluginTemplate;
};
