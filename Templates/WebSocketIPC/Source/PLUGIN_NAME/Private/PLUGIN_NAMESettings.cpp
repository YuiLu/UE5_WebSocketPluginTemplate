// Copyright Epic Games, Inc. All Rights Reserved.

#include "PLUGIN_NAMESettings.h"

UPLUGIN_NAMESettings::UPLUGIN_NAMESettings()
{
}

UPLUGIN_NAMESettings* UPLUGIN_NAMESettings::Get()
{
	static UPLUGIN_NAMESettings* Settings = nullptr;
	
	if (!Settings)
	{
		Settings = GetMutableDefault<UPLUGIN_NAMESettings>();
	}
	
	return Settings;
}
