// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"
#include "IWebSocket.h"

class FToolBarBuilder;
class FMenuBuilder;

class FPLUGIN_NAMEModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	
	/** This function will be bound to Command. */
	void PluginButtonClicked();
	
private:

	void RegisterMenus();

	//~ WebSocket Functions
	
	/** Initialize WebSocket connection */
	void InitWebSocket();
	
	/** Cleanup WebSocket connection */
	void CleanupWebSocket();
	
	/** Send a message via WebSocket */
	void SendWebSocketMessage(const FString& Message);
	
	/** Send JSON message via WebSocket */
	void SendJsonMessage(const FString& Command, const TMap<FString, FString>& Params);

	//~ WebSocket Event Handlers
	
	void OnWebSocketConnected();
	void OnWebSocketConnectionError(const FString& Error);
	void OnWebSocketClosed(int32 StatusCode, const FString& Reason, bool bWasClean);
	void OnWebSocketMessage(const FString& Message);

	//~ Helper Functions
	
	/** Show notification in editor */
	void ShowNotification(const FString& Message, bool bSuccess = true);

private:
	TSharedPtr<class FUICommandList> PluginCommands;
	
	/** WebSocket instance */
	TSharedPtr<IWebSocket> WebSocket;
	
	/** Flag to track connection status */
	bool bIsConnected = false;
	
	/** Pending message to send after connection */
	FString PendingMessage;
};
