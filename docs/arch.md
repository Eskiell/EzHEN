# EzHEN Architecture

EzHEN is an All-in-One Homebrew Enabler for PS5, providing privilege escalation, background services, Toolbox UI, and fPKG/fSELF support.

| Dimensions | Description |
|------|------|
| Target platform | PS5 (Prospero), target triplet `x86_64-sie-ps5` |
| Positioning | **payload package** loaded after kernel exploit: privilege escalation, services, Toolbox UI, fPKG/fSELF support, etc. |
| License | GPLv3 |
| Build | CMake + Ninja + `PS5_PAYLOAD_SDK` (clang) |

**Runtime prerequisites:** There must first be an **external elfldr (port 9021)** to complete the first hop. After bootstrapper starts, it will pull up EzHEN's own private **9020** `ez_elfldr.elf`. The user payload can only go 9020, and must obtain the precise PID returned by the loader; no process snapshot, no automatic retry, and no rollback will be performed on failure. 9021 is only used as the first boot and 9020 recovery channel.

---

## 1. Overall architecture

### 1.1 Loading link
```
[WebKit / IPV6 or other kernel exploit]
        │
        ▼
  EzHEN.elf  (unpacker)
│ LZMA decompression embedded bootstrapper
│ Sent bootstrapper.elf via 9021
        ▼
  bootstrapper.elf
│ 1. Raise privileges (elfldr_raise_privileges)
        │  2. remount /system、/system_ex
│ 3. unmount /update (prevent system updates)
│ 4. Start embedded ez_elfldr.elf via 9021 (monitoring 9020)
│ 5. Start the embedded ELF bytes through 9020 sequence: util → daemon
        ▼
┌──────────────────────────┬──────────────────────────┐
│  util.elf                │  daemon.elf              │
│ Tool Service Daemon / Cheats │ Core Daemon │
└────────────┬─────────────┴────────────┬─────────────┘
             │                          │
             ▼                          ▼
          Unix IPC              inject shellui.elf
                                → SceShellUI (Toolbox)
```
User-loaded kstuff (fself/fpkg). EzHEN does not embed or activate the second copy.

**Boot sequence serial:** util → daemon.

- util first provides network/IPC and other services
- daemon is injected into Toolbox
- It is assumed that the user's kstuff is stable before injection; starting another kstuff will cause a kernel panic

If you ptrace the same process in parallel, it may easily cause Toolbox to timeout or crash.

### 1.2 Build embedding relationship
```
shellui.elf ───────┐
util.elf ───────────┼──► Single copy embedding bootstrapper.elf
daemon.elf ────────┤         ▼ LZMA
ez_elfldr.elf ──┘    bootstrapper.elf.lzma
                            │
▼ Embed
EzHEN.elf (end user payload)
```
When running, `bootstrapper.elf` will check `ez_elfldr.elf`, `util.elf`, `daemon.elf`, and `shellui.elf` to `/data/EzHEN/bin/` and publish the current boot authoritative size and SHA-1 list in `/system_tmp/ezhen/runtime_bins.manifest`; `daemon.elf` will not be repeated `.incbin` Bulky ELF (frees ~14.5 MB of resident memory), only pulled up via private `:9020` `file:` URI when needed after checking against manifest `util.elf`, or read into heap memory on demand to complete `:9021` raw byte recovery / released immediately after `SceShellUI` injection.

Build phase (`scripts/build.sh`):

1. Dependency checking and sync compatibility (kstuff is no longer downloaded or embedded)
2. CMake configure (`prospero-cmake` + Ninja)
3. A single full run of `cmake --build` produces internal libraries, `shellui.elf`, `ez_elfldr.elf`, `util.elf`, `daemon.elf`, `bootstrapper.elf` (and `.lzma` packaging) and the final `EzHEN.elf` in parallel according to the dependency graph

> User Payload uses bare `.elf` file, stored in `/data/EzHEN/payloads/`
> or the USB's `.../payloads/` directory.

The product falls in the repository root directory `build/bin/` (static library `build/lib/`; CMake tree `build/`).

### 1.3 Repository layout
```
EzHEN/
├── assets/ # icons, etc.
├── docs/ # Technical documentation (including this article)
├── scripts/ # Build and host-side tools
├── source/ # CMake main project
│ ├── bootstrapper/ # launcher
│ ├── daemon/ # core guardian
│ ├── util/ # Tool guard (gold finger, IPC, etc.)
│   ├── shellui/      # Toolbox
│ ├── unpacker/ # final EzHEN.elf
│ ├── ez_elfldr_server/ # Private 9020 runtime loader
│ ├── libNineS/ # ShellUI injection orchestration
│ ├── libez_* # Shared internal static library (ipc/settings/proc/platform/ready/detour/fps/patch/payload/conflict/elfldr/sprx/rtld/lifecycle)
│ ├── common/ # The underlying implementation of project sharing
│ ├── include/ # Public header file
│ └── platform/ps5/stubs/ # PS5 system library link stub
├── third_party/ # External source code and precompiled dependencies, no git submodule
├── tools/ # NID stub and other repository-side generation tools
└── .cache/ # Local cache (not submitted; embedded kstuff is no longer stored)
```
---

## 2. Module responsibilities

### 2.1 `unpacker` → `EzHEN.elf`

- Final payload on user side
- `bootstrapper.elf` with built-in **LZMA compression**
- After decompression, send and execute through **9021**
- LZMA decoding implementation that relies on 7zip-sdk

### 2.2 `bootstrapper` → `bootstrapper.elf` (then compressed into `.lzma`)

- Elevate privileges, partition remount, prevent updates
- Embed `ez_elfldr.elf`, `daemon.elf`, `util.elf` and icon resources in `.incbin`
- First use external 9021 to start the built-in `ez_elfldr.elf`, and then use 9020 to start util / daemon
- Scan and automatically start user payload ELF with `.auto_start` tag
- Optional log port **9088**

Key startup strategies:

1. Check external elfldr on `127.0.0.1:9021` (required for first hop)
2. Start the built-in `ez_elfldr.elf` and confirm via handshake `127.0.0.1:9020`
3. Send internal ELF bytes sequentially: util → daemon; 9020 is the normal path, 9021 only assumes boot/recovery responsibilities
4. After each sub-ELF is started, set the main thread name to the stable process name (`ez_util.elf` / `ez_daemon.elf`)
5. Only load user `.elf` with `.auto_start` under `/data/EzHEN/payloads/` when 9020 is healthy. Keep an existing instance when a valid PID record is present; otherwise use the exact PID reported by the loader.

Reissue kstuff after no detection. User's kstuff needs to be loaded before EzHEN; `/data/EzHEN/kstuff.elf` and `/mnt/usb0/no_kstuff` are no longer read.

### 2.3 `daemon` → `daemon.elf` (Critical daemon)

- Depends on `/data/EzHEN/bin/{shellui,util,ez_elfldr}.elf` and `/system_tmp/ezhen/runtime_bins.manifest` SHA-1 manifests dropped by `bootstrapper` (does not reside large `.incbin` copies in process memory)
- Read disk verification on demand `shellui.elf` and then inject `SceShellUI` through **libNineS** and release the buffer immediately
- Monitor private 9020 and util in dependency order: 9020 read disk verification `ez_elfldr.elf` when exception occurs and send raw bytes to recover through external 9021 (compatible with external elfldr lower than v0.22), and then recover util through 9020 `file:` URI
- 9020 Release the busy mark when loading Payload synchronously to avoid accidental health check; if it does not recover after the bounded grace period, it will be treated as stuck.
- Unix socket: `/system_tmp/ezhen/ipc/crit_service`
- IPC prefix `0x9000000` (`BREW_*`)
- Toolbox resume after rest: SceSysCore `NOTE_EXEC` recognizes new `NPXS40087`, waits for `libSceNpTrophy.sprx` and `libSceNpTrophy2.sprx`, press `rest_mode.resume_reinject_delay_seconds` and waits before injecting (reference [kstuff-lite](https://github.com/EchoStretch/kstuff-lite)）
- Unix IPC and TCP **9048** close and relisten when `accept` fails (refer to [ps5-payload-manager](https://github.com/itsplk/ps5-payload-manager))

Main abilities:

- Remount, copy/delete directory, stat, chmod
- Enable Toolbox
- Fan threshold adjustment
- Force kill process/kill daemon process

### 2.4 `util` → `util.elf` (Utility daemon)

- Separate from critical to carry network/IO and heavier services to improve stability
- Unix socket: `/system_tmp/ezhen/ipc/util_service`
- IPC prefix `0x8000000` (`BREW_UTIL_*`)

| Service | Port/Inlet | Description |
|------|-------------|------|
| Cheats | IPC | flat-file cheat engine (multi-source `TITLE_VERSION[_PROCESS][_SOURCE_ID].ext` + mdbg/kdirect); see [util_arch](util_arch/) |
| Toolbox request | IPC | util requests `BREW_ENABLE_TOOLBOX` to crit after crash and re-pull; rest and resume in daemon |

`klog_printf` / `klog_puts` of `ps5/klog.h` are used to write kernel logs and do not provide TCP network services.

### 2.5 `shellui` → `shellui.elf` (Toolbox UI)

- Inject the Mono layer of `SceShellUI`
- Provide Debug Settings style menu and extension entrance
- Toolbox and subpage menu XML are dynamically assembled by `ps5ui::Page` (`toolbox_xml.cpp`)

Main menu capabilities:

- Content installation and management (system PkgInstaller UI, additional content management)
- Payload and kernel components (user Payload; external plug-ins installed. kstuff is loaded by the user)
- Game assistance (Cheatfinger engine, EzHEN game options)
- Monitoring and display (ShellUI monitoring bar, Title ID)
- Account activation
- System and hardware (fans, external HDD, BD activation)
- Network services (Remote Play pairing)
- Operation preferences (toolbox language, controller shortcut keys)
- Advanced Debugging / About

USB Payloads uses `Sce.Vsh.AutoMounterWrapper`, following the native Package
Installer: `requestUsbMap(deviceId, "/", 1, 0, ...)`, read the returned root,
then `requestUsbUnmap(deviceId, "/")`. Scans and imports obtain separate access
scopes; import keeps access until the copy to `/user/data/EzHEN/payloads`
finishes. New imports copy staged data into an exclusively created destination
instead of using hard links, with partial-file cleanup on handled failures.
The destination is visible during this copy. Replacement requires confirmation
and publishes the staged copy with `rename()`.

Installed payload details end with a confirmed Remove action, disabled while
the payload is running or launching. Stopped internal payloads can be deleted
with their auto-start, schedule and PID files; USB sources are excluded.
Removing a payload returns to the refreshed payload list.

Remote Play is handled by `remote_play.cpp`: parsed through `libSceRemoteplay.sprx`
Native `sceRemoteplay*` API, enables Remote Play registry settings, generates PINs, and in the background
Confirm client registration. Video streaming and client transfers are still handled by the PS5’s native Remote Play service;
EzHEN is only responsible for pairing and device registration. Pairing information can be saved to USB from the web page.

For details on the injection path, see [shellui-injection.md](shellui-injection.md).

HomeUI top navigation and Settings Debug Settings entry cover 2.30–13.60 according to firmware profile; starting from 11.00, Settings goes to `debug_settings_old`.

Monitor bar FPS sampled by daemon skip-hook: `libez_fps` via `/dev/dce` ioctl
and DMAP to read the `libSceAgcDriver` loaded by the game. ShellUI is responsible for displaying FPS, CPU, GPU,
RAM and IP. Sampling implementation reference [PHU Games Tools](https://github.com/ArkSama) (ArkSama).

### 2.6 Internal static library

| Library | Function |
|----|------|
| **libez_elfldr** | **only** ptrace/`pt_*` + inject side `elfldr_load` / `elfldr_payload_args` / built-in loader side `elfldr_spawn` / `elfldr_read` / `elfldr_raise_privileges`; **authid is not flipped on each ptrace** (privilege raised once by inject entry) |
| **libNineS** | Process injection orchestration (`inject_elf`/stager); **proc/ucred → libez_proc**; **pt/elfldr → libez_elfldr** |
| **libez_ipc** | **Client** (injectee double singleton) + **Server transmission loop** (`ipc_server`: listen/accept/loop/reply; `accept` failed rebinding, please refer to ps5-payload-manager); shared by daemon/util/shellui |
| **libez_settings** | Unify `config.ini` schema; each process uses `ez::Settings g_settings` as the source of truth |
| **libez_fps** | skip-hook FPS sampling (PHU Tier 1A/1E/1F formula, 100-sample multi-pass calibration, cached DMAP physical address, `/dev/dce`/AgcDriver/seqlock release); implementation from [PHU Games Tools](https://github.com/ArkSama) |
| **libez_sprx** | Standard SPRX/PRX loading use case with minimal INI `SprxCatalog`; policy layer decoupled from ptrace runtime, production adapter calls `sceKernelLoadStartModule` via remote `pthread_create`, supports idempotent checks, timeouts, return codes, dependency ordering and temporary memory cleanup |
| **libez_detour** | Shared Detour hook stack (lower-level disassembly/relocation from `ez_x64_reloc`) |
| **ez_x64_reloc** | Shared `hde64` + `x64_relocator` (shared by `libez_detour`, `libez_fps` and `daemon` to avoid repeated compilation) |
| **libez_proc** | shared proc/ucred (allproc traversal, dynlib, authid) + **sysctl process query** (`find_pid` / `ez_find_pid_ex` / `isProcessAlive`); shared by daemon / util / shellui / bootstrapper |
| **libez_platform** | Platform leaves: `if_exists` / `touch_file` / `rmtree` / `ez_base64_encode`, `EzHEN_log` (configurable tag/path; sink status is **in-process**, each process must adjust `ez_log_configure` by itself, otherwise only klog/stdout will be entered; when multiple processes share the same path, rely on a single `O_APPEND` write + `<path>.lock` non-blocking rotation lock guarantees consistency; the upper limit is driven by `ez::apply_log_settings` (driven by `[logging] max_bytes`), `ez_notify`; repairing one place will benefit the whole tree |
| **libez_ready** | Cross-process ready/runtime flag (`/system_tmp/ezhen/ready/<name>`) and wait/timeout coordination |
| **ez/lnc.h** | Shared LNC launch ABI (`LncAppParam` / `Flag` / error code); daemon `launcher.hpp` is shim only |

#### Daemon module

| Modules | Responsibilities |
|------|------|
| **msg.cpp** | `IPC_loop` + transport glue only |
| **ipc_handle.cpp** | crit command table distribution |
| **daemon_inject.cpp** | Toolbox injection: cold start/IPC injection immediately; rest recovery reference kstuff-lite (SysCore EXEC + trophy sprx + configurable delay) |
| **daemon_settings.cpp** | LoadSettings + mtime cache |
| **daemon_fs.cpp** | remount / chmod / test_sb / reply / fan / ForceKill / pid find |
| **daemon_fps.cpp** | render/skip-hook FPS thread + independent V-sync sampling thread; when the original value is invalid, the V-sync thread takes over; only the render thread publishes `/system_tmp/ezhen/fps_sample` |

#### ShellUI module

| Modules | Responsibilities |
|------|------|
| **ipc.hpp** | `ez/ipc_client` only (**not** pulling HookedFuncs) |
| **shellui_types.hpp** | enum/overlay/settings types |
| **hooked_funcs.hpp** | Mono hooks + UI API (include types) |
| **mono_runtime** | Mono reflection / attribute reading and writing / class search |
| **toolbox_xml** | `generate_*_xml` / `generate_toolbox_xml` Menu XML (`ps5ui::Page`) |
| **settings_ui** | `settings_commit` / SaveSettings and other UI side settings |
| **shellui_notify / shellui_proc** | UI using `notify(const char*)` with process/USB helper |
| **hook_onpress + onpress_*** | Page ownership strategy + table-driven OnPress: the native Settings page is purely transparent, and the Toolbox is de-domained by root / cheats / payloads / account, etc. |

#### Ready / runtime flags protocol

| tagname | publisher | waiter/purpose |
|--------|--------|----------------|
| `util` | After the IPC thread is started, the content of util is its own PID | bootstrapper, runtime supervisor and shutdown process identify the built-in util instance |
| `kstuff` | bootstrapper marks ready, does not start kstuff | daemon before injecting toolbox |
| `daemon` | After the daemon starts the IPC thread, the content is its own PID | bootstrapper identifies the built-in daemon instance |
| `toolbox` | After shellui injection is completed, the content is its own PID | daemon judges whether to skip or re-inject according to the current SceShellUI PID |
| `fps_overlay` | clear on startup | ABI placeholder; real-time FPS status published in `/system_tmp/ezhen/fps_sample` |
| `util_booted` | After util cold start is completed | After util crashes/repulses, it requests daemon and then injects Toolbox |

#### IPC layering (after deepening)
```
ipc_wire.hpp unified 24B variable length frame header (FrameHeader, Channel, request_id)
msg.hpp path and command enumeration (DaemonCommands, IPC_Ret)
ipc_server.* Transmission: Unix listen/accept/recv/send + thread loop + reply
handleIPC (process) business: crit and util command tables respectively
ipc_client.* Inject side client
```
#### Configuration layering
```
ez::Settings persistence schema (dual path twin: primary + shellui)
ez::SettingsStore in-process thread-safe source of truth (mutex + snapshot/store/update)
g_settings            daemon/util: SettingsStore; shellui: Settings (UI thread)
LoadSettings() unified bool contract: refresh the store; use the default for missing files and succeed
mtime gating settings_config_newest_mtime — invalidate any twin update
Runtime atomic util rest-mode/network flags etc.
OverlayLayout shellui only: derived from overlay.edge + overlay.align; pure function in overlay_layout.hpp
```
### 2.8 Host tools (`scripts/`)

| Script | Purpose |
|------|------|
| `build.sh` | One-click build pipeline |
| `sync_dependencies.sh` | Dependency synchronization; no longer download or embed kstuff |
| `send_elf.py` / `send_payload.ps1` | Network sending ELF |
| `launch.py` | IPC control application |
| `shutdown_ez.py` / `kill_daemon.py` | Shut down the stack from PC: util → Restart ShellUI → daemon exit; **Do not kill kstuff** (TCP **9048**) |
| `daemon_log.py` | Daemon process log |
| `pack_bootstrapper.py` | bootstrapper size, SHA-1 and LZMA packaging (cross-platform Python) |

---

## 3. IPC and communication model
```
shellui / homebrew
        │ Unix domain socket
        ├─► /system_tmp/ezhen/ipc/crit_service  (daemon, 0x9xxxxxxx)
        └─► /system_tmp/ezhen/ipc/util_service  (util,   0x8xxxxxxx)

homebrew (app jailbreak)
        └─► sandbox file  …/download0/etahen_jailbreak|ezhen_jailbreak
(SceSysCore process event triggers Running Big App rescan + sandbox vnode + whitelist TID)
```
### 3.1 Message format

The local Unix RPC sockets (`crit_service` and `util_service`) use the 24-byte little-endian frame header defined by `source/include/ez/ipc_wire.hpp` and a variable-length payload:
```cpp
namespace ez::wire {
struct FrameHeader {
  uint32_t magic = 0x50494E4Fu; // 'ONIP'
  uint16_t version = 1;
  Channel channel;              // DaemonRpc=1
  uint32_t command = 0;
uint32_t request_id = 0; // Request-response association ID (fixed to 0 for one-way Bridge frames)
int32_t status = 0; // 0 indicates success, negative value indicates error code
  uint32_t payload_size = 0;
};
}
```
### 3.2 Main command families

**Critical(daemon, about `0x9000000`):**

- `BREW_REMOUNT_FOLDER` / `BREW_STAT_CMD` / `BREW_COPY_*` / `BREW_DELETE_DIR`
- `BREW_CHMOD_DIR` / `BREW_ENABLE_TOOLBOX`
- `BREW_ADJUST_FAN_SPEED`
- `BREW_KILL_DAEMON` / `BREW_FORCE_KILL_PID`

**Util (approximately `0x8000000`):**

- `BREW_UTIL_LAUNCH_PAYLOAD`
- `BREW_UTIL_GET_GAME_VER` / `BREW_UTIL_GET_GAME_CHEAT` / `BREW_UTIL_TOGGLE_CHEAT`
- `BREW_UTIL_DOWNLOAD_CHEATS` / `BREW_UTIL_CHEAT_SYNC_STATUS` / `BREW_UTIL_CANCEL_CHEAT_SYNC` (git catalog synchronization)
- `BREW_UTIL_SET_SYSTEM_LANG` (daemon polls to console system language changes pushed via IPC; util re-stores SCE language and refreshes notification language)

**ABI placeholder command:**

- `BREW_UTIL_UNUSED_FTP_TOGGLE` / `BREW_UTIL_UNUSED_FTP_STATUS` /
  `BREW_UTIL_UNUSED_FTP_RECOVER` retains the old version of the published value and will not process it again
- `BREW_UTIL_UNUSED_SHADOWMOUNT_TOGGLE` /
  `BREW_UTIL_UNUSED_SHADOWMOUNT_STATUS` retains the old version of the published value and will not process it again
- `BREW_UTIL_UNUSED_DPI_TOGGLE` / `BREW_UTIL_UNUSED_DPI_STATUS`
  Keep the old published values and no longer process them

| Command | Current Behavior |
|------|----------|
| `BREW_UNUSED_ACTIVATE_DUMPER` | Fixed occupation of `0x9000004` and return unsupported to keep subsequent command sequence numbers stable |
| `BREW_UNUSED_DECRYPT_DIR` / `BREW_UNUSED_TESTKIT_CHECK` | Return unsupported |
| `BREW_UTIL_UNUSED_KLOG` / `BREW_UTIL_UNUSED_DPI_TOGGLE` / `BREW_UTIL_UNUSED_DPI_STATUS` | Return unsupported |
| `BREW_UTIL_UNUSED_SHELLUI_ON_STANDBY` | Returns unsupported; rest recovery is handled by the daemon's SceSysCore `NOTE_EXEC` |
| `BREW_UTIL_UNUSED_RELOAD_CHEATS` | Return unsupported; cheat hot reload by file signature |
| `BREW_UTIL_UNUSED_DOWNLOAD_KSTUFF` / `BREW_UTIL_UNUSED_LEGACY_CMD_SERVER` | Return unsupported |
| `BREW_UTIL_UNUSED_LEGACY_SERVICE_SCAN` / `BREW_UTIL_UNUSED_LEGACY_SERVICE_TOGGLE` | Return unsupported |
| `BREW_UTIL_LAUNCH_ELFLDR` | Return unsupported; private 9020 managed by bootstrapper |

### 3.3 Runtime path

| Path | Purpose |
|------|------|
| `/data/EzHEN/` | Data root directory |
| `/data/EzHEN/config.ini` | Configuration |
| `/data/EzHEN/EzHEN.log` | Main log; shared by the three processes of daemon, ShellUI, and bootstrapper (differentiated by tags). **ShellUI is in the vsh sandbox, and opens the sandbox view of the same file `/user/data/EzHEN/EzHEN.log`**; `/data` is not reachable in the sandbox, writing `/data/...` will cause the open to fail, and ShellUI will only enter klog but not the file (`ez_log_configure` will report an error to klog when it fails). Each record is written once with `O_APPEND` to ensure atomic appending; the rotation is serialized across processes by `<path>.lock`. The lock is acquired in a non-blocking manner. If it cannot be grabbed, the current rotation will be skipped. The single file limit is controlled by `[logging] max_bytes` in `config.ini` (default 768 KiB, plus 3 backups for a total of 3 MiB) |
| `/data/EzHEN/EzHEN_util_daemon.log` | util process independent log |
| `/data/EzHEN/EzHEN_crash.log` | Crash signal and traceback log; written by daemon / util / bootstrapper, appended and retained across restarts. When it exceeds 1 MiB, the next configuration of the sink will move it to `.1` (retaining only one generation) to prevent `/data` from being filled up unbounded |
| `/data/EzHEN/payloads/` | User payload `.elf` (staged to the same directory during startup) |
| `pkg.search_path_0`…`pkg.search_path_7` | Custom PKG folders; ShellUI scans their `/user/data` or `/usb*` views and submits the system-visible paths to AppInstUtil |
| `/system_tmp/ezhen/ipc/*` | Unix IPC socket |
| `/system_tmp/ezhen/ready/<name>` | ready/runtime tag; `toolbox` content is SceShellUI PID |
| `/system_tmp/ezhen/pid/<key>.PID` | User Payload PID status |
| `/system_tmp/ezhen/app_launched` | ShellUI LaunchApp return value |
| `/system_tmp/ezhen/patch_plugin` | LaunchApp patch gate (external tag; ShellUI only reads) |

### 3.4 Itemzflow compatibility status

- App jailbreak accepts requests from any app with a valid Title ID. The requester PID must resolve to that same Title ID before sandbox escape is granted.
- `0x9000004` of Critical IPC is a stable ABI placeholder value, and subsequent command sequence numbers are consistent with the Itemzflow client.
- ItemzCore connects to `/system_tmp/etaHEN_crit_service`, daemon monitors
  `/system_tmp/ezhen/ipc/crit_service`; Clients using the fixed previous path may wait up to one minute.

---

## 4. Function list

### 4.1 System/HEN Core

- Privilege escalation and partition remount
- Prevent system updates (unmount `/update`)
- **kstuff**: fself/fpkg is provided by kstuff loaded by the user, EzHEN is not embedded or started
- App jailbreak (start and stop according to settings; SceSysCore life cycle event triggers Running Big App rescan, followed by sandbox vnode and whitelist TID. EXEC identity is not ready or NOTE_TRACK is lost, short retry, no sandbox resident scan)
- Toolbox resume after rest (kstuff-lite: new ShellUI PID + trophy sprx, wait for `rest_mode.resume_reinject_delay_seconds` again)
- Listening socket rebinding after break (ps5-payload-manager: IPC/TCP `accept` failed self-healing)
-Dual daemon architecture (util can be pulled up by daemon)

### 4.2 User interface (Toolbox)

- Debug Settings style menu
- Content installation and management, payload and kernel components
- Payload Manager, ShadowMountPlus, and game-process SPRX/PRX modules
- Game assistance, monitoring and display
- Account activation
- System and hardware, operating preferences
- Advanced debugging
- cheat (flat file + mdbg/kdirect)

### 4.3 Network Services

- The first hop depends on the external **9021 elfldr**; it is also the recovery root of the private 9020. User Payload strictly uses the built-in **9020 ez_elfldr** and does not fall back 9021
- **ShadowMountPlus**: started after kstuff-ng and managed as a standalone service through the Toolbox.
- **Remote Play**: ShellUI calls the PS5 native Remote Play API to complete PIN generation and client registration confirmation

All `.elf` filenames of user payloads use the same payload page, automatically start scanning and sharing
loader. User payloads are terminated only by an explicit stop action on the payload page; when a valid PID record already exists,
Subsequent launch and auto-launch requests maintain the existing instance.

### 4.4 Configuration

- `config.ini` driver switches (overlay, shortcut keys, etc.)

## 5. Dependent components

### 5.1 Build and runtime (external)

| Dependencies | Description |
|------|------|
| **ps5-payload-sdk** (`PS5_PAYLOAD_SDK`) | Prospero tool chain, `prospero-cmake`, system header files |
| **clang** | Target `x86_64-sie-ps5` |
| **elfldr @ 9021** | Required for first hop, not packaged with EzHEN |
| **ez_elfldr @ 9020** | EzHEN built-in private runtime loader; pulled up by bootstrapper |
| Kernel exploit | Such as IPV6, etc., used to obtain code execution first |

### 5.2 Third-party dependencies (`third_party/`)

There is no git submodule in this repository. kstuff-lite is not checked out within the tree. After the break Toolbox resumes still referring to its exposed ShellUI PID monitoring, the upstream is [EchoStretch/kstuff-lite](https://github.com/EchoStretch/kstuff-lite).

### 5.3 Third-party source code in the tree

| Library | Purpose |
|----|------|
| **7zip-sdk (LZMA)** | unpacker unzip bootstrapper |
| **cJSON** | JSON (notifications, IPC payloads, etc.) |

The cheat parser uses AES, base64, miniz, and SHA-256 implementations compiled directly in `third_party/cheat_support/`.

### 5.4 Precompiled static library

| Library | Purpose |
|----|------|
| **libkeystone** (`third_party/keystone/`) | ShnExt assembly |

The C++ runtime is provided by `PS5_PAYLOAD_SDK/target/lib`. Cheat repository synchronization link SDK
libcurl/OpenSSL of `target/user/homebrew`, embed the SDK CA bundle verification certificate, and use
miniz directed extraction of `cheats/` in HTTPS ZIP. User Payload passes
`common/elfldr_remote.c` uses private 9020; external 9021 used for first boot and recovery 9020.

### 5.5 PS5 system library stub (`source/platform/ps5/stubs/*.so`)

Current link target:

- `libkernel_sys`
- `SceSystemService` / `SceUserService`
- `SceNetCtl` / `SceNet`
- `SceNotification` / `SceRegMgr`
- `SceSysCore` / `SceAppInstUtil`
- `SceGnmDriver`

Resolves to host system modules at runtime.

### 5.6 Build phase tools

| Tools | Purpose |
|------|------|
| **Go stubber** (`tools/stubber/`) | NID stub generation |
| **Python3** | Build helper scripts (such as `encryptver.py`) |
| **lzma/xz** | bootstrapper packaging |

## 6. Summary of architectural features

1. **Hierarchical Embedding**
   Users only issue one `EzHEN.elf`, and the full set of services are decompressed and launched internally.

2. **Dual daemon**
   Critical (injection/monitoring) is separated from util (network/IO), and util can recover from crashes.

3. **elfldr has clear boundaries**
   The external 9021 is only responsible for the first hop; the built-in 9020 is used during runtime, and a handshake is used to avoid misuse of other port-occupying services.

4. **UI = Process Injection**
   Toolbox is not an independent App, but Mono code injected into ShellUI by ptrace.

5. **kstuff source**
   fPKG/fSELF comes from the user's own kstuff. EzHEN does not package or start, nor does it end when closing the stack.

6. **IPC protocol is stable**
   Unix socket; ABI placeholder command keeps issued command sequence number stable.


---

## 7. Related documents

| Documentation | Description |
|------|------|
| [../README.md](../README.md) | Project overview, function list, configuration, loading method |
| [shellui-injection.md](shellui-injection.md) | ShellUI injection path, security contract and failure behavior |
| [pkg-writeup.md](pkg-writeup.md) | PS5 PKG Technical Description |
| [../source/README.md](../source/README.md) | Source tree and build instructions |
| [../third_party/README.md](../third_party/README.md) | Third-party source code and runtime dependencies |

---

## 8. Build Quick Check
```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk

./scripts/build.sh
# Only compile verification when vendor is missing:
# ./scripts/build.sh --stub-missing
```
Manual CMake (supports `source/CMakePresets.json` or calling the SDK wrapper directly):
```bash
# Use default configuration and build (ps5-debug or ps5-release)
cmake -S source --preset ps5-debug
cmake --build build/ps5-debug

# Or directly call the CMake package that comes with the SDK
"$PS5_PAYLOAD_SDK/bin/prospero-cmake" -S source -B build -G Ninja
cmake --build build
```
