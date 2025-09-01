//
// Created by olokr on 31.08.2025.
//

#ifndef OLOPROXX_STEAMINFO_H
#define OLOPROXX_STEAMINFO_H

#include "tier0/basetypes.h"

typedef uint32 AppId_t;

// steam.inf information.
struct SteamInfVersionInfo_t
{
	int32 ClientVersion;		// PatchVersion
	int32 ServerVersion;		// ServerVersion
	char  szVersionString[ 32 ];	// PatchVersion string
	char  szProductString[ 32 ];	// ProductName string

	AppId_t AppID;			// Steam AppID. Read from steam.inf(AppID) or gameinfo.txt(SteamAppId)
	AppId_t ServerAppID;		// ServerAppID. Used for dedicated server crash reporting.
};

#define GET_STEAM_INF_IDVERSION_INFO_VERSION "GetSteamInfIDVersionInfo"

#endif // OLOPROXX_STEAMINFO_H
