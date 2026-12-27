/* Copyright (C) 2026 EzHEN
 * ShadowMountPlus is a standalone payload, not an EzHEN plugin. Its mounts
 * must be released by its own SIGTERM handler before the EzHEN stack exits.
 */
#include "shadowmountplus_runtime.hpp"
#include "daemon_ops.hpp"

#include "ez_cjson.hpp"

#include <elfldr_remote.h>
#include <ez/log.h>
#include <ez/proc_query.h>
#include <ez/ready.h>
#include <ez/runtime_bins.h>

#include <arpa/inet.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <mutex>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <string>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <sys/user.h>
#include <thread>
#include <unistd.h>

extern "C" int sceKernelMprotect(void *addr, size_t len, int prot);

namespace ez::daemon::shadowmountplus {
namespace {

constexpr char kProcessName[] = "shadowmountplus.elf";
constexpr char kConfigPath[] = "/data/shadowmount/config.ini";
constexpr int kStopWaitMs = 60000;
enum class State { Stopped, Starting, Ready, RunningNoApi, Stopping, Error };

std::mutex g_mutex;
State g_state = State::Stopped;
pid_t g_pid = -1;
uint64_t g_generation = 0;
bool g_busy = false;
bool g_probe_in_flight = false;
bool g_launch_uncertain = false;
const char *g_detail = "";

const char *state_name(State state) {
  switch (state) {
  case State::Stopped: return "stopped";
  case State::Starting: return "starting";
  case State::Ready: return "ready";
  case State::RunningNoApi: return "running_no_api";
  case State::Stopping: return "stopping";
  case State::Error: return "error";
  }
  return "error";
}

struct ApiConfig {
  std::string address = "127.0.0.1";
  int port = 10101;
  bool enabled = true;
  bool lan = true;
};

ApiConfig read_api_config() {
  ApiConfig cfg;
  FILE *file = fopen(kConfigPath, "r");
  if (!file) return cfg;
  char line[256];
  bool in_config = false;
  bool in_api = false;
  while (fgets(line, sizeof(line), file)) {
    char *key = line;
    while (*key == ' ' || *key == '\t') ++key;
    if (*key == '[') {
      in_config = strncmp(key, "[config]", 8) == 0;
      in_api = strncmp(key, "[api]", 5) == 0;
      continue;
    }
    if ((!in_config && !in_api) || *key == '#' || *key == ';') continue;
    char *value = strchr(key, '=');
    if (!value) continue;
    *value++ = '\0';
    for (char *end = key + strlen(key); end > key &&
         (end[-1] == ' ' || end[-1] == '\t'); --end) end[-1] = '\0';
    while (*value == ' ' || *value == '\t') ++value;
    value[strcspn(value, "\r\n#;")] = '\0';
    for (char *end = value + strlen(value); end > value &&
         (end[-1] == ' ' || end[-1] == '\t'); --end) end[-1] = '\0';
    const char *enabled_key = in_api ? "enabled" : "api_enabled";
    const char *port_key = in_api ? "port" : "api_port";
    const char *address_key = in_api ? "bind_address" : "api_bind_address";
    if (strcmp(key, enabled_key) == 0)
      cfg.enabled = strcmp(value, "0") != 0 && strcmp(value, "off") != 0 &&
                    strcmp(value, "false") != 0;
    else if (strcmp(key, port_key) == 0) {
      const int port = atoi(value);
      if (port > 0 && port <= 65535) cfg.port = port;
    } else if (strcmp(key, address_key) == 0 && *value &&
               strlen(value) < 64) {
      cfg.lan = strcmp(value, "127.0.0.1") != 0;
      if (strcmp(value, "0.0.0.0") != 0) cfg.address = value;
    }
  }
  fclose(file);
  return cfg;
}

// The daemon talks only to the local ShadowMountPlus listener. No LAN request
// is accepted from a ShellUI control, and replies are bounded to 64 KiB.
bool api_post(const char *route, const char *json, std::string &body) {
  const ApiConfig cfg = read_api_config();
  if (!cfg.enabled) return false;
  in_addr ip{};
  if (inet_pton(AF_INET, cfg.address.c_str(), &ip) != 1) return false;
  const int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return false;
#ifdef SO_NOSIGPIPE
  const int no_sigpipe = 1;
  (void)setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &no_sigpipe,
                   sizeof(no_sigpipe));
#endif
  bool ok = false;
  do {
    const int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) break;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr = ip;
    addr.sin_port = htons(static_cast<uint16_t>(cfg.port));
    if (connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0 &&
        errno != EINPROGRESS) break;
    pollfd pfd{fd, POLLOUT, 0};
    if (poll(&pfd, 1, 350) <= 0) break;
    int error = 0;
    socklen_t error_size = sizeof(error);
    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &error_size) != 0 || error)
      break;
    if (fcntl(fd, F_SETFL, flags) < 0) break;
    timeval timeout{0, 350000};
    (void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    (void)setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    const std::string request =
        "POST " + std::string(route) + " HTTP/1.1\r\nHost: " + cfg.address +
        "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: " +
        std::to_string(strlen(json)) + "\r\n\r\n" + json;
    size_t sent = 0;
    while (sent < request.size()) {
      const ssize_t n = send(fd, request.data() + sent,
                             request.size() - sent, MSG_NOSIGNAL);
      if (n <= 0) break;
      sent += static_cast<size_t>(n);
    }
    if (sent != request.size()) break;
    std::string response;
    char chunk[2048];
    for (;;) {
      const ssize_t n = recv(fd, chunk, sizeof(chunk), 0);
      if (n <= 0) break;
      if (response.size() + static_cast<size_t>(n) > 65536) break;
      response.append(chunk, static_cast<size_t>(n));
    }
    if (response.rfind("HTTP/1.1 200", 0) != 0 &&
        response.rfind("HTTP/1.0 200", 0) != 0) break;
    const size_t separator = response.find("\r\n\r\n");
    if (separator == std::string::npos) break;
    body = response.substr(separator + 4);
    ez_cjson::Root parsed(body);
    ok = parsed && cJSON_IsObject(parsed.get()) &&
         ez_cjson::int_item(parsed.get(), "status", -1) == 0;
  } while (false);
  close(fd);
  return ok;
}

bool api_ready() {
  std::string body;
  if (!api_post("/api/v1/version", "{}", body)) return false;
  ez_cjson::Root parsed(body);
  return parsed && ez_cjson::int_item(parsed.get(), "api_version", 0) == 1 &&
         ez_cjson::string_item(parsed.get(), "shadowmount_version") != nullptr;
}

// Unlike ez_find_pid, distinguish "not found" from a failed enumeration. A
// failed query must never authorize launching a possible duplicate instance.
pid_t running_pid() {
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
  size_t size = 0;
  if (sysctl(mib, 4, nullptr, &size, nullptr, 0) != 0) return -1;
  if (size == 0) return 0;
  void *memory = malloc(size);
  if (!memory) return -1;
  if (sysctl(mib, 4, memory, &size, nullptr, 0) != 0) {
    free(memory);
    return -1;
  }
  pid_t found = 0;
  for (char *cursor = static_cast<char *>(memory),
            *end = cursor + size; cursor < end;) {
    if (static_cast<size_t>(end - cursor) < sizeof(int)) {
      found = -1;
      break;
    }
    int record_size = 0;
    memcpy(&record_size, cursor, sizeof(record_size));
    constexpr size_t kPidOffset = offsetof(kinfo_proc, ki_pid);
    constexpr size_t kCommOffset = offsetof(kinfo_proc, ki_comm);
    constexpr size_t kThreadOffset = offsetof(kinfo_proc, ki_tdname);
    if (record_size <= 0 ||
        static_cast<size_t>(record_size) > static_cast<size_t>(end - cursor) ||
        static_cast<size_t>(record_size) <= kThreadOffset ||
        static_cast<size_t>(record_size) < kPidOffset + sizeof(pid_t)) {
      found = -1;
      break;
    }
    pid_t pid = 0;
    memcpy(&pid, cursor + kPidOffset, sizeof(pid));
    char comm[32]{};
    char thread[32]{};
    if (static_cast<size_t>(record_size) > kCommOffset) {
      const size_t bytes = std::min(sizeof(comm) - 1,
                                    static_cast<size_t>(record_size) - kCommOffset);
      memcpy(comm, cursor + kCommOffset, bytes);
    }
    const size_t thread_bytes = std::min(sizeof(thread) - 1,
                                        static_cast<size_t>(record_size) - kThreadOffset);
    memcpy(thread, cursor + kThreadOffset, thread_bytes);
    cursor += record_size;
    if (strcmp(comm, kProcessName) == 0 ||
        strcmp(thread, kProcessName) == 0 ||
        strcmp(thread, "shadowmountplus") == 0) {
      found = pid;
      break;
    }
  }
  free(memory);
  return found;
}

void set_state(State state, pid_t pid, const char *detail = "") {
  std::lock_guard lock(g_mutex);
  g_state = state;
  g_pid = pid;
  g_generation = pid > 1 ? ez_proc_generation(pid) : 0;
  g_detail = detail;
}

bool same_process(pid_t pid, uint64_t generation) {
  return pid > 1 && running_pid() == pid && ez_proc_is_alive(pid) &&
         (generation == 0 || ez_proc_generation(pid) == generation);
}

void finish_worker() {
  std::lock_guard lock(g_mutex);
  g_busy = false;
}

void start_worker() {
  if (g_stack_shutting_down.load(std::memory_order_acquire)) {
    set_state(State::Stopped, -1);
    finish_worker();
    return;
  }
  char probe[100]{};
  if (!ez_ready_wait(EZ_READY_KSTUFF, 0, 0) ||
      sceKernelMprotect(probe, sizeof(probe), 0x7) != 0) {
    set_state(State::Error, -1, "kstuff-ng is not active");
    finish_worker();
    return;
  }
  pid_t pid = running_pid();
  if (pid < 0) {
    set_state(State::Error, -1, "process enumeration failed");
    finish_worker();
    return;
  }
  if (pid == 0) {
    char path[256]{};
    if (!ez_runtime_bin_verify(EZ_RUNTIME_BIN_SHADOWMOUNTPLUS, path,
                               sizeof(path))) {
      set_state(State::Error, -1, "verified ShadowMountPlus ELF is missing");
      finish_worker();
      return;
    }
    if (!elfldr_remote_ez_available()) {
      if (!elfldr_remote_available()) {
        set_state(State::Error, -1, "no runtime ELF loader is available");
        finish_worker();
        return;
      }
    }
    // Recheck directly before launch: a manually injected instance may have
    // appeared while the ELF and loader were being verified.
    pid = running_pid();
    if (pid < 0) {
      set_state(State::Error, -1, "process enumeration failed");
      finish_worker();
      return;
    }
    if (g_stack_shutting_down.load(std::memory_order_acquire)) {
      set_state(State::Stopped, -1);
      finish_worker();
      return;
    }
    if (pid == 0) {
      std::lock_guard lock(g_mutex);
      g_launch_uncertain = true;
    }
    if (pid == 0 && elfldr_remote_ez_available()) {
      pid = elfldr_remote_ez_launch_file_get_pid(path, nullptr);
    } else if (pid == 0) {
      uint8_t *elf = nullptr;
      size_t size = 0;
      const bool loaded = ez_runtime_bin_load(EZ_RUNTIME_BIN_SHADOWMOUNTPLUS,
                                              &elf, &size);
      const bool sent = loaded && elfldr_remote_send_bytes_to(
                                      ELFLDR_REMOTE_PORT, elf, size);
      free(elf);
      if (sent) {
        for (int waited = 0; waited < 5000 && pid == 0; waited += 100) {
          usleep(100000);
          pid = running_pid();
        }
      }
    }
    if (pid <= 1) {
      set_state(State::Error, -1,
                "launch outcome unknown; refusing another launch");
      finish_worker();
      return;
    }
    {
      std::lock_guard lock(g_mutex);
      g_launch_uncertain = false;
    }
  }
  set_state(State::RunningNoApi, pid, "waiting for ShadowMountPlus API");
  for (int waited = 0; waited < 20000; waited += 500) {
    if (!ez_proc_is_alive(pid)) {
      set_state(State::Error, -1, "ShadowMountPlus exited during startup");
      finish_worker();
      return;
    }
    if (api_ready()) {
      set_state(State::Ready, pid);
      finish_worker();
      return;
    }
    usleep(500000);
  }
  set_state(State::RunningNoApi, pid, "API unavailable; check ShadowMountPlus configuration");
  finish_worker();
}

void stop_worker(pid_t pid, uint64_t generation) {
  if (!same_process(pid, generation)) {
    set_state(State::Error, pid, "process identity changed; no signal sent");
    finish_worker();
    return;
  }
  if (kill(pid, SIGTERM) != 0 && errno != ESRCH) {
    set_state(State::Error, pid, "could not request graceful stop");
    finish_worker();
    return;
  }
  for (int waited = 0; waited < kStopWaitMs; waited += 250) {
    if (!same_process(pid, generation)) {
      set_state(State::Stopped, -1);
      finish_worker();
      return;
    }
    usleep(250000);
  }
  set_state(State::Error, pid, "graceful stop timed out; process was not killed");
  finish_worker();
}

} // namespace

std::string status() {
  const pid_t found = running_pid();
  State state;
  pid_t pid;
  const char *detail;
  {
    std::lock_guard lock(g_mutex);
    if (found > 1 && !g_busy && (g_state == State::Stopped || g_state == State::Error)) {
      g_state = State::RunningNoApi;
      g_pid = found;
      g_generation = ez_proc_generation(found);
      g_detail = "existing instance detected";
      g_launch_uncertain = false;
    } else if (found == 0 && !g_busy &&
               (g_state == State::Ready || g_state == State::RunningNoApi)) {
      g_state = State::Stopped;
      g_pid = -1;
      g_detail = "";
    }
    state = g_state;
    pid = g_pid;
    detail = g_detail;
    if (found > 1 && state == State::RunningNoApi && !g_busy &&
        !g_probe_in_flight) {
      g_probe_in_flight = true;
      const uint64_t generation = ez_proc_generation(found);
      std::thread([found, generation] {
        const bool ready = api_ready();
        std::lock_guard probe_lock(g_mutex);
        if (ready && same_process(found, generation) &&
            g_state == State::RunningNoApi && !g_busy) {
          g_state = State::Ready;
          g_detail = "";
        }
        g_probe_in_flight = false;
      }).detach();
    }
  }
  const ApiConfig cfg = read_api_config();
  char output[512];
  snprintf(output, sizeof(output),
           "{\"state\":\"%s\",\"pid\":%d,\"detail\":\"%s\",\"api_port\":%d,\"api_enabled\":%s,\"api_lan\":%s}",
           state_name(state), static_cast<int>(pid), detail, cfg.port,
           cfg.enabled ? "true" : "false", cfg.lan ? "true" : "false");
  return output;
}

bool start() {
  std::lock_guard lock(g_mutex);
  if (g_stack_shutting_down.load(std::memory_order_acquire) ||
      g_launch_uncertain || g_busy ||
      g_state == State::Starting || g_state == State::Stopping)
    return false;
  g_busy = true;
  g_state = State::Starting;
  g_detail = "";
  std::thread(start_worker).detach();
  return true;
}

bool scan() {
  std::lock_guard lock(g_mutex);
  if (g_state != State::Ready || g_busy || running_pid() <= 1) return false;
  g_busy = true;
  std::thread([] {
    std::string body;
    const bool ok = api_post("/api/v1/scan", "{\"reset_attempts\":false}", body);
    if (!ok) set_state(State::RunningNoApi, running_pid(), "scan request failed");
    finish_worker();
  }).detach();
  return true;
}

bool stop() {
  std::lock_guard lock(g_mutex);
  if (g_busy || g_state == State::Starting || g_state == State::Stopping)
    return false;
  const pid_t pid = running_pid();
  if (pid < 0) return false;
  if (pid == 0) {
    g_state = State::Stopped;
    g_pid = -1;
    g_detail = "";
    return true;
  }
  const uint64_t generation = ez_proc_generation(pid);
  g_busy = true;
  g_state = State::Stopping;
  g_pid = pid;
  g_detail = "waiting for mounts to release";
  std::thread(stop_worker, pid, generation).detach();
  return true;
}

void stop_for_stack_shutdown() {
  for (int waited = 0; waited < 25000; waited += 250) {
    bool busy;
    {
      std::lock_guard lock(g_mutex);
      busy = g_busy;
    }
    if (!busy) break;
    usleep(250000);
  }
  if (!stop()) {
    LOG_WARN("ShadowMountPlus stop was busy during stack shutdown");
  }
  for (int waited = 0; waited < kStopWaitMs; waited += 250) {
    const pid_t pid = running_pid();
    if (pid == 0) return;
    if (pid < 0) {
      LOG_ERROR("Cannot confirm ShadowMountPlus process state during shutdown");
      return;
    }
    usleep(250000);
  }
  LOG_WARN("ShadowMountPlus is still running after graceful shutdown timeout");
}

} // namespace ez::daemon::shadowmountplus
