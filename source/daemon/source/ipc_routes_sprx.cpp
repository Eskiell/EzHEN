/* Copyright (C) 2026 EzHEN
 *
 * Crit daemon IPC routes: SPRX catalog management.
 */
#include "daemon_ipc_routes.hpp"

#include "ez_cjson.hpp"
#include "sprx_plugin_manager_runtime.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace ez::daemon::ipc_routes {
namespace {

using ez::ipc::PayloadKind;
using ez::ipc::Reply;
using ez::ipc::RequestContext;
using ez::ipc::RouteEntry;

std::string serialize_sprx_inventory() {
  const std::vector<ez::sprx::SprxInventoryEntry> inventory =
      ez::daemon::sprx_plugins::inventory();
  cJSON *root = cJSON_CreateObject();
  cJSON *items = cJSON_CreateArray();
  cJSON_AddItemToObject(root, "sprx", items);
  for (const ez::sprx::SprxInventoryEntry &entry : inventory) {
    cJSON *item = cJSON_CreateObject();
    cJSON_AddStringToObject(item, "id", entry.id.c_str());
    cJSON_AddStringToObject(item, "path", entry.path.c_str());
    cJSON_AddBoolToObject(item, "enabled", entry.enabled);
    cJSON_AddBoolToObject(item, "auto_start", entry.auto_start);
    cJSON_AddNumberToObject(item, "priority", entry.priority);
    cJSON_AddBoolToObject(item, "matches_current_target",
                          entry.matches_current_target);
    cJSON_AddBoolToObject(item, "loaded_for_current_target",
                          entry.loaded_for_current_target);
    cJSON_AddBoolToObject(item, "configured", entry.configured);
    cJSON_AddStringToObject(item, "target_summary",
                            entry.target_summary.c_str());
    cJSON_AddStringToObject(item, "current_target_title_id",
                            entry.current_target_title_id.c_str());
    cJSON *deps = cJSON_CreateArray();
    for (const std::string &dep : entry.dependencies)
      cJSON_AddItemToArray(deps, cJSON_CreateString(dep.c_str()));
    cJSON_AddItemToObject(item, "dependencies", deps);
    cJSON_AddItemToArray(items, item);
  }
  return ez_cjson::print_owned(root);
}

Reply handle_sprx_list(const RequestContext &) {
  return Reply::ok(serialize_sprx_inventory());
}

Reply handle_sprx_reload(const RequestContext &) {
  const ez::sprx::SprxOperationResult res =
      ez::daemon::sprx_plugins::reload_catalog();
  return res.success ? Reply::ok("ok") : Reply::failed(res.error);
}

Reply handle_sprx_mutation(const RequestContext &ctx) {
  const char *id = ez_cjson::string_item(ctx.json, "id");
  if (!id || !*id)
    return Reply::invalid("missing SPRX id");

  ez::sprx::SprxOperationResult result{};
  switch (ctx.command) {
  case BREW_SPRX_SET_ENABLED:
    result = ez::daemon::sprx_plugins::set_enabled(
        id, ez_cjson::bool_item(ctx.json, "enabled"));
    break;
  case BREW_SPRX_SET_AUTO_START:
    result = ez::daemon::sprx_plugins::set_auto_start(
        id, ez_cjson::bool_item(ctx.json, "enabled"));
    break;
  case BREW_SPRX_LOAD:
    result = ez::daemon::sprx_plugins::load_now(id);
    break;
  case BREW_SPRX_BIND_TARGET: {
    const char *scope = ez_cjson::string_item(ctx.json, "scope");
    if (scope && std::string_view(scope) == "current") {
      result = ez::daemon::sprx_plugins::bind_target(
          id, ez::sprx::SprxTargetScope::CurrentGame);
    } else if (scope && std::string_view(scope) == "all") {
      result = ez::daemon::sprx_plugins::bind_target(
          id, ez::sprx::SprxTargetScope::AllGames);
    } else {
      return Reply::invalid("invalid SPRX target scope");
    }
    break;
  }
  case BREW_SPRX_DELETE:
    result = ez::daemon::sprx_plugins::remove(id);
    break;
  default:
    return Reply::invalid("unsupported SPRX operation");
  }

  return result.success ? Reply::ok("ok") : Reply::failed(result.error);
}

constexpr RouteEntry kSprxRoutes[] = {
    {BREW_SPRX_LIST, PayloadKind::None, handle_sprx_list, "BREW_SPRX_LIST"},
    {BREW_SPRX_RELOAD, PayloadKind::None, handle_sprx_reload,
     "BREW_SPRX_RELOAD"},
    {BREW_SPRX_SET_ENABLED, PayloadKind::Json, handle_sprx_mutation,
     "BREW_SPRX_SET_ENABLED"},
    {BREW_SPRX_SET_AUTO_START, PayloadKind::Json, handle_sprx_mutation,
     "BREW_SPRX_SET_AUTO_START"},
    {BREW_SPRX_LOAD, PayloadKind::Json, handle_sprx_mutation, "BREW_SPRX_LOAD"},
    {BREW_SPRX_BIND_TARGET, PayloadKind::Json, handle_sprx_mutation,
     "BREW_SPRX_BIND_TARGET"},
    {BREW_SPRX_DELETE, PayloadKind::Json, handle_sprx_mutation,
     "BREW_SPRX_DELETE"},
};

} // namespace

void register_sprx_routes(ez::ipc::CommandRouter &router) {
  (void)router.register_routes(kSprxRoutes);
}

} // namespace ez::daemon::ipc_routes
