// Copyright Epic Games, Inc. All Rights Reserved.

#include "PLUGIN_NAME.h"
#include "PLUGIN_NAMEStyle.h"
#include "PLUGIN_NAMECommands.h"
#include "PLUGIN_NAMESettings.h"
#include "Misc/MessageDialog.h"
#include "ToolMenus.h"
#include "ISettingsModule.h"
#include "ISettingsSection.h"
#include "WebSocketsModule.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonReader.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"

static const FName PLUGIN_NAMETabName("PLUGIN_NAME");

#define LOCTEXT_NAMESPACE "FPLUGIN_NAMEModule"

void FPLUGIN_NAMEModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	
	FPLUGIN_NAMEStyle::Initialize();
	FPLUGIN_NAMEStyle::ReloadTextures();

	FPLUGIN_NAMECommands::Register();
	
	PluginCommands = MakeShareable(new FUICommandList);

	PluginCommands->MapAction(
		FPLUGIN_NAMECommands::Get().PluginAction,
		FExecuteAction::CreateRaw(this, &FPLUGIN_NAMEModule::PluginButtonClicked),
		FCanExecuteAction());

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FPLUGIN_NAMEModule::RegisterMenus));

	// Register settings in Project Settings
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->RegisterSettings(
			"Project",
			"Plugins",
			"PLUGIN_NAME",
			LOCTEXT("PLUGIN_NAMESettingsName", "PLUGIN_NAME"),
			LOCTEXT("PLUGIN_NAMESettingsDescription", "Configure WebSocket server connection settings"),
			UPLUGIN_NAMESettings::Get()
		);
	}
}

void FPLUGIN_NAMEModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	// Cleanup WebSocket
	CleanupWebSocket();

	// Unregister settings
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->UnregisterSettings("Project", "Plugins", "PLUGIN_NAME");
	}

	UToolMenus::UnRegisterStartupCallback(this);

	UToolMenus::UnregisterOwner(this);

	FPLUGIN_NAMEStyle::Shutdown();

	FPLUGIN_NAMECommands::Unregister();
}

void FPLUGIN_NAMEModule::PluginButtonClicked()
{
	const UPLUGIN_NAMESettings* Settings = UPLUGIN_NAMESettings::Get();
	
	// Store the message to send
	PendingMessage = Settings->DefaultMessage;
	
	// If already connected, send message directly
	if (bIsConnected && WebSocket.IsValid() && WebSocket->IsConnected())
	{
		// Send JSON message
		TMap<FString, FString> Params;
		Params.Add(TEXT("message"), PendingMessage);
		SendJsonMessage(TEXT("echo"), Params);
		ShowNotification(FString::Printf(TEXT("Message sent: %s"), *PendingMessage), true);
	}
	else
	{
		// Connect first, then send
		ShowNotification(FString::Printf(TEXT("Connecting to %s..."), *Settings->GetWebSocketURL()), true);
		InitWebSocket();
	}
}

void FPLUGIN_NAMEModule::InitWebSocket()
{
	// Cleanup existing connection
	CleanupWebSocket();
	
	const UPLUGIN_NAMESettings* Settings = UPLUGIN_NAMESettings::Get();
	const FString WebSocketURL = Settings->GetWebSocketURL();
	
	// Ensure WebSockets module is loaded
	if (!FModuleManager::Get().IsModuleLoaded("WebSockets"))
	{
		FModuleManager::Get().LoadModule("WebSockets");
	}
	
	// Create WebSocket connection
	WebSocket = FWebSocketsModule::Get().CreateWebSocket(WebSocketURL, TEXT("ws"));
	
	if (!WebSocket.IsValid())
	{
		ShowNotification(TEXT("Failed to create WebSocket"), false);
		return;
	}
	
	// Bind event handlers
	WebSocket->OnConnected().AddRaw(this, &FPLUGIN_NAMEModule::OnWebSocketConnected);
	WebSocket->OnConnectionError().AddRaw(this, &FPLUGIN_NAMEModule::OnWebSocketConnectionError);
	WebSocket->OnClosed().AddRaw(this, &FPLUGIN_NAMEModule::OnWebSocketClosed);
	WebSocket->OnMessage().AddRaw(this, &FPLUGIN_NAMEModule::OnWebSocketMessage);
	
	// Connect
	WebSocket->Connect();
}

void FPLUGIN_NAMEModule::CleanupWebSocket()
{
	if (WebSocket.IsValid())
	{
		// Unbind all delegates before closing
		WebSocket->OnConnected().RemoveAll(this);
		WebSocket->OnConnectionError().RemoveAll(this);
		WebSocket->OnClosed().RemoveAll(this);
		WebSocket->OnMessage().RemoveAll(this);
		
		if (WebSocket->IsConnected())
		{
			WebSocket->Close();
		}
		
		WebSocket.Reset();
	}
	
	bIsConnected = false;
}

void FPLUGIN_NAMEModule::SendWebSocketMessage(const FString& Message)
{
	if (WebSocket.IsValid() && WebSocket->IsConnected())
	{
		WebSocket->Send(Message);
	}
}

void FPLUGIN_NAMEModule::SendJsonMessage(const FString& Command, const TMap<FString, FString>& Params)
{
	if (!WebSocket.IsValid() || !WebSocket->IsConnected())
	{
		return;
	}
	
	// Create JSON object
	TSharedPtr<FJsonObject> JsonObject = MakeShareable(new FJsonObject);
	JsonObject->SetStringField(TEXT("command"), Command);
	
	// Add parameters
	for (const auto& Param : Params)
	{
		JsonObject->SetStringField(Param.Key, Param.Value);
	}
	
	// Serialize to string
	FString JsonString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString);
	FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer);
	
	// Send
	WebSocket->Send(JsonString);
}

void FPLUGIN_NAMEModule::OnWebSocketConnected()
{
	bIsConnected = true;
	ShowNotification(TEXT("WebSocket Connected!"), true);
	
	// Send pending message if any
	if (!PendingMessage.IsEmpty())
	{
		TMap<FString, FString> Params;
		Params.Add(TEXT("message"), PendingMessage);
		SendJsonMessage(TEXT("echo"), Params);
		ShowNotification(FString::Printf(TEXT("Message sent: %s"), *PendingMessage), true);
		PendingMessage.Empty();
	}
}

void FPLUGIN_NAMEModule::OnWebSocketConnectionError(const FString& Error)
{
	bIsConnected = false;
	ShowNotification(FString::Printf(TEXT("Connection Error: %s"), *Error), false);
	
	// Show detailed dialog for error
	FText DialogText = FText::Format(
		LOCTEXT("WebSocketConnectionErrorText", "Failed to connect to WebSocket server.\n\nError: {0}\n\nMake sure the Python server is running:\n1. Open terminal in plugin's Python folder\n2. Run: python websocket_server.py"),
		FText::FromString(Error)
	);
	FMessageDialog::Open(EAppMsgType::Ok, DialogText);
}

void FPLUGIN_NAMEModule::OnWebSocketClosed(int32 StatusCode, const FString& Reason, bool bWasClean)
{
	bIsConnected = false;
	ShowNotification(FString::Printf(TEXT("WebSocket Closed (Code: %d)"), StatusCode), true);
}

void FPLUGIN_NAMEModule::OnWebSocketMessage(const FString& Message)
{
	// Parse JSON response
	TSharedPtr<FJsonObject> JsonObject;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Message);
	
	if (FJsonSerializer::Deserialize(Reader, JsonObject) && JsonObject.IsValid())
	{
		FString Status;
		FString ResponseMessage;
		
		if (JsonObject->TryGetStringField(TEXT("status"), Status))
		{
			JsonObject->TryGetStringField(TEXT("message"), ResponseMessage);
			
			if (Status == TEXT("success"))
			{
				// Show success notification with received message
				ShowNotification(FString::Printf(TEXT("Server Response: %s"), *ResponseMessage), true);
				
				// Also show in message dialog for better visibility
				FText DialogText = FText::Format(
					LOCTEXT("WebSocketMessageReceivedText", "Message received from Python server:\n\n{0}"),
					FText::FromString(ResponseMessage)
				);
				FMessageDialog::Open(EAppMsgType::Ok, DialogText);
			}
			else if (Status == TEXT("error"))
			{
				ShowNotification(FString::Printf(TEXT("Server Error: %s"), *ResponseMessage), false);
			}
		}
	}
	else
	{
		// Raw message (not JSON)
		ShowNotification(FString::Printf(TEXT("Raw Message: %s"), *Message), true);
	}
}

void FPLUGIN_NAMEModule::ShowNotification(const FString& Message, bool bSuccess)
{
	FNotificationInfo Info(FText::FromString(Message));
	Info.bFireAndForget = true;
	Info.FadeOutDuration = 2.0f;
	Info.ExpireDuration = 4.0f;
	
	if (bSuccess)
	{
		Info.Image = FCoreStyle::Get().GetBrush(TEXT("Icons.SuccessWithColor"));
	}
	else
	{
		Info.Image = FCoreStyle::Get().GetBrush(TEXT("Icons.ErrorWithColor"));
	}
	
	FSlateNotificationManager::Get().AddNotification(Info);
}

void FPLUGIN_NAMEModule::RegisterMenus()
{
	// Owner will be used for cleanup in call to UToolMenus::UnregisterOwner
	FToolMenuOwnerScoped OwnerScoped(this);

	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
		{
			FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");
			Section.AddMenuEntryWithCommandList(FPLUGIN_NAMECommands::Get().PluginAction, PluginCommands);
		}
	}

	{
		UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
		{
			FToolMenuSection& Section = ToolbarMenu->FindOrAddSection("PluginTools");
			{
				FToolMenuEntry& Entry = Section.AddEntry(FToolMenuEntry::InitToolBarButton(FPLUGIN_NAMECommands::Get().PluginAction));
				Entry.SetCommandList(PluginCommands);
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FPLUGIN_NAMEModule, PLUGIN_NAME)
