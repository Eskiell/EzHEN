# util daemon architecture

`util.elf` is EzHEN's **Utility daemon**: separated from `daemon.elf` (critical), it hosts network IO, cheat and Toolbox related services.

| item | value |
|----|-----|
| Products | `build/bin/util.elf` |
| Source code root | `source/util/` |
| Unix IPC | `/system_tmp/ezhen/ipc/util_service` |
| IPC command prefix | `0x8000000` (`BREW_UTIL_*`) |
| Log | `EzHEN_log` → stdout + klog + `/data/EzHEN/EzHEN_util_daemon.log` |
| Crash log | `/data/EzHEN/EzHEN_util_crash.log` |

See [arch.md](../arch.md) for the global architecture.
Cheats **C++ design** see [cheats_cpp.md](cheats_cpp.md); see `source/util/source/cheats/README.md` for format details.

---

## 1. Position in the overall system
```text
┌─────────────┐     spawn/load      ┌──────────────┐
│ bootstrapper│ ──────────────────► │  daemon.elf  │  critical IPC
└─────────────┘                     │  (main)      │  /system_tmp/ezhen/ipc/crit_service
                                    └──────┬───────┘
│ Can also be pulled up
                                           ▼
                                    ┌──────────────┐
│ util.elf │ util IPC + Network Service
                                    └──────┬───────┘
           ┌───────────────────────────────┼───────────────────────────────┐
           ▼                               ▼                               ▼
ShellUI game process
(Unix socket client) mdbg|kdirect write memory
```
**Typical client**: `shellui.elf` connects to util socket through `IPC_Client(util_daemon=true)`.

---

## 2. Startup sequence (`main` call chain)

Entry: `source/util/source/main.cpp`.
```text
main()
 │
├─ 1. Set the stable thread name ez_util.elf
├─ 2. sceNetCtlInit / sceUserServiceInitialize / Log and notification initialization
 ├─ 3. setjmp + fault_handler_init(cleanup)
 ├─ 4. payload_get_args() → kernel_base
├─ 5. Refresh the system language and enter PTRACE_AUTHID
├─ 6. Clean util crash log
├─ 7. LoadSettings() # Load util configuration
├─ 8. start_ip_thread() # Refresh the local IP in the background
├─ 9. pthread_create(IPC_loop) # Resident Unix monitor
├─10. Release util ready/runtime tag
 ├─11. CheatService::ensureDir()
 │
 └─12. for(;;) sleep(1)
```
Key points:

- **IPC thread starts before the main loop**; if listen `accept` fails, it will self-heal and rebind (refer to [ps5-payload-manager](https://github.com/itsplk/ps5-payload-manager)).
- Toolbox rest resume on **daemon**'s SceSysCore `NOTE_EXEC` (new `NPXS40087`), wait for `libSceNpTrophy.sprx` and `libSceNpTrophy2.sprx`, then press `rest_mode.resume_reinject_delay_seconds` to wait for post-injection (reference [kstuff-lite](https://github.com/EchoStretch/kstuff-lite)).
- Cheat **service status** `ensureDir` once after cold start.

---

## 3. Module map and responsibilities
```text
source/util/
├── source/
│ ├── main.cpp # Life cycle orchestration
│ ├── msg.cpp # Unix IPC server transmission
│ ├── ipc_handle.cpp # BREW_UTIL_* command distribution
│ ├── common_utils.c # notification / ptrace attach / common tools
│ ├── faulthandler.c # Signal and crash placement
│ ├── cpp_service.cpp # IP thread
│ ├── util_platform.c # Shared platform: firmware/version/module/read file
│ ├── util_language.c # System and Toolbox language analysis
│ ├── util_toolbox.cpp # Toolbox re-injection request
│ └── cheats/ # cheat field (C++ arrangement + parsing + C adaptation)
│       ├── CheatService / Repository / Applier
│       ├── ICheatParser + Factory (json/shn/mc4/xml)
│       ├── ShnExt adapter + C crypto/utils/flatten
│ └── sync/ Catalog + Mirror + HTTPS + ZIP installation
├── include/
│   ├── common_utils.h / ipc.hpp / pt.h / sfo.hpp / ...
│   ├── util_platform.h
│ └── cheats/ # cheat public/internal head
└── CMakeLists.txt # util.elf build
```
| Module | File | Dependency direction (who uses it) |
|------|------|-------------------|
| Lifecycle | `main.cpp` | None (top level) |
| IPC transport | `msg.cpp` | main thread creation |
| IPC commands | `ipc_handle.cpp` | IPC client thread call |
| Logging/notify | `common_utils.c` | Almost all |
| Platform | `util_platform.c` | cheats, can be reused by other businesses |
| Cheat sync | `cheats/sync/*` | IPC background tasks |
| IP poll | `cpp_service.cpp` | main start |
| System-language poll | `daemon_language.cpp` | daemon → util IPC push |
| Toolbox reinject | `util_toolbox.cpp` | util crash restart path |
| Cheats | `cheats/*` | msg IPC |

**Depends on direction**:
```text
main ──► IPC / cheats(init) / ip_thread
ipc_handle ──► CheatService / CheatSyncService / built-in service facades
CheatService ──► Repository / ParserFactory / Applier ──► util_platform + pt/mdbg/kernel
```
Cheat's process, firmware and file capabilities are provided by `util_platform`.

---

## 4. Threading model

| Thread | Creation location | Life cycle | Role |
|------|----------|----------|------|
| main | `main` | process | keep alive |
| IPC accept | `IPC_loop` | resident | accept Unix connection |
| IPC client | `ipc_client` (one per connection, detach) | Connection level | Read `ez::wire::FrameHeader` + variable length payload → `handle_ipc` |
| IP poll | `start_ip_thread` | Resident | Refresh local IP string |
| Cheat sync | `CheatSyncService::start` | Single task | HTTPS download, decompression and installation catalog |

Fault: `faulthandler` triggers `cleanup` → cleanup → `exit`.

---

## 5. IPC protocol and command distribution

### 5.1 Message

See definitions in `source/include/ez/ipc_wire.hpp` and `source/include/msg.hpp`:
```text
24B FrameHeader ('ONIP', version=1, Channel::DaemonRpc, command, request_id, status, payload_size)
+ payload_size variable length JSON payload in bytes (up to 16 MiB)
```
Server: `ipc_network_listen(UTIL_IPC_SOC)` → accept → Verification 24B `FrameHeader` and `request_id` → `handle_ipc(client, json, cmd)` → `reply(error, out_var)` (the same `request_id` is returned).

### 5.2 util command table (`BREW_UTIL_*`)

| Command | Function | Internal destination |
|------|------|----------|
| `TEST_CONNECTION` | util availability detection | IPC reply |
| `DAEMON_PID` | Return util pid | `getpid` |
| `UNUSED_FTP_TOGGLE` / `UNUSED_FTP_STATUS` / `UNUSED_FTP_RECOVER` | Only keep old IPC values | Do not process |
| `UNUSED_SHADOWMOUNT_TOGGLE` / `UNUSED_SHADOWMOUNT_STATUS` | Only keep the old IPC value | Do not process |
| `UNUSED_DPI_TOGGLE` / `UNUSED_DPI_STATUS` | Only keep old IPC values | Do not process |
| `SET_SYSTEM_LANG` | Push system language changes (daemon polling) | util refresh SCE language and notification language |
| `GET_GAME_VER` | Game version string | param.json / param.sfo (implemented in msg) |
| `GET_GAME_CHEAT` | Return cheat list JSON directly through variable length IPC | `CheatService::serialize_list` |
| `TOGGLE_CHEAT` | Switch a cheat finger | `CheatService::toggle` |
| `DOWNLOAD_CHEATS` | Backend HTTPS ZIP download → directed decompression → flatten | `CheatSyncService` + existing flatten |
| `CHEAT_SYNC_STATUS` | Last/ongoing sync snapshot | `CheatSyncService::status` |
| `CANCEL_CHEAT_SYNC` | Request to cancel the specified synchronization task | `CheatSyncService::cancel` |
| `LAUNCH_PAYLOAD` | Load payload `.elf` | `load_payload` → `ez_payload_load` (keep existing instance if valid PID already exists; new instance only uses private 9020 and requires exact PID) |
| `BREW_KILL_DAEMON` / `BREW_RELOAD_SETTINGS` | end util / reload ini | main side status |

The following stable ABI commands return errors and have no side effects:

- `UNUSED_KLOG`, `UNUSED_DPI_TOGGLE`, `UNUSED_DPI_STATUS`, `UNUSED_SHELLUI_ON_STANDBY`
- `UNUSED_RELOAD_CHEATS`, `UNUSED_DOWNLOAD_KSTUFF`
- `UNUSED_LEGACY_CMD_SERVER`
- `UNUSED_LEGACY_SERVICE_SCAN`, `UNUSED_LEGACY_SERVICE_TOGGLE`
- `LAUNCH_ELFLDR`

### 5.3 cheat IPC timing (ShellUI → Game)
```text
ShellUI
  │ GET_GAME_VER(tid)
  ▼
util handleIPC ──► param.json / sfo ──► version string
  │
  │ GET_GAME_CHEAT(mode, tid, version, [pid, appid, process, generation])
  ▼
CheatService::serialize_list
  │  Browse: title/version; Runtime: title/version/process + source identity
│ load + parse → serialize JSON in memory and return it directly through variable length IPC
  ▼
ShellUI directly parses response JSON; only Runtime response can be switched
  │
  │ TOGGLE_CHEAT(session_id, cheat_key, enabled)
  ▼
cheat_service_toggle
│ Verify session_id, stable CheatKey and file signature → ez_toggle_cheat
  ▼
cheat_engine_runtime
  │  util_find_module → base
  │  remote_ops(fw)：mdbg | kdirect
  ▼
Target game process memory
```
---

## 6. Internal logic of each subsystem

### 6.1 `common_utils` / Log

- **`EzHEN_log`**: format → append `\n` → `printf` + `klog_printf` + append log file.
- **`notify`**: System notification bubble.
- **`pt_attach_proc` / `pt_detach_proc`**: `ptrace` after elevating authid (for code cave mmap).
- Others: HTTP initialization encapsulation statement, `download` related statement, etc.

All module logs are unified into `EzHEN_log`.

### 6.2 `util_platform` (shared platform)

| API | Behavior Summary |
|-----|----------|
| `util_system_fw_major` | `sceKernelGetProsperoSystemSwVersion` → `version >> 16` |
| `util_file_read_alloc` | Read the entire file into the heap (with max size) |
| `util_resolve_game_version` | Scan appmeta's param.json / param.sfo |
| `util_get_running_bigapp` | BigApp appid + process table matching + version resolution |
| `util_find_module` | dynlib list match (filename/libname/basename) → eboot image base address fallback on failure |
| `util_find_module_in_app` | Scan the process by appid and then `util_find_module` |

**Difference in firmware number from hijacker**: hijacker `getSystemSwVersion()` uses `kern.sdk_version` to make the offset table; golden finger gate control uses Prospero major. The two have different uses and cannot be mixed.

### 6.5 IP/Toolbox reinject

- **`start_ip_thread`** (`cpp_service.cpp`): Maintain global IP string for use by notify copywriters.
- **`toolbox_reinject` / `enable_toolbox`** (`util_toolbox.cpp`): Request injection via crit daemon after util crash/repull; rest recovery not in util.

### 6.6 Cheats (C++: `ez::cheats`)

Arrangement and format parsing are all in C++ (Facade/Strategy/Factory); ShnExt crypto is adjusted to C via Adapter. See [cheats_cpp.md](cheats_cpp.md) for details.
```text
┌──────────────────────────────────────────────┐
│ CheatService Facade + mutex + hot reload status │
└───────────────────┬──────────────────────────┘
        ┌───────────┼──────────────┐
        ▼           ▼              ▼
 CheatRepository  CheatApplier   Flatten
Path/signature/load toggle patch repository installation
        │           │
        ▼           ▼
 CheatParserFactory  IMemoryBackend
  json/shn/mc4/xml   Mdbg | Kdirect
  ShnExt → C adapter (Factory by FW)
        │           │
        └─────┬─────┘
              ▼
       util_platform + pt/mdbg/kernel
```
#### Path and format
```text
/data/EzHEN/cheats/<TITLE_ID>_<VERSION>[_<PROCESS>][_<SOURCE_ID>].{json,shn,mc4,ShnExt}
/data/EzHEN/cheats/<TITLE_ID>_<VERSION>.xml
/data/EzHEN/cheats/<TITLE_ID>.xml
```
Both `PROCESS` and the 8-digit hexadecimal `SOURCE_ID` can be omitted. Illusion XML can preserve the upstream `<TITLE_ID>.xml` file name, or use the local `<TITLE_ID>_<VERSION>.xml` name with a version; still matches the current game by `TitleID` and `AppVer` within the XML when loading. `SOURCE_ID` only identifies the physical source. Synchronous installation copies the catalog's `json/`, `shn/`, and `mc4/` files to the directory according to their original names. Repository returns all compatible sources, and process-limited sources only match the corresponding process.
Display sorting uses `json` → `shn` → `mc4` → `ShnExt` → `xml`, without choosing between independent sources. Illusion XML is installed manually, and download synchronization still only processes JSON/SHN/MC4 files of the catalog; XML supports direct address types and `mask` / `mask_jump32` signature types: `mask` uniquely matches within the readable module scope, and `mask_jump32`’s source signature and code hole target uniquely match within the executable scope, and the two write scopes must also remain executable. When closed, the bytes captured before enabling are restored, and overwriting is refused if memory changes are detected.

#### Hot reload

`cheat_service` caches path + size + inode + mtime + ctime for each origin. When the source collection or signature changes, enabled items are first disabled, then reloaded as a whole and the global ID mapping is rebuilt.

#### Toggle write memory order (`cheat_engine_runtime`)
```text
1. util_system_fw_major → select backend (<0x840 mdbg, otherwise kdirect)
2. util_find_module(module_name) → fall back to util_find_module_in_app
3. Detect PS2 simulation module; base = sections[0].vaddr
4. Master Code / MC dependent offset correction (optional)
5. Pre-check the final address of each patch and register the runtime occupancy with `max(on_len, off_len)`; if it overlaps with other enabled cheats, the entire patch will be rejected
6. For each patch:
     addr = absolute|ps2 ? offset : base+offset
snapshot → write on/off → readback verify; in case of subsequent failure, the patch will be rolled back in reverse order
If it fails, code_cave: pt_attach → pt_mmap page → mprotect → write again
7. Update entry.enabled / last_applied_pid
```
#### Download flatten

Online `DOWNLOAD_CHEATS` goes `ez::cheats::sync`: Catalog (repository identity) + Mirror (github/cnb.cool) to generate archive URL, use HTTPS to download the ZIP to the temporary directory, miniz only extracts the `flattenRoots` declared by the catalog (HEN collection is `cheats/`), and then `json/`, `shn/`, `mc4/` Copy the top-level file to `/data/EzHEN/cheats/` according to its original name, and clean up the temporary files after completion. `[cheats] mirror=auto|github|cnb`; For `auto`, cnb.cool is used for Simplified Chinese, and GitHub is used for other regions. The progress is returned to Toolbox via `CHEAT_SYNC_STATUS.progress`.

---

## 7. External libraries/binary dependencies

| Dependencies | Usage |
|------|------|
| libhijacker | Kernel primitives, offsets (shellcore / injection path) |
| libez_elfldr | ptrace/mmap injection primitive; built-in 9020 loader reuses its spawn/read implementation |
| keystone | ShnExt assembly (`third_party/keystone/`); C++ runtime provided by PS5 SDK |
| cJSON | IPC and configuration payload JSON parsing |
| AES/base64 third_party | MC4 / ShnExt decryption |
| miniz/sha256 | ShnExt decompression and key derivation |
| libcurl / OpenSSL | cheat catalog HTTPS download and certificate verification |

---

## 8. Configuration and runtime data

| Path | Purpose |
|------|------|
| `/data/EzHEN/config.ini` | toolbox and daemon configuration |
| `/data/EzHEN/cheats/` | cheat flat file |
| `/data/EzHEN/cheats_staging/` | Download and decompress the temporary area |
| `/user/data/EzHEN/<tid>_cheats` | ShellUI consumption list JSON |
| `/data/EzHEN/EzHEN_util_daemon.log` | Run log |
| `EZ_FLAG_UTIL_BOOTED` | util Whether the cold start has been completed (typed ready flag) |

`LoadSettings` reads the unified `config.ini` schema (`ez::Settings`), using default values for missing keys.

---

## 9. Source code navigation quick check

| Want to change... | Read first |
|--------|------|
| Start and stop daemon process / main loop | `source/util/source/main.cpp` |
| New IPC commands | `source/include/msg.hpp` + `source/util/source/msg.cpp` |
| Cheats list/switch | `cheats/cheat_service.cpp` → `cheat_applier.cpp` |
| New cheat format | `ICheatParser` + `CheatParserFactory::createByFormat` |
| Write memory strategy | `i_memory_backend.hpp` / `memory_backends.cpp` |
| version/module/firmware | `util_platform.c` |
| IP thread | `cpp_service.cpp` |
| Download/zip | `cheats/sync/http_transport_ps5.cpp` / `zip_archive.cpp` |
| Log | `common_utils.c` → `EzHEN_log` |

---

## 10. Design constraints (should be adhered to during implementation)

1. **Business enters util, not critical daemon** (stability boundary).
2. **Platform capabilities are placed in `util_platform`** to avoid duplicating the process/firmware logic in the function directory.
3. **Log unification `EzHEN_log`** (klog is only used as the bottom sink, not the second set of business logger).
4. **Cheap finger path flat, no txt index, no extension subdirectory**.
5. **Higher firmware writes memory first kdirect** to avoid unnecessary `PT_ATTACH` to stop the process; code cave can still perform short-term ptrace mmap.
6. **C++ units do not include NineS `freebsd-helper`** (conflicts with SDK header); module information is aligned with `util_module_info_t` ABI.
