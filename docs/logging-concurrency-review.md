# Shell UI log concurrent write review

Scope of review: Log-related parts of uncommitted changes in the `dev` branch workspace.

| Documentation | Changes |
|------|------|
| `source/libez_platform/source/log.c` | Added `flock` side car lock, recheck before rotation |
| `source/libez_platform/include/ez/log.h` | Documentation supplements multi-process sharing convention |
| `source/libez_elfldr/include/ez/elfldr_log.h` | `printf`+`klog` is changed to `LOG_*` |
| `source/shellui/src/prx.cpp` | Added `ez_log_configure` / `ez_log_configure_crash` |

---

## 1. Current concurrency control mechanism

### 1.1 List of facts

| Mechanism | Location | Coverage |
|------|------|----------|
| `pthread_mutex_t g_lock` | `log.c:33` | **All threads in the process**; covering `klog` / `stdout` / three sink files |
| `O_APPEND` open descriptor | `log.c:120` `open(..., O_WRONLY\|O_CREAT\|O_APPEND, 0777)` | **Cross-process**, only guarantees the atomicity of a single `write()` append |
| `flock(LOCK_EX)` Side car lock | `log.c:147` `rotate_lock_acquire_locked()` | **Cross-process**, **Only cover rotation** (rename chain), not write overwrite |
| Recheck before rotation | `log.c:227-232` | `refresh_file_locked()` + `fstat` review after lock removal to avoid repeated rotation after the peer has already rotated |
| Descriptor follow | `log.c:169` `refresh_file_locked()` | Compare `fstat(fd)` and `stat(path)`’s `st_dev`/`st_ino` before each write, restart if there is a mismatch |

**Conclusion: The write path is not mutually exclusive across processes, and the only guarantee is the atomic append semantics of `O_APPEND` + a single `write()`. The lock only protects rotation. **

### 1.2 Actual writer (after this change)

The number of writers of `/data/EzHEN/EzHEN.log` has been increased from 2 to 3:

- `daemon` — `daemon/source/main.cpp:257`, tag `EzHEN`, resident and multi-threaded
- `ShellUI` — `shellui/src/prx.cpp:740`, tag `ShellUI`, **newly added this time**; `run_keep_alive()` is resident, and is fully concurrent with the daemon
- `bootstrapper` — `bootstrapper/source/main.cpp:35,56`, tag `Bootstrapper`, short-lived during startup period

Superimposed on the changes to `elfldr_log.h`, the error output of `libez_elfldr` (`LOG_PUTS`/`LOG_PERROR`/`LOG_PT_PERROR`) now also goes into the file sink, and these libraries are linked into `util`, `bootstrapper`, `libNineS`. The concurrent writers in steady state are two resident processes **daemon + ShellUI**.

The `util` process takes an independent path `/data/EzHEN/EzHEN_util_daemon.log` and does not participate in sharing.

### 1.3 Platform feasibility (tested)

- `flock` is actually available on PS5: SDK `target/lib/libkernel.so` and `libkernel_sys.so` both export `T flock`.
- `target/include/fcntl.h:322` declares `int flock(int, int)`, `LOCK_EX`/`LOCK_UN` available under `__BSD_VISIBLE` - the comment "FreeBSD exposed via `<fcntl.h>`" in `log.c` holds true for this SDK.
- mtime (10:58:59) of `build/libez_platform/CMakeFiles/ez_platform.dir/source/log.c.o` is later than `log.c` (10:51:59), `nm -u` shows `U flock`, all ELF relinks are completed at 10:59 - ** Changes to compileable, linkable, non-null implementation. **

---

## 2. Actual measurement and assessment of concurrency risks

Compile `log.c` directly on the host machine and do multi-process stress testing (each process calls `ez_log_configure` separately, consistent with the real process model):

| Scenario | Result |
|------|------|
| 4 processes × 400 items × ~90B, no rotation | 1600/1600 rows, **0 rips, 0 repeats** |
| 4 processes × 400 items × ~90B, cap 512B (high-frequency rotation) | 0 tear, 0 duplication (misses are recorded as normal elimination in rotation) |
| 6 processes × 500 entries × ~4KB, no rotation | 3000/3000 lines, **0 tears, 0 duplications**, 500 entries for each process |

### 2.1 Log loss

**No loss observed. ** The sidecar lock correctly serializes the rename chain, and `refresh_file_locked()` ensures that the pre-write descriptor always points to the current live file, so renamed backups are not continuously written.

The only **theoretical misalignment window** (non-lost): there is no lock between `rotate_lock_release_locked()` (`log.c:233`) and the actual `write()` (`log.c:246`). If the peer happens to complete a rotation within this window, the records of this process will fall into the backup file that has just been renamed `.1`/`.2` - the records are still on the disk, but not in the "current log". The window is a few instructions, and the probability is extremely low.

### 2.2 Content interleaving

**The only staggering vector is short write retries. ** `write_file_locked()` (`log.c:244-256`) loops to continue writing when `write()` returns a partial length:
```c
size_t off = 0;
while (off < len) {
  const ssize_t w = write(g_fd, msg + off, len - off);
  ...
  off += (size_t)w;
}
```
`O_APPEND` only guarantees the atomicity of a **single** `write()`. The second `write()` will be appended to the end of the current file - if the peer inserts a record at this moment, the record will be cut in half and sandwiched on both sides of the peer record. `LOG_MSG_MAX` is 4096 bytes. In the stress test, 3000 consecutive 4KB records did not trigger short writes (far lower than the atomic write limit on UFS/ZFS), so the actual risk is very low, but the code itself does not eliminate it**.

### 2.3 File corruption

**Structurally impossible. ** All writes are `O_APPEND` appends, no truncate, no in-place rewrite; rotation uses `rename` (atomic operation in the same directory). The three processes share the same path string, the side car lock path is consistent, and the lock semantics are valid. The worst-case scenario is a misplaced or torn record, not file-level damage.

### 2.4 Other confirmed issues

| # | Problem | Severity | Location |
|---|------|--------|------|
| A | **Blocking `flock` acquired while holding `g_lock`. ** `rotate_if_needed_locked()` is called within `g_lock` by `write_file_locked()`, while `flock(LOCK_EX)` is blocking. If the lock peer is `SIGSTOP` or stuck on slow storage, the process **logs of all threads** will stop (not deadlock - the kernel will release the lock when fd is closed - but it will cause a process-level pause). The comment on `ez_log_emergency` explicitly circumvents the lock on the grounds of "avoiding deadlock", while the normal path instead introduces a blocking point. | Medium | `log.c:227` |
| B | **The crash log has no locks, no upper limit, and more writers. ** `EzHEN_crash.log` is written by four processes of daemon / util / ShellUI / bootstrapper, `ez_log_emergency()` is explicitly not locked, and the file is **never rotated** - an unbounded growth point on `/data`. | Medium | `log.c:394-415` |
| C | **ShellUI crash configured sink with no producers. ** The grep under `source/shellui/` cannot find `sigaction` / `faulthandler` / `ez_log_emergency`, and `ez_log_configure_crash()` of `prx.cpp:741` is currently a dead configuration (the signal handler of the daemon is in another process and cannot handle the crash of ShellUI). | Low | `prx.cpp:741` |
| D | **The descriptor is not set to `O_CLOEXEC`. ** There is no `O_CLOEXEC` in `g_fd`, `g_crash_fd` and `g_rotate_lock_fd` in `open()`, while `elfldr_spawn()` uses `rfork_thread(RFPROC \| RFCFDG \| RFMEM, ...)` immediately after `execve(SceSpZeroConf, ...)` (`elfldr.c:659,627`) - This is the only fork/exec path in the code base. A leaked lock descriptor may extend the lock's life cycle to unrelated child processes, and a leaked log descriptor will make the unlinked `.3` generation unable to be recycled. Narrow window, but zero repair cost. | Low | `log.c:120,154,337` |
| E | `ez_log_shutdown()` is never called in production code (only test calls), the descriptor and lock descriptor persist until the process exits. Harmless in itself, but means no actual coverage of the explicit release path. | Tips | `log.c:350` |

### 2.5 Items that have been verified and confirmed to have no problems

- `elfldr_log.h` maps `LOG_PUTS`/`LOG_PERROR`/`LOG_PT_PERROR` to `LOG_ERROR` (level 1), remaining visible at the default runtime level `INFO`(3) and any more restrictive settings; `LOG_PRINTF` → `LOG_INFO` but **no more call sites** (only macro definitions). The behavior change of the original "unconditional printf+klog" has no actual impact.
- `rotate_if_needed_locked()`'s `>=` recheck after lock acquisition is consistent with the entry's `<` early exit condition, and the logic is self-consistent.
- The buffer size (`LOG_PATH_MAX+8` / `+16`) of `lock_path()` / `rotated_path()` is sufficient.

---

## 3. Split by process vs production-level solution

### 3.1 Actual benefits of split

Splitting by process (`EzHEN.log` / `ShellUI.log` / `Bootstrapper.log`) **does eliminate all the concurrency issues listed in Section 1.1**:

- Single writer per file → The interleaving vector of 2.2 is completely gone (even short write retries are no longer an issue)
- No need to rotate locks across processes → The blocking point of 2.4-A and the lock descriptor leak of 2.4-D disappear together
- No more descriptor invalidations / inode comparison logic → `refresh_file_locked()` can be simplified

### 3.2 The cost of splitting

1. **Disrupt existing support processes. ** `docs/arch.md` §3.3 and `README.md` / `README_DETAILED.md` both define `EzHEN.log` as the "main log" and require users to attach it. When split into three, a bug report requires the user to collect three files - a real increase in workload.
2. **Multiple files do not automatically obtain global order. ** The current design asset is timestamp using `CLOCK_MONOTONIC` (`format_stamp()`, `log.c:262`), **comparable across processes**, and adding tag can distinguish the source. In other words, shared files already provide approximately global ordering for free; after taking them apart, you need to write an additional merge tool to rebuild what you already have.
3. N times disk usage and N times rotation churn (3 renames per rotation).

### 3.3 Recommended solution: keep a single file and reinforce three places

**Conclusion: Splitting by process is not recommended. ** The current design is already correct in terms of leading risks (content interleaving, file corruption) - stress test of 3000 4KB records with 0 tears. Splitting is "replacing a largely non-existent problem with a new one" while sacrificing support processes.

Reinforcement by priority:

1. **Let the write path "construct is atomic"** (eliminate 2.2, the most cost-effective)
   A record is sent to `write()` only once. When writing short, ** discard the remaining part and add a truncation mark ** instead of continuing to write in a loop - for the log that people can see, a truncated record is more usable than a torn record sandwiched with other people's records.
   If complete records must be retained, overwrite `flock` to the write itself, but only lock records whose `len` exceeds a certain threshold (such as 1KB) to avoid one syscall for each log.

2. **Change the rotation lock to non-blocking + limited backoff** (eliminate 2.4-A)
   `flock(fd, LOCK_EX | LOCK_NB)` adds bounded retry; if it cannot be obtained, skip this round of rotation (the next batch of records will naturally be triggered again). Never wait indefinitely while holding `g_lock`.

3. **Crash log plus rotation or cap** (eliminates 2.4-B)
   `EzHEN_crash.log` is currently the only file that grows unbounded, and the number of writers has changed from 3 to 4. Either reuse the same rotation strategy, or record the initial size in `ez_log_configure_crash` and set a hard cap.

4. **Low-cost improvements (recommended to be done together)**
   - Add PID to the record header: `[stamp] [tag/pid] LEVEL:` - can be directly attributed when interleaving multiple processes, with almost zero overhead.
   - Added `O_CLOEXEC` to `open()` in three places.
   - `prx.cpp:741` Either register faulthandler for ShellUI or delete this dead configuration (see 2.4-C).

### 3.4 If it must be split in the future

It is recommended to **mix** rather than completely dismantle: only dismantle the noisy ShellUI to `EzHEN_shellui.log`, and the daemon and bootstrapper continue to share `EzHEN.log`. This not only isolates the most likely sources of noise, but also maintains the support process of "users only need to attach a master log".

**Not recommended** daemon single writer + IPC forwarding: bootstrapper writes logs before the daemon starts, and ShellUI runs in the game process, IPC availability cannot be guaranteed - it will introduce a much more serious loss path than now.

---
## 4. Repair records

Implemented as recommended in 3.3, without changing the log format (record header remains `[stamp] [tag] LEVEL:`).

| Documentation | Changes |
|------|------|
| `log.c` | `write_file_locked()` is changed to **write()`** once for each record, the short write is no longer rewritten in a loop, and only a newline is added to ensure the line boundary (elimination 2.2) |
| `log.c` | `rotate_lock_acquire_locked()` → `rotate_lock_try_locked()`, `LOCK_EX \| LOCK_NB`; returns tristate `HELD`/`BUSY`/`UNAVAILABLE`. When `BUSY`, skip this round of rotation (eliminating the blocking point of 2.4-A). If it is still busy for 8 consecutive times, it will be judged that the peer is stuck, and it will degenerate into lock-free rotation to avoid unbounded growth of files |
| `log.c` | Added `rotate_crash_if_oversized_locked()`: If the crash log exceeds 1 MiB when `ez_log_configure_crash()` is moved to `.1` (eliminates 2.4-B) |
| `log.c` / `log.h` | Three `open()` supplements `O_CLOEXEC`; add `EZ_LOG_DEFAULT_CRASH_MAX_BYTES` (eliminate 2.4-D) |
| `prx.cpp` | Remove the invalid `ez_log_configure_crash()` and change it to a comment to explain that ShellUI has not registered a fault handler, and whether to add it or not is an independent decision (elimination 2.4-C) |
| `test_platform_log.c` | Added `log.crash_sink_caps_oversized`; `cleanup_log_files()` will also clean up `.1` |
| `log.h` | `EZ_LOG_DEFAULT_MAX_BYTES` 256 KiB → **768 KiB**, that is, the total retention amount of a single process 1 MiB → **3 MiB** |
| `settings` / `log_settings` / `toolbox` | Added `[logging] max_bytes`: the upper limit is no longer hard-coded and can be adjusted by the "Maximum log file size" selection box in `config.ini` or Toolbox (four levels of 256 KiB / 768 KiB / 2 MiB / 8 MiB). The parsing accepts the `k`/`m` suffix and is clamped to 64 KiB–64 MiB; `ez::apply_log_settings` is applied uniformly, and the three call points of daemon / util / ShellUI automatically take effect |
| `arch.md` | §3.3 Runtime paths synchronized with libez_platform description for new concurrency semantics |

**Not done**: Record header plus PID. Tag can already distinguish processes, but PID can only distinguish "the same process is injected repeatedly", and the income is not enough to change the format visible to the user.

### Verify

- **Host single test**: `test_platform_log_suite` passed on 17/17 (including new use cases).
- **Multi-process stress test** (rerun after modification): small record 4 processes × 400 records, large record 6 processes × 500 records × 4KB, covering the cap default / 4KiB / 512B - all **0 tears, 0 duplications**.
- **Actual measurement of retention amount**: A single process continuously writes 60,000 records (about 80 B/record), and retains 39,306 records (from record #20694), which is about 39,000 historical records under a 3 MiB budget; before the change, the upper limit of 256 KiB can only retain 11,714 records.
- **PS5 target build**: `PS5_PAYLOAD_SDK=/Users/chenpy/sdk/ps5-payload-sdk LLVM_CONFIG=/opt/homebrew/opt/llvm@18/bin/llvm-config ninja -C build` All 140/140 passed, all ELF relinks were successful.
> Note: The local `LLVM_CONFIG` needs to point to **llvm@18**. Homebrew's default llvm 23 will fail to build due to `-Werror` triggered by `-Wdeprecated-literal-operator` (`libhijacker/include/util.hpp:228`) and `-Wc2y-extensions` (`__COUNTER__` of `freebsd-helper.h`) - both of which are existing code problems and have nothing to do with this change.

---

## Attachment: Repeat stress test

`stress.c` / `stress2.c` / `stress3.c` under `/tmp/ez-log-stress/` are directly linked to `libez_platform/source/log.c`, and multiple processes have their own `ez_log_configure` on the same path to verify line integrity, duplication and write distribution of each process.
