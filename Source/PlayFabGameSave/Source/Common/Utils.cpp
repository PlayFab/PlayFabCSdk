#include "stdafx.h"
#include "ApiHelpers.h"
#include "InfoManifest.h"
#include "GameSaveGlobalState.h"
#include "Platform/PFGameSaveFilesAPIProvider.h"
#include <random>
#include <thread>

namespace PlayFab
{
namespace GameSave
{

namespace
{

// The GUID generator (device IDs, file IDs, folder IDs, zip and staging names). It used to be a
// process-static LCG seeded with time(nullptr) and no lock: two devices that started in the same
// second produced the same device ID and the same zip names, and concurrent callers raced on the
// state (bug-guid-time-seeded-collisions.md). It is now a 64-bit Mersenne Twister seeded once per
// process from the OS entropy source (std::random_device) mixed with the clocks, the thread and an
// address, and every draw holds a lock.
struct GuidGenerator
{
    Mutex mutex;
    std::mt19937_64 engine;
    bool seeded{ false };
};

GuidGenerator& GetGuidGenerator()
{
    static GuidGenerator generator;
    return generator;
}

void SeedGuidGenerator(GuidGenerator& generator)
{
    uint32_t entropy[8]{};
    size_t entropyCount = 0;
    try
    {
        std::random_device device;
        for (; entropyCount < 4; entropyCount++)
        {
            entropy[entropyCount] = device();
        }
    }
    catch (...)
    {
        // No entropy source on this platform: the clocks, thread and address below still differ
        // between two processes started in the same second.
    }
    const uint64_t wallClock = static_cast<uint64_t>(std::chrono::system_clock::now().time_since_epoch().count());
    const uint64_t steadyClock = static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    const uint64_t threadHash = static_cast<uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id()));
    const uint64_t address = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&generator)) ^ static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&entropyCount));
    for (uint64_t value : { wallClock, steadyClock ^ threadHash, address })
    {
        if (entropyCount + 1 < sizeof(entropy) / sizeof(entropy[0]))
        {
            entropy[entropyCount++] = static_cast<uint32_t>(value);
            entropy[entropyCount++] = static_cast<uint32_t>(value >> 32);
        }
    }
    std::seed_seq seed(entropy, entropy + entropyCount);
    generator.engine.seed(seed);
    generator.seeded = true;
}

} // anonymous namespace

// Function to generate a GUID and return it as a string: 8-4-4-4-12 uppercase hex digits, no braces.
String CreateGUID()
{
    uint64_t bits[2]{};
    {
        GuidGenerator& generator = GetGuidGenerator();
        std::lock_guard<std::mutex> lock(generator.mutex);
        if (!generator.seeded)
        {
            SeedGuidGenerator(generator);
        }
        bits[0] = generator.engine();
        bits[1] = generator.engine();
    }

    static const char kHexDigits[] = "0123456789ABCDEF";
    char guid[37]{};
    size_t pos = 0;
    for (int i = 0; i < 32; ++i)
    {
        // Insert dashes at the appropriate positions
        if (i == 8 || i == 12 || i == 16 || i == 20)
        {
            guid[pos++] = '-';
        }
        const uint64_t word = bits[i / 16];
        guid[pos++] = kHexDigits[(word >> ((15 - (i % 16)) * 4)) & 0xF];
    }

    return String(guid, pos);
}

void ResetGuidGeneratorForTest()
{
    GuidGenerator& generator = GetGuidGenerator();
    std::lock_guard<std::mutex> lock(generator.mutex);
    generator.seeded = false;
}

String RemoveRootPath(String folder, const String& rootFolder)
{
    size_t index = folder.find(rootFolder, 0);
    if (index != std::string::npos)
    {
        folder.replace(index, rootFolder.length(), "");
    }

    return folder;
}

HRESULT JoinPathHelper(_In_ const String& pathA, _In_ const String& pathB, _Out_ String& pathResult)
{
    Result<String> result = FilePAL::JoinPath(pathA, pathB);
    if (FAILED(result.hr))
    {
        pathResult = String();
        return result.hr;
    }
    pathResult = result.ExtractPayload();
    return S_OK;
}

HRESULT ReadEntireFile(_In_ const String& filePath, _Out_ Vector<char>& fileBuffer)
{
    Result<uint64_t> fileSizeResult = FilePAL::GetFileSize(filePath);
    if (FAILED(fileSizeResult.hr))
    {
        fileBuffer.resize(0);
        return fileSizeResult.hr;
    }
    
    uint64_t fileSize = fileSizeResult.Payload();
    if (fileSize == 0)
    {
        fileBuffer.resize(0);
        return S_OK;
    }
    
    Result<FileHandle> fileResult = FilePAL::OpenFile(filePath, FileOpenMode::Read);
    if (FAILED(fileResult.hr))
    {
        TRACE_ERROR("[GAME SAVE] ReadEntireFile: OpenFile FAILED hr=0x%08X path=%s", fileResult.hr, filePath.c_str());
        return fileResult.hr;
    }
    
    FileHandle file = fileResult.ExtractPayload();
    
    // Guard against files too large for memory (e.g., >256 MB which exceeds game save quota)
    constexpr uint64_t maxAllowedFileSize = 256ULL * 1024 * 1024;
    if (fileSize > maxAllowedFileSize)
    {
        TRACE_ERROR("[GAME SAVE] ReadEntireFile: File too large (%llu bytes), max=%llu, path=%s", fileSize, maxAllowedFileSize, filePath.c_str());
        FilePAL::CloseFile(file);
        return E_OUTOFMEMORY;
    }

    try
    {
        fileBuffer.resize(static_cast<size_t>(fileSize));
    }
    catch (const std::bad_alloc&)
    {
        TRACE_ERROR("[GAME SAVE] ReadEntireFile: Failed to allocate %llu bytes for file %s", fileSize, filePath.c_str());
        FilePAL::CloseFile(file);
        return E_OUTOFMEMORY;
    }

    uint64_t bytesWrittenTotal{ 0 };
    while (bytesWrittenTotal < fileSize)
    {
        uint64_t bytesWritten{ 0 };
        uint64_t bytesRemaining = fileSize - bytesWrittenTotal;
        HRESULT hr = FilePAL::ReadFileBytes(file, bytesRemaining, &fileBuffer[bytesWrittenTotal], &bytesWritten);
        if (FAILED(hr))
        {
            TRACE_ERROR("[GAME SAVE] ReadEntireFile: ReadFileBytes FAILED hr=0x%08X after reading %llu bytes", hr, bytesWrittenTotal);
            FilePAL::CloseFile(file);
            return hr;
        }
        
        if (bytesWritten == 0)
        {
            TRACE_ERROR("[GAME SAVE] ReadEntireFile: ReadFileBytes returned 0 bytes unexpectedly. bytesWrittenTotal=%llu fileSize=%llu", 
                bytesWrittenTotal, fileSize);
            FilePAL::CloseFile(file);
            return E_FAIL; // Return an error code indicating a partial read failure
        }
        
        bytesWrittenTotal += bytesWritten;
    }
    FilePAL::CloseFile(file);

    return S_OK;
}

HRESULT WriteEntireFile(_In_ const String& filePath, _In_ const Vector<char>& fileBuffer)
{
    Result<FileHandle> fileResult = FilePAL::OpenFile(filePath, FileOpenMode::Write);
    if (FAILED(fileResult.hr))
    {
        TRACE_ERROR("[GAME SAVE] WriteEntireFile: OpenFile FAILED hr=0x%08X path=%s", fileResult.hr, filePath.c_str());
        return fileResult.hr;
    }

    FileHandle file = fileResult.ExtractPayload();
    uint64_t fileSize = fileBuffer.size();
    
    HRESULT hr = FilePAL::WriteFileBytes(file, fileBuffer.data(), fileSize);
    if (FAILED(hr))
    {
        TRACE_ERROR("[GAME SAVE] WriteEntireFile: WriteFileBytes FAILED hr=0x%08X path=%s", hr, filePath.c_str());
    }
    FilePAL::CloseFile(file);

    return hr;
}

// Determine cloudsync folder path - use temp storage on platforms that support it
HRESULT GetCloudSyncFolder(_In_ const String& saveFolder, _Out_ String& cloudSyncFolder)
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        String tempPath = globalState->ApiProvider().GetTempCloudSyncPath();
        if (!tempPath.empty())
        {
            cloudSyncFolder = tempPath;
            return S_OK;
        }
    }
    return JoinPathHelper(saveFolder, "cloudsync", cloudSyncFolder);
}

void CleanupTempCloudSyncFiles()
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        globalState->ApiProvider().CleanupTempCloudSyncFiles();
    }
}

HRESULT CreateUploadStagingFolder(_In_ const String& saveFolder, _Out_ String& stagingFolder)
{
    stagingFolder.clear();

    String cloudSyncFolder;
    RETURN_IF_FAILED(GetCloudSyncFolder(saveFolder, cloudSyncFolder));
    RETURN_IF_FAILED(FilePAL::CreatePath(cloudSyncFolder));

    // A fresh directory per attempt. Staging used to be a single flat folder that every upload
    // attempt cleared on entry, so a retry (or an upload admitted after a previous provider was
    // abandoned mid-transfer) deleted the zips an still-live transfer was about to open, which
    // surfaced to the title as a bogus argument error from the upload API.
    String folderName = FormatString("%s%s", kUploadStagingFolderPrefix, CreateGUID().c_str());
    RETURN_IF_FAILED(JoinPathHelper(cloudSyncFolder, folderName, stagingFolder));
    RETURN_IF_FAILED(FilePAL::CreatePath(stagingFolder));

    TRACE_INFORMATION("[GAME SAVE] CreateUploadStagingFolder: %s", stagingFolder.c_str());
    return S_OK;
}

void DeleteUploadStagingFolder(_In_ const String& stagingFolder)
{
    if (stagingFolder.empty())
    {
        return;
    }

    TRACE_INFORMATION("[GAME SAVE] DeleteUploadStagingFolder: %s", stagingFolder.c_str());
    HRESULT hr = FilePAL::DeletePath(stagingFolder);
    if (FAILED(hr))
    {
        // Non-fatal. Anything left behind is reclaimed by SweepUploadStagingFolders on the next
        // AddUser, and a staging folder never contains data that is not also either uploaded or
        // reproducible from the local save.
        TRACE_WARNING("[GAME SAVE] DeleteUploadStagingFolder: failed to delete %s, HR:0x%0.8x", stagingFolder.c_str(), hr);
    }
}

void SweepUploadStagingFolders(_In_ const String& saveFolder)
{
    // Reclaims staging folders orphaned by a crash, a suspend, or an upload whose provider was
    // torn down mid-transfer. Only safe to call when no upload can be in flight for this user --
    // AddUser is such a point, because TryReserveDownload rejects while a user is added.
    String cloudSyncFolder;
    if (FAILED(GetCloudSyncFolder(saveFolder, cloudSyncFolder)))
    {
        return;
    }

    if (!FilePAL::DoesDirectoryExist(cloudSyncFolder))
    {
        return;
    }

    Result<Vector<String>> foldersResult = FilePAL::EnumDirectories(cloudSyncFolder);
    if (FAILED(foldersResult.hr))
    {
        return;
    }

    const size_t prefixLength = strlen(kUploadStagingFolderPrefix);
    for (const String& folderName : foldersResult.Payload())
    {
        if (folderName.size() <= prefixLength ||
            folderName.compare(0, prefixLength, kUploadStagingFolderPrefix) != 0)
        {
            continue;
        }

        String fullPath;
        if (FAILED(JoinPathHelper(cloudSyncFolder, folderName, fullPath)))
        {
            continue;
        }

        TRACE_INFORMATION("[GAME SAVE] SweepUploadStagingFolders: removing orphaned %s", fullPath.c_str());
        DeleteUploadStagingFolder(fullPath);
    }
}

// Classifies a failure that came out of local file access during a sync and, when it is one,
// re-reports it as E_PF_GAMESAVE_LOCAL_FILE_UNAVAILABLE.
//
// The save folder is enumerated once at the start of an upload, but compression and transfer read
// those files later -- potentially much later if the title is suspended in between. A file can
// legitimately disappear or become momentarily unopenable in that window (the title rewriting a
// save or its thumbnail, anti-virus, a platform cloud-sync agent). That is a transient, retryable
// condition, but it used to surface to the title as whatever raw code the file layer produced,
// which said nothing actionable. Anything that is not a local-file condition is passed through
// untouched so genuine service and network errors keep their own codes.
//
// CALLER CONTRACT: only pass HRESULTs that originated in the local file layer (FilePAL, libarchive
// writing through it, or a step whose only failure mode is local I/O). This function cannot verify
// provenance, and one of the codes below aliases a common general-purpose HRESULT:
//
//     __HRESULT_FROM_WIN32(5) == E_ACCESSDENIED == 0x80070005
//
// so an E_ACCESSDENIED arriving from a platform layer (GRTS/XUser/GDK all return it freely) would
// be reported to the title as "transient local file problem, nothing was committed, retry" when it
// may be none of those things. No such path exists today - there is no E_ACCESSDENIED literal in
// Source, and HTTP 403 maps to HTTP_E_STATUS_FORBIDDEN rather than E_ACCESSDENIED - but the
// aliasing is invisible at the call site, so keep the call sites narrow rather than mapping
// whatever a broad continuation happens to hand back.
HRESULT MapLocalFileFailure(HRESULT hr)
{
    if (SUCCEEDED(hr))
    {
        return hr;
    }

    switch (hr)
    {
    // Win32 codes spelled out numerically to match FilePAL's mapping and to stay valid on
    // platforms whose PAL does not define the ERROR_* constants.
    case __HRESULT_FROM_WIN32(2):   // ERROR_FILE_NOT_FOUND
    case __HRESULT_FROM_WIN32(3):   // ERROR_PATH_NOT_FOUND
    case __HRESULT_FROM_WIN32(4):   // ERROR_TOO_MANY_OPEN_FILES
    case __HRESULT_FROM_WIN32(5):   // ERROR_ACCESS_DENIED - NB: identical to E_ACCESSDENIED, see above
    case __HRESULT_FROM_WIN32(32):  // ERROR_SHARING_VIOLATION
    case __HRESULT_FROM_WIN32(33):  // ERROR_LOCK_VIOLATION
        TRACE_WARNING("[GAME SAVE] Local save file unavailable during sync (HR:0x%0.8x), reporting E_PF_GAMESAVE_LOCAL_FILE_UNAVAILABLE", hr);
        return E_PF_GAMESAVE_LOCAL_FILE_UNAVAILABLE;
    default:
        return hr;
    }
}

HRESULT EnsureGameStorageMarker(_In_ const String& saveFolder)
{
    // On platforms with separate metadata storage, write a sentinel marker into
    // game storage so we can detect if the game container is deleted externally.
    SharedPtr<GameSaveGlobalState> globalState;
    if (FAILED(GameSaveGlobalState::Get(globalState)))
    {
        TRACE_ERROR("[GAME SAVE] EnsureGameStorageMarker: Failed to get global state");
        return E_FAIL;
    }
        
    if(!globalState->ApiProvider().HasSeparateMetadataStorage())
    {
        return S_OK; // Not applicable on this platform
    }

    String markerFolder, markerPath;
    if (FAILED(JoinPathHelper(saveFolder, PFGS_GAME_STORAGE_MARKER_FOLDER, markerFolder)) ||
        FAILED(JoinPathHelper(markerFolder, PFGS_GAME_STORAGE_MARKER_FILENAME, markerPath)))
    {
        TRACE_ERROR("[GAME SAVE] EnsureGameStorageMarker: Failed to construct marker file path");
        return E_FAIL;
    }

    RETURN_IF_FAILED(FilePAL::CreatePath(markerFolder));
    if (!FilePAL::DoesFileExist(markerPath))
    {
        Vector<char> markerData = { '1' };
        HRESULT markerHr = WriteEntireFile(markerPath, markerData);
        if (FAILED(markerHr))
        {
            TRACE_ERROR("[GAME SAVE] EnsureGameStorageMarker: Failed to write marker file hr=0x%08X", markerHr);
            return markerHr;
        }
        TRACE_INFORMATION("[GAME SAVE] EnsureGameStorageMarker: Created marker file at %s", markerPath.c_str());
    }

    return S_OK;
}

bool StopAtStageFaultPointForDebug(_In_z_ const char* point, _In_ ISchedulableTask& task, _In_ HRESULT pauseResult, _Out_ HRESULT& result, _Out_opt_ bool* abandoned)
{
    result = S_OK;
    if (abandoned != nullptr)
    {
        *abandoned = false;
    }

    HRESULT faultHr = S_OK;
    switch (CheckFaultPointForDebug(point, faultHr))
    {
        case PFGameSaveFaultAction::Fail:
            TRACE_WARNING("[GAME SAVE] fault point '%s': Fail hr=0x%08X (debug)", point, static_cast<uint32_t>(faultHr));
            result = FAILED(faultHr) ? faultHr : E_FAIL;
            return true;
        case PFGameSaveFaultAction::Abandon:
            TRACE_WARNING("[GAME SAVE] fault point '%s': Abandon (debug)", point);
            if (abandoned != nullptr)
            {
                *abandoned = true;
            }
            result = E_ABORT;
            return true;
        case PFGameSaveFaultAction::Pause:
            ParkAtFaultPointForDebug(point, task);
            result = pauseResult;
            return true;
        default:
            return false;
    }
}

namespace
{
std::mutex& ParkedTasksMutex()
{
    static std::mutex mutex;
    return mutex;
}

// Every task parked at a paused fault point, linked through the tasks themselves: a static container
// would be freed at process exit through this DLL's operator delete, after the memory hooks it routes
// to are gone.
ISchedulableTask* s_parkedTasks{ nullptr }; // guarded by ParkedTasksMutex

// Caller holds ParkedTasksMutex. Returns whether `task` was parked.
bool UnlinkParkedTask(ISchedulableTask& task) noexcept
{
    if (task.parkedAtFaultPointForDebug == nullptr)
    {
        return false;
    }
    (task.prevParkedForDebug != nullptr ? task.prevParkedForDebug->nextParkedForDebug : s_parkedTasks) = task.nextParkedForDebug;
    if (task.nextParkedForDebug != nullptr)
    {
        task.nextParkedForDebug->prevParkedForDebug = task.prevParkedForDebug;
    }
    task.parkedAtFaultPointForDebug = nullptr;
    task.prevParkedForDebug = nullptr;
    task.nextParkedForDebug = nullptr;
    return true;
}

bool TakeParkedTask(ISchedulableTask& task) noexcept
{
    std::lock_guard<std::mutex> lock(ParkedTasksMutex());
    return UnlinkParkedTask(task);
}

// For a task taken off the list by another thread than the one that parked it.
void RescheduleWokenTask(ISchedulableTask& task) noexcept
{
#if defined(_DEBUG)
    ScopedUiWakeForDebug wake; // see ScopedUiWakeForDebug
#endif
    task.ScheduleNow();
}

// Wakes every parked task without allocating: the fallback when WakeParkedTasksForDebug can't collect
// them. A task whose point still holds it checks the point again in its next DoWork and parks again
// (which counts another hit).
void WakeAllParkedTasks() noexcept
{
    ISchedulableTask* woken{ nullptr };
    {
        std::lock_guard<std::mutex> lock(ParkedTasksMutex());
        woken = s_parkedTasks;
        s_parkedTasks = nullptr;
        for (ISchedulableTask* task = woken; task != nullptr; task = task->nextParkedForDebug)
        {
            task->parkedAtFaultPointForDebug = nullptr;
            task->prevParkedForDebug = nullptr;
        }
    }
    // Still chained through nextParkedForDebug: read it before rescheduling, since a rescheduled task can
    // park (and relink) again.
    while (woken != nullptr)
    {
        ISchedulableTask* task = woken;
        woken = task->nextParkedForDebug;
        task->nextParkedForDebug = nullptr;
        RescheduleWokenTask(*task);
    }
}
} // namespace

void ParkAtFaultPointForDebug(_In_z_ const char* point, _In_ ISchedulableTask& task) noexcept
{
    {
        std::lock_guard<std::mutex> lock(ParkedTasksMutex());
        assert(task.parkedAtFaultPointForDebug == nullptr);
        task.parkedAtFaultPointForDebug = point;
        task.prevParkedForDebug = nullptr;
        task.nextParkedForDebug = s_parkedTasks;
        if (s_parkedTasks != nullptr)
        {
            s_parkedTasks->prevParkedForDebug = &task;
        }
        s_parkedTasks = &task;
    }
    TRACE_WARNING("[GAME SAVE] fault point '%s': paused (debug)", point);

    // Checked after parking: a change to the point or a cancellation either finds the task parked (and
    // wakes it) or is seen here. Only the caller that takes the task off the list reschedules it.
    if ((task.IsCancellationRequested() || !IsFaultPointHoldingForDebug(point)) && TakeParkedTask(task))
    {
        task.ScheduleNow();
    }
}

void WakeParkedTasksForDebug() noexcept
{
    // The fault state is read outside the list's lock (it takes the global state's lock).
    struct Parked
    {
        ISchedulableTask* task;
        const char* point;
    };
    Vector<ISchedulableTask*> woken;
    bool wakeAll = false;
    try
    {
        Vector<Parked> parked;
        {
            std::lock_guard<std::mutex> lock(ParkedTasksMutex());
            for (ISchedulableTask* task = s_parkedTasks; task != nullptr; task = task->nextParkedForDebug)
            {
                parked.push_back({ task, task->parkedAtFaultPointForDebug });
            }
        }
        parked.erase(std::remove_if(parked.begin(), parked.end(), [](const Parked& p) { return IsFaultPointHoldingForDebug(p.point); }), parked.end());

        // Reserved up front: a task taken off the list below must reach `woken`, or nothing reschedules it.
        woken.reserve(parked.size());

        // Only tasks still parked at the same point are taken: one rescheduled meanwhile may be gone, so
        // it's found by walking the list, never by dereferencing it.
        std::lock_guard<std::mutex> lock(ParkedTasksMutex());
        for (const Parked& p : parked)
        {
            for (ISchedulableTask* task = s_parkedTasks; task != nullptr; task = task->nextParkedForDebug)
            {
                if (task == p.task && task->parkedAtFaultPointForDebug == p.point)
                {
                    UnlinkParkedTask(*task);
                    woken.push_back(task);
                    break;
                }
            }
        }
    }
    catch (...)
    {
        // Collecting can fail to allocate. Leaving the tasks parked would hang them, so wake them all.
        TRACE_WARNING("[GAME SAVE] WakeParkedTasksForDebug: couldn't collect the parked tasks (0x%08X); waking all of them", static_cast<uint32_t>(CurrentExceptionToHR()));
        wakeAll = true;
    }
    for (ISchedulableTask* task : woken)
    {
        RescheduleWokenTask(*task);
    }
    if (wakeAll)
    {
        WakeAllParkedTasks();
    }
}

void WakeParkedTaskForDebug(_In_ ISchedulableTask& task) noexcept
{
    if (TakeParkedTask(task))
    {
        RescheduleWokenTask(task);
    }
}

void ReleaseParkedTaskForDebug(_In_ ISchedulableTask& task) noexcept
{
    (void)TakeParkedTask(task);
}

bool GetForceOutOfStorageError()
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        return globalState->GetForceOutOfStorageError();
    }
    return false;
}

namespace
{
// Set (never cleared) by the first PFGameSaveFilesSetFaultInjectionForDebug in the process. A title
// never sets one, so its fault checks stop at this load.
std::atomic<bool> s_faultInjectionSet{ false };
}

void NoteFaultInjectionSetForDebug() noexcept
{
    s_faultInjectionSet.store(true, std::memory_order_release);
}

bool IsAnyFaultInjectionSetForDebug() noexcept
{
    return s_faultInjectionSet.load(std::memory_order_acquire);
}

PFGameSaveFaultAction CheckFaultPointForDebug(_In_z_ const char* point, _Out_ HRESULT& hr)
{
    hr = S_OK;
#if defined(_DEBUG)
    if (!IsAnyFaultInjectionSetForDebug())
    {
        return PFGameSaveFaultAction::None;
    }
    SharedPtr<GameSaveGlobalState> globalState;
    if (FAILED(GameSaveGlobalState::Get(globalState)))
    {
        return PFGameSaveFaultAction::None;
    }
    PFGameSaveFaultAction action = globalState->CheckDebugFault(String{ point }, hr);
    if (action != PFGameSaveFaultAction::None)
    {
        TRACE_WARNING("[GAME SAVE] Fault injection at '%s': action %u hr 0x%08X", point, static_cast<uint32_t>(action), static_cast<uint32_t>(hr));
    }
    return action;
#else
    // Release builds have no fault injection (PFGameSaveFilesSetFaultInjectionForDebug is E_NOTIMPL).
    UNREFERENCED_PARAMETER(point);
    return PFGameSaveFaultAction::None;
#endif
}

bool IsFaultPointHoldingForDebug(_In_z_ const char* point)
{
#if defined(_DEBUG)
    if (!IsAnyFaultInjectionSetForDebug())
    {
        return false;
    }
    SharedPtr<GameSaveGlobalState> globalState;
    if (FAILED(GameSaveGlobalState::Get(globalState)))
    {
        return false;
    }
    return globalState->IsDebugFaultHolding(String{ point });
#else
    UNREFERENCED_PARAMETER(point);
    return false;
#endif
}

int64_t GetDebugPerPlayerQuotaOverride()
{
#if defined(_DEBUG)
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        return globalState->GetDebugPerPlayerQuotaOverride();
    }
#endif
    return 0;
}

int64_t GetDebugManifestOffset()
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        return globalState->GetDebugManifestOffset();
    }
    return 0;
}

bool GetForceSyncFailedError()
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        return globalState->GetForceSyncFailedError();
    }
    return false;
}

bool GetForceNullPendingManifest()
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        return globalState->GetForceNullPendingManifest();
    }
    return false;
}

void ClearForceNullPendingManifest()
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        globalState->SetForceNullPendingManifest(false);
    }
}

bool GetWriteManifestsToDisk()
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (SUCCEEDED(GameSaveGlobalState::Get(globalState)))
    {
        return globalState->GetWriteManifestsToDisk();
    }

    return false;
}

static String GetLocalDeviceIDFromState(GameSaveGlobalState& globalState, const String& saveFolder)
{
    String deviceIdOverride = globalState.GetDebugDeviceIdOverride();
    if (!deviceIdOverride.empty())
    {
        return deviceIdOverride;
    }

    // Check if there's a mem cache of the device ID yet
    String deviceId = globalState.GetLocalDeviceID();
    if (!deviceId.empty())
    {
        return deviceId;
    }

    // If no mem cache, try to read info.json from disk
    String folderPath, filePath;
    if (SUCCEEDED(JoinPathHelper(saveFolder, "cloudsync", folderPath)) &&
        SUCCEEDED(JoinPathHelper(folderPath, "info.json", filePath)))
    {
        InfoManifestData data;
        if (SUCCEEDED(InfoManifestData::ReadInfoManifest(filePath, data)))
        {
            // Store in mem cache to avoid needing to read the file again
            globalState.SetLocalDeviceID(data.deviceId);
            return data.deviceId;
        }

        // Reading info.json failed - try to create directory and write
        if (SUCCEEDED(FilePAL::CreatePath(folderPath)))
        {
            data.deviceId = CreateGUID();
            HRESULT writeHr = InfoManifestData::WriteInfoManifest(filePath, data);
            if (FAILED(writeHr))
            {
                TRACE_WARNING("[GAME SAVE] GetLocalDeviceID: WriteInfoManifest failed hr=0x%08X", writeHr);
            }

            globalState.SetLocalDeviceID(data.deviceId);
            return data.deviceId;
        }
    }

    // If we couldn't read or write info.json (e.g., game storage not yet prepared
    // for writes on this platform), generate a device ID and cache it in memory.
    // It will be persisted to info.json when storage becomes writable.
    String fallbackId = CreateGUID();
    TRACE_WARNING("[GAME SAVE] GetLocalDeviceID: Unable to read/write info.json, caching device ID in memory");
    globalState.SetLocalDeviceID(fallbackId);
    return fallbackId;
}

HRESULT TryGetLocalDeviceID(const String& saveFolder, String& deviceId)
{
    SharedPtr<GameSaveGlobalState> globalState;
    HRESULT hr = GameSaveGlobalState::Get(globalState);
    if (FAILED(hr))
    {
        return hr;
    }

    deviceId = GetLocalDeviceIDFromState(*globalState, saveFolder);
    return S_OK;
}

String GetLocalDeviceID(const String& saveFolder)
{
    String deviceId;
    if (SUCCEEDED(TryGetLocalDeviceID(saveFolder, deviceId)))
    {
        return deviceId;
    }

    assert(false);
    return CreateGUID();
}

void EnsureDeviceIdPersisted(const String& saveFolder)
{
    SharedPtr<GameSaveGlobalState> globalState;
    if (FAILED(GameSaveGlobalState::Get(globalState)))
    {
        return;
    }

    String deviceId = globalState->GetLocalDeviceID();
    if (deviceId.empty())
    {
        return;
    }

    String folderPath, filePath;

    if (SUCCEEDED(JoinPathHelper(saveFolder, "cloudsync", folderPath)) &&
        SUCCEEDED(FilePAL::CreatePath(folderPath)) &&
        SUCCEEDED(JoinPathHelper(folderPath, "info.json", filePath)))
    {
        InfoManifestData data;
        if (FAILED(InfoManifestData::ReadInfoManifest(filePath, data)))
        {
            // info.json doesn't exist yet - persist the cached device ID
            data.deviceId = deviceId;
            HRESULT writeHr = InfoManifestData::WriteInfoManifest(filePath, data);
            if (FAILED(writeHr))
            {
                TRACE_WARNING("[GAME SAVE] EnsureDeviceIdPersisted: WriteInfoManifest failed hr=0x%08X", writeHr);
            }
        }
    }
}

PlayFab::GameSaveWrapper::ManifestStatus ConvertToManifestStatusEnum(String str)
{
    if (str == "Initialized") return PlayFab::GameSaveWrapper::ManifestStatus::Initialized;
    else if (str == "Uploading") return PlayFab::GameSaveWrapper::ManifestStatus::Uploading;
    else if (str == "Finalized") return PlayFab::GameSaveWrapper::ManifestStatus::Finalized;
    else if (str == "Quarantined") return PlayFab::GameSaveWrapper::ManifestStatus::Quarantined;
    else return PlayFab::GameSaveWrapper::ManifestStatus::PendingDeletion; // return if "PendingDeletion" or unknown
}

String ConvertToManifestStatusString(PlayFab::GameSaveWrapper::ManifestStatus n)
{
    switch (n)
    {
        case PlayFab::GameSaveWrapper::ManifestStatus::Initialized: return "Initialized";
        case PlayFab::GameSaveWrapper::ManifestStatus::Uploading: return "Uploading";
        case PlayFab::GameSaveWrapper::ManifestStatus::Finalized: return "Finalized";
        case PlayFab::GameSaveWrapper::ManifestStatus::Quarantined: return "Quarantined";
        default:
            [[fallthrough]];
        case PlayFab::GameSaveWrapper::ManifestStatus::PendingDeletion: return "PendingDeletion";
    }
}

int64_t StringToInt64(String str)
{
    try 
    {
        if (str.length() == 0)
        {
            return 0;
        }
        int64_t num = std::stoll(str.c_str());
        return num;
    } 
    catch (...) 
    {
        return 0;
    }
}

uint64_t StringToUint64(String str)
{
    try 
    {
        if (str.length() == 0)
        {
            return 0;
        }
        uint64_t num = std::stoull(str.c_str());
        return num;
    } 
    catch (...) 
    {
        return 0;
    }
}

PlayFab::String Uint64ToString(uint64_t n)
{
    return FormatString("%llu", n);
}

ScopeTracer::ScopeTracer(const String& traceMessage) :
    m_traceMessage(traceMessage)
{
    Stringstream threadIdStream;
    threadIdStream << std::this_thread::get_id();
    TRACE_INFORMATION("[GAME SAVE] [ThreadID %s] %s enter", threadIdStream.str().c_str(), m_traceMessage.c_str());
}

ScopeTracer::~ScopeTracer()
{
    Stringstream threadIdStream;
    threadIdStream << std::this_thread::get_id();
    TRACE_INFORMATION("[GAME SAVE] [ThreadID %s] %s exit", threadIdStream.str().c_str(), m_traceMessage.c_str());
}

#if defined(_DEBUG)
// Set while UICallbackManager wakes a parked task (ScopedUiWakeForDebug).
static thread_local bool t_uiWakeInProgress = false;

ScopedUiWakeForDebug::ScopedUiWakeForDebug() noexcept
{
    t_uiWakeInProgress = true;
}

ScopedUiWakeForDebug::~ScopedUiWakeForDebug() noexcept
{
    t_uiWakeInProgress = false;
}

void SingleThreadProviderValidation::Set()
{
    Stringstream threadIdStream;
    threadIdStream << std::this_thread::get_id();
    m_activeThreadId = threadIdStream.str();
    m_pendingScheduleThreadId = "";
}

void SingleThreadProviderValidation::Clear()
{
    m_activeThreadId = "";
}

void SingleThreadProviderValidation::AssertUponSchedule()
{
    if (t_uiWakeInProgress)
    {
        // A prompt's answer or cancellation waking the parked task from another thread, possibly while
        // the DoWork that raised the prompt is still returning: expected (see ScopedUiWakeForDebug).
        // Not recorded either: this thread doesn't own the provider's validation state.
        return;
    }
    Stringstream threadIdStream;
    threadIdStream << std::this_thread::get_id();
    assert(m_pendingScheduleThreadId == "");
    m_pendingScheduleThreadId = threadIdStream.str();
    assert(m_activeThreadId == m_pendingScheduleThreadId || m_activeThreadId == "");
}

SingleThreadProviderValidationScope::SingleThreadProviderValidationScope(SingleThreadProviderValidation& singleThreadProvider) :
    m_singleThreadProvider(singleThreadProvider)
{
    m_singleThreadProvider.Set();
}

SingleThreadProviderValidationScope::~SingleThreadProviderValidationScope()
{
    m_singleThreadProvider.Clear();
}
#endif

} // namespace GameSave
} // namespace PlayFab