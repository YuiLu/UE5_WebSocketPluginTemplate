// Copyright Epic Games, Inc. All Rights Reserved.

#include "WebSocketTemplate.h"
#include "Features/IModularFeatures.h"
#include "Features/EditorFeatures.h"
#include "Features/IPluginsEditorFeature.h"
#include "Interfaces/IPluginManager.h"

#define LOCTEXT_NAMESPACE "FWebSocketTemplateModule"

void FWebSocketTemplateModule::StartupModule()
{
	// Register plugin template
	RegisterPluginTemplates();
}

void FWebSocketTemplateModule::ShutdownModule()
{
	// Unregister plugin template
	UnregisterPluginTemplates();
}

void FWebSocketTemplateModule::RegisterPluginTemplates()
{
	// Check if PluginsEditor feature is available
	if (!IModularFeatures::Get().IsModularFeatureAvailable(EditorFeatures::PluginsEditor))
	{
		return;
	}
	
	// Get the plugin's base directory
	TSharedPtr<IPlugin> ThisPlugin = IPluginManager::Get().FindPlugin(TEXT("WebSocketTemplate"));
	if (!ThisPlugin.IsValid())
	{
		return;
	}
	
	FString PluginBaseDir = ThisPlugin->GetBaseDir();
	FString TemplatePath = PluginBaseDir / TEXT("Templates") / TEXT("WebSocketIPC");
	
	// Check if template directory exists
	if (!FPaths::DirectoryExists(TemplatePath))
	{
		UE_LOG(LogTemp, Warning, TEXT("WebSocketTemplate: Template directory not found at %s"), *TemplatePath);
		return;
	}
	
	// Create plugin template description
	PluginTemplate = MakeShared<FPluginTemplateDescription>(
		LOCTEXT("WebSocketIPCTemplateName", "WebSocket IPC"),
		LOCTEXT("WebSocketIPCTemplateDescription", "A plugin template for WebSocket IPC communication with external Python scripts. Includes toolbar button, project settings, and sample Python server."),
		TemplatePath,
		/*bCanContainContent=*/ false,
		EHostType::Editor
	);
	
	// Set sort priority (higher values go to the top of the list)
	PluginTemplate->SortPriority = 50;
	
	// Register with the plugin editor
	IPluginsEditorFeature& PluginEditor = IModularFeatures::Get().GetModularFeature<IPluginsEditorFeature>(EditorFeatures::PluginsEditor);
	PluginEditor.RegisterPluginTemplate(PluginTemplate.ToSharedRef());
	
	UE_LOG(LogTemp, Log, TEXT("WebSocketTemplate: Registered WebSocket IPC plugin template"));
}

void FWebSocketTemplateModule::UnregisterPluginTemplates()
{
	if (!PluginTemplate.IsValid())
	{
		return;
	}
	
	if (!IModularFeatures::Get().IsModularFeatureAvailable(EditorFeatures::PluginsEditor))
	{
		return;
	}
	
	IPluginsEditorFeature& PluginEditor = IModularFeatures::Get().GetModularFeature<IPluginsEditorFeature>(EditorFeatures::PluginsEditor);
	PluginEditor.UnregisterPluginTemplate(PluginTemplate.ToSharedRef());
	
	PluginTemplate.Reset();
	
	UE_LOG(LogTemp, Log, TEXT("WebSocketTemplate: Unregistered WebSocket IPC plugin template"));
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FWebSocketTemplateModule, WebSocketTemplate)
