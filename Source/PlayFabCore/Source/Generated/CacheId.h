// Copyright (c) Microsoft Corporation
// Licensed under the MIT license. See LICENSE file in the project root for full license information.

#if !defined(__cplusplus)
#error C++11 required
#endif

#pragma once

namespace PlayFab
{

/// <summary>
/// Internal cacheId used by libHttpClient for Retry-After caching
/// </summary>
enum class CacheId : uint32_t
{
    AuthenticationLoginWithAndroidDeviceID = 1001,
    AuthenticationLoginWithApple = 1002,
    AuthenticationLoginWithBattleNet = 1003,
    AuthenticationLoginWithCustomID = 1004,
    AuthenticationLoginWithEmailAddress = 1005,
    AuthenticationLoginWithFacebook = 1006,
    AuthenticationLoginWithFacebookInstantGamesId = 1007,
    AuthenticationLoginWithGameCenter = 1008,
    AuthenticationLoginWithGoogleAccount = 1009,
    AuthenticationLoginWithGooglePlayGamesServices = 1010,
    AuthenticationLoginWithIOSDeviceID = 1011,
    AuthenticationLoginWithKongregate = 1012,
    AuthenticationLoginWithNintendoServiceAccount = 1013,
    AuthenticationLoginWithNintendoSwitchDeviceId = 1014,
    AuthenticationLoginWithOpenIdConnect = 1015,
    AuthenticationLoginWithPlayFab = 1016,
    AuthenticationLoginWithPSN = 1017,
    AuthenticationLoginWithSteam = 1018,
    AuthenticationLoginWithTwitch = 1019,
    AuthenticationLoginWithXbox = 1020,
    AuthenticationRegisterPlayFabUser = 1021,
    AuthenticationServerLoginWithAndroidDeviceID = 1022,
    AuthenticationServerLoginWithBattleNet = 1023,
    AuthenticationServerLoginWithCustomID = 1024,
    AuthenticationServerLoginWithIOSDeviceID = 1025,
    AuthenticationServerLoginWithNintendoServiceAccount = 1026,
    AuthenticationServerLoginWithPSN = 1027,
    AuthenticationServerLoginWithServerCustomId = 1028,
    AuthenticationServerLoginWithSteamId = 1029,
    AuthenticationServerLoginWithTwitch = 1030,
    AuthenticationServerLoginWithXbox = 1031,
    AuthenticationServerLoginWithXboxId = 1032,
    AuthenticationAuthenticateGameServerWithCustomId = 1033,
    AuthenticationDelete = 1034,
    AuthenticationGetEntity = 1035,
    AuthenticationGetEntityWithSecretKey = 1036,
    AuthenticationValidateEntityToken = 1037,
    EventsDeleteDataConnection = 1038,
    EventsGetDataConnection = 1039,
    EventsListDataConnections = 1040,
    EventsSetDataConnection = 1041,
    EventsSetDataConnectionActive = 1042,
    EventsWriteEvents = 1043,
    EventsWriteTelemetryEvents = 1044,
};

} // namespace PlayFab
