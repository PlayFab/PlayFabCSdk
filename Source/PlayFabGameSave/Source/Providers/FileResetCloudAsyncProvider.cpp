// Copyright (C) Microsoft Corporation. All rights reserved.
#include "stdafx.h"
#include "FolderSyncManager.h"
#include "FileResetCloudAsyncProvider.h"

using namespace PlayFab;

namespace PlayFab
{
namespace GameSave
{

HRESULT FileResetCloudAsyncProvider::DoWork(RunContext runContext)
{
    std::lock_guard<std::recursive_mutex> lock(m_folderSyncMutex); // Prevent any of the Finally blocks from changing the state while the DoWork thread is active
#if defined(_DEBUG)
    SingleThreadProviderValidationScope threadScope(m_singleThreadProvider);
#endif

    // Debug fault injection: holds (Pause), fails or abandons a reset at its start.
    HRESULT hr = S_OK;
    HRESULT faultHr = S_OK;
    switch (CheckFaultPointForDebug("ResetCloud.Start", faultHr))
    {
        case PFGameSaveFaultAction::Pause:
            if (runContext.CancellationToken().IsCancelled())
            {
                hr = E_ABORT; // a held reset ends when cancelled (XAsyncCancel, uninitialize)
                break;
            }
            ParkAtFaultPointForDebug("ResetCloud.Start", *this);
            return E_PENDING;
        case PFGameSaveFaultAction::Fail:
            hr = faultHr;
            break;
        case PFGameSaveFaultAction::Abandon:
            hr = E_ABORT;
            break;
        default:
            hr = m_folderSync->DoWorkResetCloud(runContext, *this, m_folderSyncMutex);
            break;
    }

    if (hr != E_PENDING)
    {
        TRACE_TASK(FormatString("FileResetCloudAsyncProvider::DoWork HR:0x%0.8x", hr));

        // Terminal, success or failure: drop the admission reservation so a later ResetCloud is
        // allowed to run. Released here rather than only in the destructor so a title retrying
        // from its completion callback is not rejected; the destructor is the backstop for paths
        // that never reach a terminal HRESULT (notably cancellation). ReleaseReservationOnce
        // ensures only one of the two actually releases.
        ReleaseReservationOnce();

        if (SUCCEEDED(hr))
        {
            this->Complete(0);
        }
        else
        {
            this->Fail(hr);
        }
    }

    return hr;
}

} // namespace GameSave
} // namespace PlayFab