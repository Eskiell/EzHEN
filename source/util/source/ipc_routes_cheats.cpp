/* Copyright (C) 2026 EzHEN
 *
 * Util daemon IPC routes: game cheat enumeration, live toggling, and catalog
 * sync orchestration.
 */
#include "util_ipc_routes.hpp"

#include "cheats/cheat_service.hpp"
#include "cheats/runtime.h"
#include "cheats/sync/cheat_sync_service.hpp"
#include "common_utils.h"
#include "ez_cjson.hpp"

#include <ez/ipc_validation.hpp>
#include <ez/platform.h>

#include <string>

namespace ez::util::ipc_routes {
namespace {

using ez::ipc::PayloadKind;
using ez::ipc::Reply;
using ez::ipc::RequestContext;
using ez::ipc::RouteEntry;

std::string make_state_json(const char *state, uint32_t task_id = 0) {
  cJSON *root = cJSON_CreateObject();
  if (!root || !cJSON_AddStringToObject(root, "state", state) ||
      !cJSON_AddNumberToObject(root, "task_id", task_id)) {
    cJSON_Delete(root);
    return {};
  }
  return ez_cjson::print_owned(root);
}

std::string make_sync_status_json(
    const ez::cheats::sync::CheatSyncStatus &status, const char *state) {
  cJSON *root = cJSON_CreateObject();
  const char *mirror = status.mirror == ez::cheats::sync::CheatMirrorId::Cnb
                           ? "cnb"
                           : "github";
  if (!root || !cJSON_AddStringToObject(root, "state", state) ||
      !cJSON_AddNumberToObject(root, "task_id", status.task_id) ||
      !cJSON_AddStringToObject(root, "mirror", mirror) ||
      !cJSON_AddStringToObject(root, "catalog", status.catalog_id.c_str()) ||
      !cJSON_AddStringToObject(root, "error", status.error.c_str()) ||
      !cJSON_AddStringToObject(root, "phase", status.phase.c_str()) ||
      !cJSON_AddNumberToObject(root, "progress", status.progress_percent) ||
      !cJSON_AddNumberToObject(root, "completed", status.completed) ||
      !cJSON_AddNumberToObject(root, "total", status.total)) {
    cJSON_Delete(root);
    return {};
  }
  return ez_cjson::print_owned(root);
}

Reply handle_get_game_cheat(const RequestContext &ctx) {
  const std::string title_id = ez_cjson::string_item(ctx.json, "tid", "");
  const char *mode = ez_cjson::string_item(ctx.json, "mode", "browse");
  if (!ez::ipc::is_safe_title_id(title_id) ||
      !ez::ipc::is_valid_cheat_view_mode(mode)) {
    LOG_ERROR("[cheats] invalid request tid='%s' mode='%s'", title_id.c_str(),
              mode);
    return Reply::invalid("invalid cheat request");
  }

  char resolved_version[32] = {};
  if (util_resolve_game_version(title_id.c_str(), resolved_version,
                                sizeof(resolved_version)) < 0 ||
      resolved_version[0] == '\0') {
    LOG_WARN("[cheats] version unavailable for %s", title_id.c_str());
    return Reply::failed("version unavailable");
  }

  ez::cheats::CheatRequest request;
  request.mode = std::string_view(mode) == "runtime"
                     ? ez::cheats::CheatViewMode::Runtime
                     : ez::cheats::CheatViewMode::Browse;
  request.game = {title_id, resolved_version};
  if (request.mode == ez::cheats::CheatViewMode::Runtime) {
    const auto proc =
        resolve_runtime_process_identity(ctx.json, /*fallback_gen_one=*/false);
    if (!proc)
      return Reply::invalid("invalid runtime process");
    request.process = *proc;
  }

  auto &cheats = ez::cheats::CheatService::instance();
  cheats.ensure_dir();
  std::string json_out;
  if (cheats.serialize_list(request, json_out) == 0)
    return Reply::ok(std::move(json_out));

  ez_notify(true, "notify.cheats.none", title_id.c_str(), resolved_version);
  return Reply::failed("no cheats available");
}

Reply handle_toggle_cheat(const RequestContext &ctx) {
  const std::string session_id =
      ez_cjson::string_item(ctx.json, "session_id", "");
  const std::string cheat_key =
      ez_cjson::string_item(ctx.json, "cheat_key", "");
  const bool enabled = ez_cjson::bool_item(ctx.json, "enabled");
  std::string status;

  auto &cheats = ez::cheats::CheatService::instance();
  if (cheats.toggle(session_id, cheat_key, enabled, status) == 0) {
    LOG_DEBUG("Cheat toggle reply: %s", status.c_str());
    return Reply::ok(std::move(status));
  }

  LOG_ERROR("Cheat toggle failed: %s", status.c_str());
  return Reply::failed(std::move(status));
}

Reply handle_download_cheats(const RequestContext &ctx) {
  const char *catalog = ez_cjson::string_item(ctx.json, "catalog", "");
  const char *mirror = ez_cjson::string_item(ctx.json, "mirror", "");
  using ez::cheats::sync::CheatSyncService;

  uint32_t task_id = 0;
  const auto started = CheatSyncService::instance().start(
      g_settings.snapshot(), (catalog && catalog[0]) ? catalog : nullptr,
      (mirror && mirror[0]) ? mirror : nullptr, &task_id);

  if (started == CheatSyncService::StartResult::AlreadyRunning) {
    ez_notify(true, "notify.cheats.sync.busy");
    std::string body = make_state_json("already_running", task_id);
    return body.empty() ? Reply::failed() : Reply::ok(std::move(body));
  }
  if (started == CheatSyncService::StartResult::Rejected) {
    return Reply::failed(make_state_json("rejected", task_id));
  }

  std::string body = make_state_json("started", task_id);
  return body.empty() ? Reply::failed() : Reply::ok(std::move(body));
}

Reply handle_cheat_sync_status(const RequestContext &) {
  const auto st = ez::cheats::sync::CheatSyncService::instance().status();
  const char *state = "idle";
  switch (st.state) {
  case ez::cheats::sync::CheatSyncStatus::State::Running:
    state = "running";
    break;
  case ez::cheats::sync::CheatSyncStatus::State::Ok:
    state = "ok";
    break;
  case ez::cheats::sync::CheatSyncStatus::State::Error:
    state = "error";
    break;
  case ez::cheats::sync::CheatSyncStatus::State::Idle:
  default:
    state = "idle";
    break;
  }
  std::string body = make_sync_status_json(st, state);
  return body.empty() ? Reply::failed() : Reply::ok(std::move(body));
}

Reply handle_cancel_cheat_sync(const RequestContext &ctx) {
  const int requested_task_id = ez_cjson::int_item(ctx.json, "task_id", 0);
  const bool requested =
      requested_task_id > 0 &&
      ez::cheats::sync::CheatSyncService::instance().cancel(
          static_cast<uint32_t>(requested_task_id));
  std::string body = make_state_json(
      requested ? "cancel_requested" : "cancel_ignored",
      requested_task_id > 0 ? static_cast<uint32_t>(requested_task_id) : 0);
  return body.empty() ? Reply::failed() : Reply::ok(std::move(body));
}

constexpr RouteEntry kCheatRoutes[] = {
    {BREW_UTIL_GET_GAME_CHEAT, PayloadKind::Json, handle_get_game_cheat,
     "BREW_UTIL_GET_GAME_CHEAT"},
    {BREW_UTIL_TOGGLE_CHEAT, PayloadKind::Json, handle_toggle_cheat,
     "BREW_UTIL_TOGGLE_CHEAT"},
    {BREW_UTIL_DOWNLOAD_CHEATS, PayloadKind::Json, handle_download_cheats,
     "BREW_UTIL_DOWNLOAD_CHEATS"},
    {BREW_UTIL_CHEAT_SYNC_STATUS, PayloadKind::None, handle_cheat_sync_status,
     "BREW_UTIL_CHEAT_SYNC_STATUS"},
    {BREW_UTIL_CANCEL_CHEAT_SYNC, PayloadKind::Json, handle_cancel_cheat_sync,
     "BREW_UTIL_CANCEL_CHEAT_SYNC"},
};

} // namespace

void register_cheat_routes(ez::ipc::CommandRouter &router) {
  (void)router.register_routes(kCheatRoutes);
}

} // namespace ez::util::ipc_routes
