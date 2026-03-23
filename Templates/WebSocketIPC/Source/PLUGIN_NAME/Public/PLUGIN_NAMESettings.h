// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "PLUGIN_NAMESettings.generated.h"

/**
 * Settings for PLUGIN_NAME plugin
 * Configure WebSocket server connection parameters
 */
UCLASS(config=Editor, defaultconfig)
class UPLUGIN_NAMESettings : public UObject
{
	GENERATED_BODY()

public:
	UPLUGIN_NAMESettings();

	/** Get the singleton settings object */
	static UPLUGIN_NAMESettings* Get();

	//~ Server Settings

	/** WebSocket server IP address */
	UPROPERTY(config, EditAnywhere, Category = "Server Settings", meta = (DisplayName = "Server Address"))
	FString ServerAddress = TEXT("127.0.0.1");

	/** WebSocket server port */
	UPROPERTY(config, EditAnywhere, Category = "Server Settings", meta = (ClampMin = "1", ClampMax = "65535", UIMin = "1", UIMax = "65535"))
	int32 ServerPort = 8765;

	/** Get the full WebSocket URL */
	FString GetWebSocketURL() const
	{
		return FString::Printf(TEXT("ws://%s:%d"), *ServerAddress, ServerPort);
	}

	//~ Message Settings

	/** Default message to send when toolbar button is clicked */
	UPROPERTY(config, EditAnywhere, Category = "Message Settings", meta = (DisplayName = "Default Message"))
	FString DefaultMessage = TEXT("Hello from UE5!");

	/** Whether to automatically connect on button click */
	UPROPERTY(config, EditAnywhere, Category = "Message Settings", meta = (DisplayName = "Auto Connect"))
	bool bAutoConnect = true;

	/** Connection timeout in seconds */
	UPROPERTY(config, EditAnywhere, Category = "Message Settings", meta = (ClampMin = "1", ClampMax = "60", UIMin = "1", UIMax = "60", DisplayName = "Connection Timeout (seconds)"))
	int32 ConnectionTimeout = 10;
};
