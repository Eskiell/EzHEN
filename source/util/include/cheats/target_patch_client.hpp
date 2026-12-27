/* Copyright (C) 2026 LightningMods
 *
 * Client seam for delegating live target memory patch execution from the
 * unprivileged util compiler/parser process to daemon's TargetPatchEngine.
 */
#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <vector>

#include "cheats/cheat_repository.hpp"
#include "cheats/cheat_types.hpp"
#include "cheats/i_cheat_runtime.hpp"
#include "util_platform.h"

#include <ez/patch_engine.hpp>

namespace ez::cheats {

inline ez::patch::SourceSignature
to_patch_signature(const FileSignature &sig) noexcept {
  return {sig.mtime,
          static_cast<int64_t>(static_cast<uint64_t>(sig.mtime_nsec) ^
                               sig.inode),
          sig.size};
}

inline ez::patch::TargetProcessDesc
to_target_desc(const GameKey &game, const ProcessIdentity &proc) {
  ez::patch::TargetProcessDesc d{};
  d.pid = proc.pid;
  d.app_id = proc.appid;
  d.generation = proc.session_generation != 0 ? proc.session_generation : 1;
  d.title_id = game.title_id;
  d.version = game.version;
  char plat[16]{};
  util_game_platform_from_title_id(game.title_id.c_str(), plat, sizeof(plat));
  d.platform = plat;
  d.process_name =
      proc.process_name.empty() ? std::string("eboot.bin") : proc.process_name;
  return d;
}

struct PatchSyncSource {
  std::string key;
  ez::patch::SourceSignature signature{};
  const ez_cheat_file_t *file = nullptr;
};

class ITargetPatchClient {
public:
  virtual ~ITargetPatchClient() = default;

  virtual bool sync_sources(
      const ez::patch::TargetProcessDesc &target,
      const std::vector<PatchSyncSource> &sources,
      std::map<std::string, std::vector<bool>> &enabled_by_key) = 0;

  virtual int toggle_entry(
      const ez::patch::TargetProcessDesc &target, const std::string &key,
      const ez::patch::SourceSignature &signature,
      const ez_cheat_file_t &file, int index, bool enabled,
      std::string &status, std::vector<bool> *enabled_out = nullptr) = 0;

  virtual void clear_target(pid_t pid, std::string_view title_id) = 0;
};

std::unique_ptr<ITargetPatchClient> make_daemon_ipc_patch_client();

std::unique_ptr<ITargetPatchClient>
make_local_engine_patch_client(const ICheatRuntime *runtime,
                               std::function<bool(pid_t)> pid_alive);

} // namespace ez::cheats
