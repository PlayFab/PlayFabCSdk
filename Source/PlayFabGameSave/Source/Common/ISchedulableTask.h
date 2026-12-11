// Copyright (C) Microsoft Corporation. All rights reserved.
#pragma once

namespace PlayFab
{
namespace GameSave
{

struct ISchedulableTask
{
    virtual ~ISchedulableTask() = default;
    virtual void ScheduleNow() = 0;

    // True once the operation driving this task has been cancelled (XAsyncCancel). A cancelled task
    // must not be parked waiting for a UI response (UICallbackManager::BeginUIWait) or at a paused
    // debug fault point (ParkAtFaultPointForDebug).
    virtual bool IsCancellationRequested() const noexcept { return false; }

    // Debug: links in the list of tasks parked at a paused fault point (ParkAtFaultPointForDebug),
    // guarded by that list's mutex. A task that parks must call ReleaseParkedTaskForDebug when it's
    // destroyed, and WakeParkedTaskForDebug when it's cancelled.
    const char* parkedAtFaultPointForDebug{ nullptr };
    ISchedulableTask* prevParkedForDebug{ nullptr };
    ISchedulableTask* nextParkedForDebug{ nullptr };
};

void TRACE_TASK(const String& msg);

} // namespace GameSave
} // namespace PlayFab