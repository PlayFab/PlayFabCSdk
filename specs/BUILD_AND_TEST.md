# AI Build-Test-Fix Loop Guide

This guide explains how an AI agent can run a repeatable **build → test → read logs → fix → rebuild → retest** loop for the PlayFab C SDK.

The SDK has multiple testable components: **PlayFab Core** (auth, entity), **PlayFab Services** (catalog, inventory, etc.), **PlayFab Game Save**, and **XSAPI** (Xbox Live Services). All use the same test harness architecture.

## Architecture Overview

### Integration Tests (GameTestController Harness)

```
┌─────────────────────────────────────────────────────┐
│  GameTestController (.NET 8 WinForms + CLI)         │
│  - Hosts WebSocket server                            │
│  - Loads and orchestrates scenario YAML files        │
│  - Supports headless mode for CI and AI agents       │
│  - Emits JSON and JUnit results                      │
└────────────┬────────────────────────────────────────┘
             │ WebSocket
   ┌─────────▼──────────────────────────┐
   │  GameTestAppWindows (C++ GDK app)  │
   │  - Connects as "DeviceA"           │
   │  - Command registry dispatches     │
   │    SDK calls (PF* / Xbl* APIs)     │
   │  - Returns ActionResult JSON       │
   └────────────────────────────────────┘
```

### Unit Tests

| Component | Test Project | Framework |
|-----------|-------------|-----------|
| PlayFab Core | `Test/PlayFabCore.UnitTests/` | Native C++ |
| PlayFab Game Save | `Test/PlayFabGameSaveUnitTests/` | Native C++ |
| PlayFab Services | `Test/PlayFabServices.GeneratedTests/` | Generated |

## Prerequisites

- Visual Studio 2022 with C++ Desktop and GDK workloads
- Microsoft GDK installed (for integration tests and GDK builds)
- .NET 8 SDK (for GameTestController)
- MSBuild on `PATH`
- Xbox Live test account configured in sandbox (for XSAPI tests)
- PlayFab title configured with valid `testTitleData.json` (for PlayFab service tests)
- **Xbox devkit and PC must be in the `XDKS.1` sandbox** (for game save and two-device tests that use PlayFab CustomID auth). Use `xbconfig SandboxId=XDKS.1 /x:<ip>` for Xbox and `xbox-sandbox XDKS.1` for PC. Mismatched sandbox causes silent `E_FAIL` from `PFAuthenticationLoginWithCustomIDAsync` with no HTTP traffic.
- **Both devices need a signed-in Xbox user** for two-device scenarios. On Xbox, ensure a user is signed in on the console. On PC, sign into Xbox App or Game Bar under the `XDKS.1` sandbox. The test apps log a startup warning if no user is available.
- **PC Windows app must be registered with `wdapp`** for XUser APIs to work. The test runner does this automatically, but for manual runs: `"C:\Program Files (x86)\Microsoft GDK\bin\wdapp.exe" register <path-to-GameTestAppWindows-output>`. Without registration, `XUserAddAsync` fails with `0x89245106` even when a user is signed in.
- The test runner (`Run-GameSaveXboxTests.ps1`) performs automatic **pre-flight checks** for sandbox and user configuration before launching tests. If any check fails, the script stops with clear remediation steps.

### Controller listener permissions

A free TCP port does not guarantee that the controller can start its HTTP.sys WebSocket listener.
If `controller.log` reports `WebSocket server failed: Access is denied.`, run this once from an
elevated PowerShell window, using the account that runs the tests:

```powershell
netsh http add urlacl url=http://+:15080/ws/ user="$env:USERDOMAIN\$env:USERNAME"
```

Use the configured device port instead of `15080` when overriding it. Headless startup fails
immediately if the listener cannot start; `tests-run.py` reports the startup error rather than
an engine-missing skip. The per-test error and final failure summary both print the complete
remediation command without truncation. Running the controller elevated is an alternative to
registering the URL.

### Missing game save parent directories

If `PFGameSaveFilesAddUserWithUiAsync` fails with `0x80070003` and the device log reports
`PFXPALCallGetFolderWithUiAsync: Failed to create directory`, check the parent of the configured
`saveFolder`. Older GRTS provider builds create only the final directory. For example, an override
of `C:\gamesaves-test\DeviceA` fails when `C:\gamesaves-test` is missing. Create that parent before
rerunning when testing an older SDK. The repo-built provider creates the complete directory tree.
For generic `Scenario failed` results, `tests-run.py` prints the matching scenario's failed command
and HRESULT from `controller.log` when available.

### No connected engines after auto-launch

If the controller reports `Connected engines: []`, check whether `GameTestAppWindows.exe`
exits before connecting. Exit code `0xC0000139` means an imported DLL entry point is missing.
This can happen when a newly built harness runs against older staged GDK DLLs. The QoS
handlers resolve their optional exports at runtime so older `PlayFabServices.dll` builds
can still run unrelated scenarios; QoS commands report `E_NOTIMPL` when those exports are absent.
Use a clean rebuild after updating these handlers so the incremental linker drops obsolete imports,
preserving any intentionally staged SDK DLLs.
Use `python Utilities\Scripts\tests-run.py gamesave-inproc --info` to identify the staged SDK.

---

## Solutions

| Solution | Use For |
|----------|---------|
| `PlayFabGameSave.C.GDK.vs2022.sln` | **Test apps + full SDK** — use this for building and testing |
| `PlayFab.C.vs2022.sln` | SDK libraries only (no test apps) |

**Important:** Use `PlayFabGameSave.C.GDK.vs2022.sln` when building test apps. The other solution does not include them.

---

## Build

All commands run from the repo root (`C:\git\PlayFab.C`).

### Build Test Apps (All Components)

```powershell
# Build test apps (GameTestAppWindows + GameTestController)
Utilities\Scripts\tests-build.ps1          # Debug build
Utilities\Scripts\tests-build.ps1 -Clean   # Clean rebuild
```

`tests-build.ps1` first restores the `x64-windows` vcpkg dependencies (nlohmann JSON
and libarchive) using `Build\vcpkg\Restore-Vcpkg.ps1`. Both desktop and Xbox builds
consume these headers from `Build\vcpkg_installed\x64-windows\include`. A restore
failure stops the build before compiling; no separate manual restore is required.

### Build Game Save Components

```powershell
Utilities\Scripts\gamesave-build.ps1
Utilities\Scripts\gamesave-build.ps1 -Clean
```

### Game Save Native Unit Tests

Use VS 2022 MSBuild from a Developer PowerShell, with the normal GDK and dependency paths
configured. The default test executable keeps the DLL-backed tests and the independent
`EngineSeam` unit tests. The source-linked mode runs the upload cancellation regressions against
the real engine singleton in the executable, without the DLL or `EngineSeam` substitutes.
Its output and intermediate directories have a `.SourceLinked` suffix, so both builds coexist.

```powershell
msbuild Test\PlayFabGameSaveUnitTests\PlayFabGameSaveUnitTests.vcxproj /p:Configuration=Debug /p:Platform=x64
Pipelines\Scripts\runGameSaveUnitTests.ps1 -TestExe "$PWD\Out\x64\Debug\PlayFabGameSaveUnitTests\PlayFabGameSaveUnitTests.exe" -ResultsFile "$PWD\Out\GameSaveUnitTests.xml" -IncludeSlowTests

msbuild Test\PlayFabGameSaveUnitTests\PlayFabGameSaveUnitTests.vcxproj /p:Configuration=Debug /p:Platform=x64 /p:PFGameSaveSourceLinkedTests=true
Pipelines\Scripts\runGameSaveUnitTests.ps1 -TestExe "$PWD\Out\x64\Debug\PlayFabGameSaveUnitTests.SourceLinked\PlayFabGameSaveUnitTests.exe" -ResultsFile "$PWD\Out\GameSaveSourceLinkedUnitTests.xml" -SourceLinked
```

The source-linked run includes cancellation, archive/file-error, lifecycle, and tracing assertions.
Archive reuse checks preserve the completed operation's error through close, then report only the
new operation's callback result after reinitialization.
It also verifies that cleanup failure after a successful upload preserves a subsequent upload's
reservation while returning the cleanup error.
It fails if the cancellation suite is absent or disabled. The GDK PR gate builds and runs both
modes. Platforms requiring storage mounts still need on-device cancellation/cleanup coverage;
the injected cleanup failures on Windows do not replace it.

### Build XSAPI Components

The XSAPI scenarios use GameTestAppWindows, which `tests-build.ps1` builds (the separate `xsapi-build.ps1` was removed):

```powershell
Utilities\Scripts\tests-build.ps1 -SkipXbox
```

### Build via Visual Studio

Open `PlayFabGameSave.C.GDK.vs2022.sln`, select `Gaming.Desktop.x64 | Debug`, and build.

**Output locations:**
- GameTestAppWindows: `Out\x64\Debug\GameTestAppWindows\`
- GameTestController: `Out\x64\Debug\GameTestController\`

### NuGet: why the build script moves `NuGet.config` aside

`tests-build.ps1` renames the repo's `NuGet.config` to `NuGet.config.bak` for the duration of the
build and restores it in a `finally` block. **This is deliberate — don't "clean it up".**

The repo `NuGet.config` (auto-generated by the Gardener `CentralFeedServiceAdoptionPlugin`) does
`<clear />` and pins a single feed, `xbox_PublicPackages`. That feed requires an authenticated
session and returns **`401 (Unauthorized)`** on a dev box without one, which fails restore for the
`packages.config` projects (`Test\GameTestAppWindows`, `Test\PlayFabGameSaveManualGDKTestApp`,
`Test\PlayFabGameSaveUnitTests`). Moving it aside lets the machine-level
`%APPDATA%\NuGet\NuGet.Config` apply instead, which carries the `azure-default` mirror
(`packagefeedproxy.microsoft.io`) that resolves without an interactive login.

> ⚠️ **Never work around a NuGet failure by adding `-Source https://api.nuget.org/v3/index.json`.**
> `nuget.org` is **deliberately disabled machine-wide** — it is listed under
> `<disabledPackageSources>` in `%APPDATA%\NuGet\NuGet.Config` as a supply-chain-attack control, and
> the repo config's `<clear />` is intentional. Bypassing either defeats a security control that was
> added on purpose. Authenticate to the feed, or use the no-restore validation below.

Useful when diagnosing a restore failure:

| Symptom | Meaning |
|---|---|
| `Unable to load the service index for source ...xbox_PublicPackages...` + `Response status code does not indicate success: 401 (Unauthorized).` | No authenticated feed session. Expected outside CI; this is what moving `NuGet.config` aside avoids. |
| `This project references NuGet package(s) that are missing on this computer.` | Restore never succeeded. Fix restore — this is not a project-file bug. |
| `msbuild /t:Restore` → `Nothing to do. None of the projects specified contain packages to restore.` | `/t:Restore` only handles `PackageReference`. These projects use `packages.config`; restore with `nuget restore <packages.config> -PackagesDirectory <dir>`. |

### Controller device-identity regression

```powershell
dotnet run --project Test\GameTestController.Tests\GameTestController.Tests.csproj
py Utilities\Scripts\tests-run.py gamesave-pc --only 146 --no-captureetl
```

This standalone regression requires the controller's usual port 15080 listener
permissions and a free port, but no signed-in Xbox user or game device executable.
`Utilities\Scripts\tests-build.ps1` builds it with the controller. It checks that:

- connecting a second local process does not rename the first process, and relaunching
  DeviceA preserves DeviceB's identity;
- after a Relaunch, the reconnect wait never assigns a session that belongs to another role.
  Two local processes share `127.0.0.1` and may share an engine, so the IP + engine fallback
  previously let a relaunched DeviceA role run its commands on the surviving DeviceB process;
- the launched-device registry rejects exited processes and PIDs reused by another process.

Local lifecycle commands only terminate processes the controller registered: auto-launched
devices, relaunched devices, and the `--local-app-path` app (registered under the role its
WebSocket session receives). Each registration records the PID and the process start time, so
a reused PID is treated as already exited. An untracked device fails explicitly instead of
terminating unrelated test processes. A device that does not exit within 10 seconds of being
killed fails `Terminate` and stays registered, so the scenario never continues with it running.
Scenario 146 additionally exercises actual mixed-engine process termination and relaunch in
both directions, probing the surviving and replacement processes without Xbox sign-in.

### GRTS cold-download scenarios

Deleting the save override folder alone does not reset GRTS's cached sync metadata. Scenarios
that need a fresh cloud download must release the active device, uninitialize the game-save
provider, then use `WaitForGameSaveSync` followed by the controller command
`DeleteLocalGameSaveData`. Select the exact provider using `scid` plus `saveFolder` or `xuid`,
rather than choosing the first cached account. Deletion targets only that user/title's **local** GRTS data, never cloud
data, and fails if the provider is missing, active, unsynced, or reports a failed sync.
The cold-download scenarios terminate the old process before cache removal and relaunch it
for the download. Do not call `DeleteSaveRoot` before re-add: it writes `reset-marker.txt`,
which is a new local edit and can legitimately trigger a conflict instead of a cold download.

The PC component scenarios 04, 60, 62, 75, 86, 98, 111, 118, and 145 use
`PFLocalUserCreateHandleWithPersistedLocalId` with the harness's prefixed CustomID login,
following scenario 143. They do not require Xbox account sign-in or `XUserAddAsync`.
Only scenario 75 also calls `PFAuthenticationLoginWithCustomIDAsync`, because it tests that
API; the game-save commands use the local user handle, not that standalone entity.
Xbox-specific authentication coverage belongs in scenarios explicitly testing that integration.
Scenario 145 is marked `pc-grts: failing`: it still reproduces the GRTS stale-init false
conflict (AB#64969424), and its assertions are intentionally unchanged.

For entity-auth providers, use `scid` plus the absolute `saveFolder` instead of `xuid`.
The controller resolves the provider by title and normalized folder, and rejects ambiguous matches
rather than deleting another account's data. Do not assume the provider identifier is a numeric
Xbox XUID. `DeleteLocalGameSaveData` requires exactly one of `xuid` or `saveFolder`.
Scenario 98 passes `scid` and `saveFolder` to its existing `DeleteStorage` action so it deletes
only that provider's local storage while the title is running, rather than every title's `pgs`
directory. This destructive recovery action may discard unsynced data. Without `scid` and
`saveFolder`, `DeleteStorage` keeps its original behavior of deleting every title's `pgs` directory;
passing only one of them is an error. Unlike a cold-download
reset, it does not wait for the active session to finalize. `DeleteStorage` is local-only; its
success does not establish that cloud data was deleted. Scenario 98 therefore asserts that the
relaunched device recovers its uploaded save from the cloud and that a second device sees the
same data; it is not coverage for cloud deletion ("delete everywhere", Bug 61136195).

These scenarios still compare downloaded file sizes and hashes. Do not clear the GRTS cache in
local-only-change/conflict tests, which need to preserve the previous sync baseline.

### Asserting GRTS decisions from its ETW trace

On a PC running GRTS, the controller can check what GRTS decided by reading the local
`GamingServices` trace. `MarkGrtsEvents` records the current time under a name.
`AssertGrtsEvents` flushes the trace, decodes it with `Utilities\Scripts\grts-read-etl.py`, and
keeps the events since a mark (`since`, default `scenarioStart`, set when the scenario begins).

- Every `expect` rule must match between `minCount` (default 1, or 0 when `maxCount` is 0) and
  `maxCount` events.
- No `forbid` rule may match.
- A rule is an event name or a map with `name`, optional `props` (exact, case-insensitive values)
  and counts.
- With `waitSeconds`, the trace is read again every 5 s until the expectations hold. A forbidden
  event fails at once.

```yaml
- command: MarkGrtsEvents
  parameters:
    mark: beforeRestart
# ...
- command: AssertGrtsEvents
  parameters:
    since: beforeRestart
    waitSeconds: 30
    expect:
      - PFUploadRecoverUpload
      - name: PFUploadContextComplete
        maxCount: 1
    forbid:
      - PFContextSyncConflictAddedFiles
```

The trace is shared by every GRTS client on the machine, so pick events that identify the
decision under test, and filter by `props` (for example `UserId` or `Version`) when another
title could log the same event.

### Validating a `.vcxproj` change without building

Build-configuration questions ("did my shared `.vcxitems` swap take effect?", "which `HC_PLATFORM`
is this actually compiling as?") can be answered by MSBuild **evaluation**, which needs no packages
and no compile:

```powershell
$msb = "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin\MSBuild.exe"

# Evaluated ITEMS (what actually compiles) - respects Condition attributes:
& $msb <project.vcxproj> /p:Configuration=Debug /p:Platform=x64 /getItem:ClCompile /nologo

# Evaluated PROPERTIES:
& $msb <project.vcxproj> /p:Configuration=Debug /p:Platform=x64 /getProperty:HCEnableWebSocketCompression /nologo
```

> ⚠️ **Do not use `/pp` to decide which files compile.** `/pp` emits the *merged project XML* with
> `Condition` attributes **intact and unevaluated**, so every conditional `ClCompile` appears
> whether or not it is actually built — e.g. `websocketpp_websocket.cpp` shows up in `pp.xml` even
> when `HCEnableWebSocketCompression=false` conditions it out. Use `/getItem:ClCompile` for items
> and `/getProperty:<name>` for properties.

This confirms the real item list and property values. It does **not** validate compile or link.

When changing which `*.vcxitems` a project imports, update **both** the `<Import ... Label="Shared" />`
in the `.vcxproj` **and** the matching `...vcxitems*{project-guid}*SharedItemsImports = 4` line in
the `.sln`. Miss the `.sln` half and the shared project silently fails to resolve.

---

## Run Tests

### By Suite (Component Category)

```powershell
# PlayFab Core tests (init, auth, entity, telemetry)
py Utilities\Scripts\tests-run.py pfcore

# PlayFab Services tests (catalog, inventory, leaderboards, etc.)
py Utilities\Scripts\tests-run.py pfservices

# XSAPI tests (profile, achievements, presence, multiplayer, etc.)
py Utilities\Scripts\tests-run.py xsapi

# Game Save tests
py Utilities\Scripts\tests-run.py gamesave-inproc
```

### By Specific Scenario

```powershell
# Run specific scenarios by shorthand IDs
py Utilities\Scripts\tests-run.py pfcore --only 1,2,3

# Run a single scenario
py Utilities\Scripts\tests-run.py pfcore --only 06

# Run XSAPI scenario 01
py Utilities\Scripts\tests-run.py xsapi --only 01
```

### Game Save Specific

```powershell
py Utilities\Scripts\tests-run.py gamesave-inproc
py Utilities\Scripts\tests-run.py gamesave-inproc --only <N>
py Utilities\Scripts\tests-run.py gamesave-inproc --stop-on-fail
```

### XSAPI Specific

```powershell
py Utilities\Scripts\tests-run.py xsapi --only 01
py Utilities\Scripts\tests-run.py xsapi
py Utilities\Scripts\tests-run.py xsapi --stop-on-fail
```

### Discover Available Suites

```powershell
# List all available test suites
py Utilities\Scripts\tests-run.py --list
```

---

## Test Tags

YAML scenarios are tagged with category + status:

| Tag | Description |
|-----|-------------|
| `pfcore` | PlayFab Core SDK (init, auth, entity, telemetry) |
| `pfservices` | PlayFab Services (catalog, inventory, leaderboards, groups, etc.) |
| `xsapi` | Xbox Services API (profile, achievements, presence, multiplayer, etc.) |
| `gamesave-inproc` | PlayFab Game Save (inproc engine) |
| `gamesave-pc` | PlayFab Game Save (PC/GRTS cross-platform) |
| `gamesave-xbox` | PlayFab Game Save (Xbox) |
| `passing` | Scenario is expected to pass |
| `failing` | Scenario has known failures or `expectFailure` commands |

---

## Read Logs on Failure

After a test failure, use the log reader to get a structured diagnosis:

```powershell
Utilities\Scripts\read-test-logs.ps1 -FailedOnly
Utilities\Scripts\read-test-logs.ps1 -TailLines 200
```

### Output Locations

| Artifact | Path (relative to repo root) |
|----------|-----|
| Test results JSON | `Out\logs\test-results.json` |
| Controller log | `Out\logs\controller.log` |
| Controller stdout/stderr | `Out\logs\controller-stdout.txt` |
| Device logs | `Out\logs\Device*-stdout.txt` |

---

## Scenario Reference

### Scenario Locations

| Component | Scenario Path |
|-----------|--------------|
| PlayFab Core | `Test/GameTestScenarios\pfcore-*.yml` |
| PlayFab Services | `Test/GameTestScenarios\pfservices-*.yml` |
| XSAPI | `Test/GameTestScenarios/xsapi/xsapi-*.yml` (authoring guide: [`README.md`](../Test/GameTestScenarios/xsapi/README.md)) |
| Game Saves (inproc) | `Test/GameTestScenarios/gamesave-inproc/gamesave-inproc-*.yml` |
| Game Saves (PC) | `Test/GameTestScenarios/gamesave-pc/gamesave-pc-*.yml` |
| Game Saves (Xbox) | `Test/GameTestScenarios/gamesave-xbox/gamesave-xbox-*.yml` |

### Scenario YAML Structure

```yaml
id: pfcore-06-login-xuser
name: PFCore 06 - Login with XUser
tags:
  - pfcore
  - passing
devices:
  DeviceA: {}
defaults:
  stepTimeoutSeconds: 180
blocks:
  init:
    - command: XGameRuntimeInitialize
    - command: XTaskQueueCreate
    - command: XUserAddAsync
  test:
    - command: PFServicesInitialize
    - command: PFServiceConfigCreateHandle
    - command: PFAuthenticationLoginWithXUserAsync
  cleanup:
    - command: PFEntityCloseHandle
    - command: PFServicesUninitializeAsync
executionOrder:
  - role: DeviceA
    block: init
  - role: DeviceA
    block: test
cleanup:
  DeviceA:
    - command: PFEntityCloseHandle
    - command: PFServicesUninitializeAsync
```

### Command Handlers

Commands in YAML map to C++ handler functions in `Test/GameTestAppShared/`:

| Handler Directory | Component |
|------------------|-----------|
| `Test/GameTestAppShared/PFCore/` | PlayFab Core handlers |
| `Test/GameTestAppShared/PFServices/` | PlayFab Services handlers |
| `Test/GameTestAppShared/XSAPI/` | XSAPI handlers |
| `Test/GameTestAppShared/GameSave/` | Game save handlers |

---

## Step-by-Step: AI Build-Test-Fix Loop

### Recommended Loop

```
Loop:
  1. Build:  Utilities\Scripts\tests-build.ps1
  2. Run:    py Utilities\Scripts\tests-run.py <suite> --stop-on-fail --start N
  3. If all pass → done
  4. Read logs in Out\logs\ (controller.log, Device*-stdout.txt)
  5. Fix first failure
  6. Set N = number of scenarios that passed before failure (to skip known-good ones)
  7. Go to 1
```

After local iteration succeeds, run a full pass (without `--stop-on-fail` or `--start`) before declaring success.

### Game Save Loop

```
Loop:
  1. Build:  Utilities\Scripts\gamesave-build.ps1
  2. Run:    py Utilities\Scripts\tests-run.py gamesave-inproc
  3. If all pass → done
  4. Read:   Utilities\Scripts\read-test-logs.ps1 -FailedOnly
  5. Fix first failure
  6. Go to 1
```

### XSAPI Loop (Cross-Repo)

When changing XSAPI source **and** testing via the harness:

1. Edit XSAPI source in sdk.xsapi.internal (`Source\...`)
2. Build the Thunks DLL: `msbuild Build\Microsoft.Xbox.Services.GDK.C.Thunks\Microsoft.Xbox.Services.GDK.C.Thunks.vcxproj /p:Platform=Gaming.Desktop.x64 /p:Configuration=Debug /p:LibHttpClientIncludeSuffix=false`
3. Copy `Microsoft.Xbox.Services.C.Thunks.dll` over the one in `Out\x64\Debug\GameTestAppWindows\` (see the [XSAPI authoring guide](../Test/GameTestScenarios/xsapi/README.md#one-time-pc-setup))
4. Run tests: `py Utilities\Scripts\tests-run.py xsapi --only <N>`

---

## Common Failure Patterns

| Pattern | Likely Cause | Where to Inspect |
|---------|-------------|------------------|
| `E_INVALIDARG` / `0x80070057` | Missing or invalid parameter | Scenario YAML params + handler validation code |
| `HTTP_E_STATUS_*` | Service-side rejection | Device logs for HTTP request/response details |
| `E_PF_*` error codes | PlayFab service error | Device logs, PlayFab error code reference |
| Timeout waiting for device | Device app not running or failed to connect | Controller stderr + device startup logs |
| Build error: missing include | Submodules not initialized, or vcpkg dependencies (nlohmann, libarchive) not restored | `git submodule update --init --recursive`; then restore the platform's triplet (see `specs/DEPENDENCIES.md`, e.g. `Build\vcpkg\Restore-Vcpkg.ps1 -Triplet x64-windows`) |
| NuGet `401 (Unauthorized)` on `xbox_PublicPackages`, or `references NuGet package(s) that are missing` | Repo `NuGet.config` pins an authenticated-only feed | See [NuGet: why the build script moves `NuGet.config` aside](#nuget-why-the-build-script-moves-nugetconfig-aside). Do **not** add `-Source nuget.org`. |
| `BUILD DID NOT COMPLETE` + `The term 'msbuild' is not recognized as a name of a cmdlet` | `tests-build.ps1` calls `msbuild` off `PATH`, which a plain PowerShell session does not have. The .NET stages succeed first, so this looks like a late failure. | Prepend it for the session: `$env:PATH = "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin;$env:PATH"` (or run from a Developer PowerShell). |
| Xbox run times out at the prerequisite stage, last log line is `Launching AdminHelper (will trigger UAC)` preceded by `[TRACE] TryRunViaAdminHelper: pipe not available` | `AdminHelperTray` is not running, so each `EnableNetwork` falls back to a UAC-elevated launch that blocks forever unattended. Note the harness treats a merely `Disconnected` adapter (e.g. Wi-Fi with no network) as "Down — will re-enable", so this can fire on a perfectly healthy machine. | Start `Out\x64\Debug\AdminHelperTray\AdminHelperTray.exe` and approve the UAC prompt once; it then serves subsequent requests over its named pipe. Check with `Get-Process AdminHelperTray`. |
| Xbox run aborts with `Capturing ETL... FAILED` / `[WinError 2] The system cannot find the file specified` | ETL capture tooling (`xbdiagcap`/`xbcp`) is missing or not on `PATH`. Capture is ON by default and aborts the whole run. | Fix the tooling, or re-run with `--no-captureetl` when you only need pass/fail. |
| `E_PF_GAMESAVE_*` | Game save state error | Game save handler code + sync manager state |
| Crash in handler | Invalid state or null handle in test sequence | Device logs, handler file for the failing command |

## Tips for AI Agents

1. **Use `tests-build.ps1`** for the fastest path to a working test setup.
2. **Pass the suite name** (`tests-run.py xsapi`) to scope test runs to the component you're working on.
3. **Use `--only <N>`** to run a single scenario while debugging.
4. **Read device logs first** for integration failures — they contain the HRESULT and request details.
5. **Keep fixes surgical.** Don't refactor while triaging test failures.
6. **Rebuild after every code change** before retesting.
7. **Check the `passing`/`failing` tags** in scenarios — `failing` scenarios have known issues.
8. **Do not edit generated files** in `Source/PlayFabServices/Source/Generated/`. Edit templates and regenerate.
9. **Run a full pass** before declaring a change complete.
