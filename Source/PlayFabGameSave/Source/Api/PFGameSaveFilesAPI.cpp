// Copyright (C) Microsoft Corporation. All rights reserved.
#include "stdafx.h"
#include "ApiHelpers.h"
#include "DownloadAsyncProvider.h"
#include "UploadAsyncProvider.h"
#include "FileResetCloudAsyncProvider.h"
#include "PFGameSaveFilesForDebug.h"
#include "GameSaveServiceMock.h"

#include "../Source/Platform/PFGameSaveFilesAPIProvider.h"
#include "SdkVersion.h"

using namespace PlayFab;
using namespace PlayFab::GameSave;

template<typename TWork>
inline HRESULT GSApiImpl(const char* apiIdentity, TWork&& work) noexcept
{
    try
    {
        SharedPtr<GameSaveGlobalState> state;
        RETURN_IF_FAILED(GameSaveGlobalState::Get(state));

        return work(*state);
    }
    catch (...)
    {
        TRACE_WARNING("[0x%08X] Exception reached api boundary %s\n    %s:%u", E_FAIL, apiIdentity, __FILE__, __LINE__);
        return CurrentExceptionToHR();
    }
}

// Result-retrieval entry points must not be gated on global state still being alive.
//
// The completion status of a finished operation lives in the caller's own XAsyncBlock, not in
// GameSaveGlobalState. Requiring live global state to read it meant that once a title called
// PFGameSaveFilesUninitializeAsync - which clears the global state pointer at the START of
// cleanup, not the end - every *Result call returned E_PF_GAMESAVE_NOT_INITIALIZED, overwriting
// and permanently masking the real error an already-completed operation had recorded. Titles that
// uninitialize on suspend hit this for any upload still in flight, and the error they reported
// told them nothing about why the upload actually failed.
//
// The provider is still preferred when it is available, because some platforms (GRTS) forward the
// result across a process boundary rather than reading the block directly. Only when global state
// is gone do we fall back to reading the block, which is exactly the case that used to fail.
template<typename TWork>
inline HRESULT GSResultApiImpl(const char* apiIdentity, XAsyncBlock* async, TWork&& work) noexcept
{
    try
    {
        RETURN_HR_INVALIDARG_IF_NULL(async);

        SharedPtr<GameSaveGlobalState> state;
        if (FAILED(GameSaveGlobalState::Get(state)))
        {
            return XAsyncGetStatus(async, false);
        }

        return work(*state);
    }
    catch (...)
    {
        TRACE_WARNING("[0x%08X] Exception reached api boundary %s\n    %s:%u", E_FAIL, apiIdentity, __FILE__, __LINE__);
        return CurrentExceptionToHR();
    }
}

PF_API PFGameSaveFilesInitialize(_In_ PFGameSaveInitArgs* args) noexcept
{
    try
    {
        TRACE_INFORMATION("[GAME SAVE] PFGameSaveFilesInitialize - SDK Version: %s", PlayFab::sdkVersion);
        RETURN_HR_INVALIDARG_IF_NULL(args);
        RETURN_IF_FAILED(GameSaveGlobalState::Create(nullptr, args->options, args->backgroundQueue));
        SharedPtr<GameSaveGlobalState> state;
        RETURN_IF_FAILED(GameSaveGlobalState::Get(state));

        HRESULT hr = state->ApiProvider().Initialize(args);
        if (FAILED(hr))
        {
            // Cleanup global state if initialization failed
            XAsyncBlock async{};
            async.context = nullptr;
            async.queue = args->backgroundQueue;
            RETURN_IF_FAILED(GameSaveGlobalState::CleanupAsync(&async));
            XAsyncGetStatus(&async, true);
            return hr;
        }

        return S_OK;
    }
    catch (...)
    {
        TRACE_WARNING("[0x%08X] Exception reached api boundary PFGameSaveFilesInitialize\n    %s:%u", E_FAIL, __FILE__, __LINE__);
        return CurrentExceptionToHR();
    }
}

PF_API PFGameSaveFilesUninitializeAsync(
    _Inout_ XAsyncBlock* async
    ) noexcept
{
    return GSApiImpl("PFGameSaveFilesUninitializeAsync", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(async);
        return state.ApiProvider().UninitializeAsync(async);
    });    
}

PF_API PFGameSaveFilesUninitializeResult(
    _Inout_ XAsyncBlock* async
    ) noexcept
{
    return XAsyncGetStatus(async, false);
}

PF_API PFGameSaveFilesSetActiveDeviceChangedCallback(
    _In_opt_ XTaskQueueHandle callbackQueue,
    _In_ PFGameSaveFilesActiveDeviceChangedCallback* callback, 
    _In_opt_ void* context
    ) noexcept
{
    return GSApiImpl("PFGameSaveFilesSetActiveDeviceChangedCallback", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetActiveDeviceChangedCallback(callbackQueue, callback, context);
    });
}

PF_API PFGameSaveFilesSetUiCallbacks(
    _In_ PFGameSaveUICallbacks* callbacks
) noexcept
{
    return GSApiImpl("PFGameSaveFilesSetUiCallbacks", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(callbacks);
        return state.ApiProvider().SetUiCallbacks(callbacks);
    });
}

PF_API PFGameSaveFilesUiProgressGetProgress(
    _In_ PFLocalUserHandle localUserHandle, 
    _Out_opt_ PFGameSaveFilesSyncState* syncState, 
    _Out_opt_ uint64_t* current, 
    _Out_opt_ uint64_t* total)
{
    return GSApiImpl("PFGameSaveFilesUiProgressGetProgress", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().UiProgressGetProgress(localUserHandle, syncState, current, total);
    });
    
}

PF_API PFGameSaveFilesGetFolderSize(
    _In_ PFLocalUserHandle localUserHandle,
    _Out_ size_t* saveRootFolderSize
) noexcept
{
    return GSApiImpl("PFGameSaveFilesGetFolderSize", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(saveRootFolderSize);
        return state.ApiProvider().GetFolderSize(localUserHandle, saveRootFolderSize);
    });
}

PF_API PFGameSaveFilesGetFolder(
    _In_ PFLocalUserHandle localUserHandle,
    _In_ size_t saveRootFolderSize,
    _Out_writes_(saveRootFolderSize) char* saveRootFolderBuffer,
    _Out_opt_ size_t* saveRootFolderUsed
) noexcept
{
    return GSApiImpl("PFGameSaveFilesGetFolder", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().GetFolder(localUserHandle, saveRootFolderSize, saveRootFolderBuffer, saveRootFolderUsed);
    });
}

PF_API PFGameSaveFilesAddUserWithUiAsync(
    _In_ PFLocalUserHandle localUserHandle,
    _In_ PFGameSaveFilesAddUserOptions options,
    _Inout_ XAsyncBlock* async) noexcept
{
    return GSApiImpl("PFGameSaveFilesAddUserWithUiAsync", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(localUserHandle);
        RETURN_HR_INVALIDARG_IF_NULL(async);

        // Validate that at most one rollback flag is specified; both rollback bits together are invalid
        uint32_t optionBits = static_cast<uint32_t>(options);
        const uint32_t rollbackMask = static_cast<uint32_t>(PFGameSaveFilesAddUserOptions::RollbackToLastKnownGood) |
            static_cast<uint32_t>(PFGameSaveFilesAddUserOptions::RollbackToLastConflict);
        uint32_t selectedRollback = optionBits & rollbackMask;
        if (selectedRollback == rollbackMask)
        {
            return E_INVALIDARG; // both rollback flags set
        }
        
        return state.ApiProvider().AddUserWithUiAsync(localUserHandle, options, async);
    });
}

PF_API PFGameSaveFilesAddUserWithUiResult(
    _Inout_ XAsyncBlock* async
    ) noexcept
{
    return GSResultApiImpl("PFGameSaveFilesAddUserWithUiResult", async, [&](GameSaveGlobalState& state) {
        return state.ApiProvider().AddUserWithUiResult(async);
    });
}

PF_API PFGameSaveFilesGetRemainingQuota(
    _In_ PFLocalUserHandle localUserHandle,
    _Out_ int64_t* remainingQuota) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(remainingQuota);
    return GSApiImpl("PFGameSaveFilesGetRemainingQuota", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().GetRemainingQuota(localUserHandle, remainingQuota);
    });
}

PF_API PFGameSaveFilesIsConnectedToCloud(
    _In_ PFLocalUserHandle localUserHandle,
    _Out_ bool* isConnectedToCloud) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(isConnectedToCloud);
    return GSApiImpl("PFGameSaveFilesIsConnectedToCloud", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().IsConnectedToCloud(localUserHandle, isConnectedToCloud);
    });
}

PF_API PFGameSaveFilesUploadWithUiAsync(
    _In_ PFLocalUserHandle localUserHandle,
    _In_ PFGameSaveFilesUploadOption option,
    _Inout_ XAsyncBlock* async
    ) noexcept
{
    return GSApiImpl("PFGameSaveFilesUploadWithUiAsync", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(localUserHandle);
        RETURN_HR_INVALIDARG_IF_NULL(async);
        return state.ApiProvider().UploadWithUiAsync(localUserHandle, option, async);
    });
}

PF_API PFGameSaveFilesUploadWithUiResult(
    _Inout_ XAsyncBlock* async
    ) noexcept
{
    return GSResultApiImpl("PFGameSaveFilesUploadWithUiResult", async, [&](GameSaveGlobalState& state) {
        return state.ApiProvider().UploadWithUiResult(async);
    });
}

PF_API PFGameSaveFilesSetSaveDescriptionAsync(
    _In_ PFLocalUserHandle localUserHandle,
    _In_ const char* shortSaveDescription,
    _In_ XAsyncBlock* async
) noexcept
{
    return GSApiImpl("PFGameSaveFilesSetSaveDescriptionAsync", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(localUserHandle);
        RETURN_HR_INVALIDARG_IF_NULL(shortSaveDescription);
        RETURN_HR_INVALIDARG_IF_NULL(async);
        // The description is Base64 encoded before it goes on the wire and the service rejects a
        // ManifestDescription longer than 1024 characters. Reject oversized input here rather than
        // caching a value that can never be uploaded.
        if (strlen(shortSaveDescription) > PF_GAMESAVE_MAX_SHORT_SAVE_DESCRIPTION_LENGTH)
        {
            return E_INVALIDARG;
        }
        return state.ApiProvider().SetSaveDescriptionAsync(localUserHandle, shortSaveDescription, async);
    }); 
}

PF_API PFGameSaveFilesSetSaveDescriptionResult(
    _Inout_ XAsyncBlock* async
) noexcept
{
    return GSResultApiImpl("PFGameSaveFilesSetSaveDescriptionResult", async, [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetSaveDescriptionResult(async);
    });
}

PF_API PFGameSaveFilesSetUiProgressResponse(_In_ PFLocalUserHandle localUserHandle, _In_ PFGameSaveFilesUiProgressUserAction action)
{
    return GSApiImpl("PFGameSaveFilesSetUiProgressResponse", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetUiProgressResponse(localUserHandle, action);
    });
}

PF_API PFGameSaveFilesSetUiSyncFailedResponse(_In_ PFLocalUserHandle localUserHandle, _In_ PFGameSaveFilesUiSyncFailedUserAction action)
{
    return GSApiImpl("PFGameSaveFilesSetUiSyncFailedResponse", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetUiSyncFailedResponse(localUserHandle, action);
    });
}

PF_API PFGameSaveFilesSetUiActiveDeviceContentionResponse(_In_ PFLocalUserHandle localUserHandle, _In_ PFGameSaveFilesUiActiveDeviceContentionUserAction action)
{
    return GSApiImpl("PFGameSaveFilesSetUiActiveDeviceContentionResponse", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetUiActiveDeviceContentionResponse(localUserHandle, action);
    });
}

PF_API PFGameSaveFilesSetUiConflictResponse(_In_ PFLocalUserHandle localUserHandle, _In_ PFGameSaveFilesUiConflictUserAction action)
{
    return GSApiImpl("PFGameSaveFilesSetUiConflictResponse", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetUiConflictResponse(localUserHandle, action);
    });
}

PF_API PFGameSaveFilesSetUiOutOfStorageResponse(_In_ PFLocalUserHandle localUserHandle, _In_ PFGameSaveFilesUiOutOfStorageUserAction action)
{
    return GSApiImpl("PFGameSaveFilesSetUiOutOfStorageResponse", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetUiOutOfStorageResponse(localUserHandle, action);
    });
}

PF_API PFGameSaveFilesSetMockDeviceIdForDebug(_In_ const char* deviceId)
{
    return GSApiImpl("PFGameSaveFilesSetMockDeviceIdForDebug", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(deviceId);
        return state.ApiProvider().SetMockDeviceIdForDebug(deviceId);
    });
}

PF_API PFGameSaveFilesSetMockRootFolderForDebug(_In_ const char* rootFolder)
{
    RETURN_HR_INVALIDARG_IF_NULL(rootFolder);
    return GSApiImpl("PFGameSaveFilesSetMockRootFolderForDebug", [&](GameSaveGlobalState& state) {
        state.SetDebugRootFolderOverride(rootFolder);
        return S_OK;
    });
}

PF_API PFGameSaveFilesSetMockManifestOffsetForDebug(_In_ size_t offset)
{
    return GSApiImpl("PFGameSaveFilesSetMockManifestOffsetForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetMockManifestOffsetForDebug(offset);
    });
}

PF_API PFGameSaveFilesSetMockDataFolderForDebug(_In_opt_ const char* mockDataFolder)
{
    return GSApiImpl("PFGameSaveFilesSetMockDataFolderForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetMockDataFolderForDebug(mockDataFolder);
    }); 
}

PF_API PFGameSaveFilesGetStatsJsonSizeForDebug(_In_ PFLocalUserHandle localUserHandle, _Out_ size_t* jsonSize) noexcept
{
    return GSApiImpl("PFGameSaveFilesGetStatsJsonSizeForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().GetStatsJsonSizeForDebug(localUserHandle, jsonSize);
    }); 
}

PF_API PFGameSaveFilesGetStatsJsonForDebug(
    _In_ PFLocalUserHandle localUserHandle,
    _In_ size_t jsonSize,
    _Out_writes_(jsonSize) char* jsonBuffer,
    _Out_opt_ size_t* jsonSizeUsed)
{
    return GSApiImpl("PFGameSaveFilesGetStatsJsonForDebug", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(jsonBuffer);
        return state.ApiProvider().GetStatsJsonForDebug(localUserHandle, jsonSize, jsonBuffer, jsonSizeUsed);
    }); 
}

PF_API PFGameSaveFilesGetSaveDescriptionSizeForDebug(_In_ PFLocalUserHandle localUserHandle, _Out_ size_t* descriptionSize) noexcept
{
    return GSApiImpl("PFGameSaveFilesGetSaveDescriptionSizeForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().GetSaveDescriptionSizeForDebug(localUserHandle, descriptionSize);
    }); 
}

PF_API PFGameSaveFilesGetSaveDescriptionForDebug(
    _In_ PFLocalUserHandle localUserHandle,
    _In_ size_t descriptionSize,
    _Out_writes_(descriptionSize) char* descriptionBuffer,
    _Out_opt_ size_t* descriptionSizeUsed) noexcept
{
    return GSApiImpl("PFGameSaveFilesGetSaveDescriptionForDebug", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(descriptionBuffer);
        return state.ApiProvider().GetSaveDescriptionForDebug(localUserHandle, descriptionSize, descriptionBuffer, descriptionSizeUsed);
    }); 
}

PF_API PFGameSaveFilesSetForceOutOfStorageErrorForDebug(_In_ bool forceError)
{
    return GSApiImpl("PFGameSaveFilesSetForceOutOfStorageErrorForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetForceOutOfStorageErrorForDebug(forceError);
    }); 
}

PF_API PFGameSaveFilesSetForceSyncFailedErrorForDebug(_In_ bool forceError)
{
    return GSApiImpl("PFGameSaveFilesSetForceSyncFailedErrorForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetForceSyncFailedErrorForDebug(forceError);
    }); 
}

PF_API PFGameSaveFilesSetForceNullPendingManifestForDebug(_In_ bool force)
{
    return GSApiImpl("PFGameSaveFilesSetForceNullPendingManifestForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetForceNullPendingManifestForDebug(force);
    });
}

PF_API PFGameSaveFilesSetWriteManifestsToDiskForDebug(_In_ bool writeManifests)
{
    return GSApiImpl("PFGameSaveFilesSetWriteManifestsToDiskForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetWriteManifestsToDiskForDebug(writeManifests);
    });
}

PF_API PFGameSaveFilesPauseUploadForDebug()
{
    return GSApiImpl("PFGameSaveFilesPauseUploadForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().PauseUploadForDebug();
    });
}

PF_API PFGameSaveFilesSetMockForceOfflineForDebug(_In_ GameSaveServiceMockForcedOffline mode)
{
    return GSApiImpl("PFGameSaveFilesSetMockForceOfflineForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().SetMockForceOfflineForDebug(mode);
    });
}

PF_API PFGameSaveFilesResumeUploadForDebug()
{
    return GSApiImpl("PFGameSaveFilesResumeUploadForDebug", [&](GameSaveGlobalState& state) {
        return state.ApiProvider().ResumeUploadForDebug();
    });
}

PF_API PFGameSaveFilesSetTitleConfigOverrideForDebug(_In_opt_z_ const char* titleConfigJson) noexcept
{
#if defined(_DEBUG)
    return GSApiImpl("PFGameSaveFilesSetTitleConfigOverrideForDebug", [&](GameSaveGlobalState& state) {
        int64_t perPlayerQuotaBytes = 0;
        if (titleConfigJson != nullptr && titleConfigJson[0] != '\0')
        {
            JsonValue json;
            try
            {
                json = JsonValue::parse(String{ titleConfigJson });
            }
            catch (...)
            {
                return E_INVALIDARG;
            }
            RETURN_HR_IF(E_INVALIDARG, !json.is_object());
            if (json.contains("PerPlayerQuotaBytes"))
            {
                const JsonValue& quota = json["PerPlayerQuotaBytes"];
                RETURN_HR_IF(E_INVALIDARG, !quota.is_number_integer() || quota.get<int64_t>() <= 0);
                perPlayerQuotaBytes = quota.get<int64_t>();
            }
        }
        TRACE_WARNING("PFGameSaveFilesSetTitleConfigOverrideForDebug: PerPlayerQuotaBytes override %lld", static_cast<long long>(perPlayerQuotaBytes));
        state.SetDebugPerPlayerQuotaOverride(perPlayerQuotaBytes);
        return S_OK;
    });
#else
    UNREFERENCED_PARAMETER(titleConfigJson);
    return E_NOTIMPL;
#endif
}

PF_API PFGameSaveFilesSetSimulatedSeparateMetadataStorageForDebug(_In_ bool enable) noexcept
{
#if defined(_DEBUG)
    return GSApiImpl("PFGameSaveFilesSetSimulatedSeparateMetadataStorageForDebug", [&](GameSaveGlobalState& state) {
        state.SetDebugSimulateSeparateMetadataStorage(enable);
        TRACE_WARNING("PFGameSaveFilesSetSimulatedSeparateMetadataStorageForDebug: %s", enable ? "on" : "off");
        return S_OK;
    });
#else
    UNREFERENCED_PARAMETER(enable);
    return E_NOTIMPL;
#endif
}

PF_API PFGameSaveFilesSetFaultInjectionForDebug(_In_z_ const char* point, _In_ PFGameSaveFaultAction action, _In_ HRESULT hr) noexcept
{
#if defined(_DEBUG)
    return GSApiImpl("PFGameSaveFilesSetFaultInjectionForDebug", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(point);
        RETURN_HR_IF(E_INVALIDARG, point[0] == '\0');
        RETURN_HR_IF(E_INVALIDARG, action != PFGameSaveFaultAction::None && action != PFGameSaveFaultAction::Fail &&
            action != PFGameSaveFaultAction::Abandon && action != PFGameSaveFaultAction::Pause &&
            action != PFGameSaveFaultAction::Count && action != PFGameSaveFaultAction::FailAlways &&
            action != PFGameSaveFaultAction::PauseOnce);
        RETURN_HR_IF(E_INVALIDARG, (action == PFGameSaveFaultAction::Fail || action == PFGameSaveFaultAction::FailAlways) && SUCCEEDED(hr));
        state.SetDebugFault(String{ point }, action, hr);
        TRACE_WARNING("PFGameSaveFilesSetFaultInjectionForDebug: point '%s' action %u hr 0x%08X", point, static_cast<uint32_t>(action), static_cast<uint32_t>(hr));
        WakeHeldServiceCallsForDebug(); // re-arming or clearing a point releases a call it held
        WakeParkedTasksForDebug();
        return S_OK;
    });
#else
    UNREFERENCED_PARAMETER(point);
    UNREFERENCED_PARAMETER(action);
    UNREFERENCED_PARAMETER(hr);
    return E_NOTIMPL;
#endif
}

PF_API PFGameSaveFilesResumeFaultPointForDebug(_In_z_ const char* point) noexcept
{
#if defined(_DEBUG)
    return GSApiImpl("PFGameSaveFilesResumeFaultPointForDebug", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(point);
        state.ResumeDebugFault(String{ point });
        TRACE_WARNING("PFGameSaveFilesResumeFaultPointForDebug: point '%s'", point);
        WakeHeldServiceCallsForDebug();
        WakeParkedTasksForDebug();
        return S_OK;
    });
#else
    UNREFERENCED_PARAMETER(point);
    return E_NOTIMPL;
#endif
}

PF_API PFGameSaveFilesGetFaultPointHitCountForDebug(_In_z_ const char* point, _Out_ uint32_t* hitCount) noexcept
{
#if defined(_DEBUG)
    return GSApiImpl("PFGameSaveFilesGetFaultPointHitCountForDebug", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(point);
        RETURN_HR_INVALIDARG_IF_NULL(hitCount);
        *hitCount = state.GetDebugFaultHitCount(String{ point });
        return S_OK;
    });
#else
    UNREFERENCED_PARAMETER(point);
    UNREFERENCED_PARAMETER(hitCount);
    return E_NOTIMPL;
#endif
}

PF_API PFGameSaveFilesSetDownloadUrlExpiryForDebug(_In_ PFGameSaveUrlExpiryMode mode, _In_ uint32_t seconds) noexcept
{
#if defined(_DEBUG)
    return GSApiImpl("PFGameSaveFilesSetDownloadUrlExpiryForDebug", [&](GameSaveGlobalState& state) {
        RETURN_HR_IF(E_INVALIDARG, static_cast<uint32_t>(mode) > static_cast<uint32_t>(PFGameSaveUrlExpiryMode::ExpireIssued));
        state.SetDebugDownloadUrlExpiry(mode, seconds);
        TRACE_WARNING("PFGameSaveFilesSetDownloadUrlExpiryForDebug: mode %u seconds %u", static_cast<uint32_t>(mode), seconds);
        return S_OK;
    });
#else
    UNREFERENCED_PARAMETER(mode);
    UNREFERENCED_PARAMETER(seconds);
    return E_NOTIMPL;
#endif
}
PF_API PFGameSaveFilesResetCloudAsync(_In_ PFLocalUserHandle localUserHandle, _In_ XAsyncBlock* async) noexcept
{
    return GSApiImpl("PFGameSaveFilesResetCloudAsync", [&](GameSaveGlobalState& state) {
        RETURN_HR_INVALIDARG_IF_NULL(localUserHandle);
        RETURN_HR_INVALIDARG_IF_NULL(async);
        return state.ApiProvider().ResetCloudAsync(localUserHandle, async);
    });
}

PF_API PFGameSaveFilesResetCloudResult(
    _Inout_ XAsyncBlock* async
) noexcept
{
    return GSResultApiImpl("PFGameSaveFilesResetCloudResult", async, [&](GameSaveGlobalState& state) {
        return state.ApiProvider().ResetCloudResult(async);
    });
}

PF_API PFGameSaveFilesSetForceInprocForDebug(_In_ bool forceInproc)
{
    TRACE_INFORMATION("PFGameSaveFilesSetForceInprocForDebug: forceInproc=%s", forceInproc ? "true" : "false");
    GameSaveGlobalState::SetPreInitForceInproc(forceInproc);
    return S_OK;
}

PF_API PFGameSaveFilesSetSimulatedDiskFullForDebug(_In_ bool enable, _In_ uint64_t bytesBeforeFull)
{
#if PF_FILEPAL_HAS_DISK_SPACE_SIMULATION
    FilePAL::SetSimulatedDiskFullForDebug(enable, bytesBeforeFull);
    return S_OK;
#else
    UNREFERENCED_PARAMETER(enable);
    UNREFERENCED_PARAMETER(bytesBeforeFull);
    TRACE_WARNING("PFGameSaveFilesSetSimulatedDiskFullForDebug: disk-space simulation is not supported by the file PAL");
    return E_NOTIMPL;
#endif
}

PF_API PFGameSaveFilesSetSimulatedDiskFreeSpaceForDebug(_In_ bool enable, _In_ uint64_t freeBytes)
{
#if PF_FILEPAL_HAS_DISK_SPACE_SIMULATION
    FilePAL::SetSimulatedDiskFreeSpaceForDebug(enable, freeBytes);
    return S_OK;
#else
    UNREFERENCED_PARAMETER(enable);
    UNREFERENCED_PARAMETER(freeBytes);
    TRACE_WARNING("PFGameSaveFilesSetSimulatedDiskFreeSpaceForDebug: disk-space simulation is not supported by the file PAL");
    return E_NOTIMPL;
#endif
}
