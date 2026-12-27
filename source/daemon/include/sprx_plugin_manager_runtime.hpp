#pragma once

#include <cstdint>
#include <string_view>
#include <sys/types.h>
#include <vector>

#include <ez/sprx_catalog.hpp>
#include <ez/target_coordinator.hpp>

namespace ez::daemon::sprx_plugins {

inline constexpr const char *kSprxDir = "/data/EzHEN/sprx";
inline constexpr const char *kCatalogPath =
    "/data/EzHEN/sprx/catalog.ini";

void start();
void reconcile();
std::vector<ez::sprx::SprxInventoryEntry> inventory();
ez::sprx::SprxOperationResult reload_catalog();
ez::sprx::SprxOperationResult load_now(std::string_view id);
ez::sprx::SprxOperationResult set_enabled(std::string_view id,
                                             bool enabled);
ez::sprx::SprxOperationResult set_auto_start(std::string_view id,
                                                bool auto_start);
ez::sprx::SprxOperationResult bind_target(std::string_view id,
                                             ez::sprx::SprxTargetScope scope);
/** Removes only the manifest entry; it never deletes the module file. */
ez::sprx::SprxOperationResult remove(std::string_view id);
bool has_auto_start_for(pid_t pid, std::string_view title_id);
bool are_nids_ready(pid_t pid);
void reconcile_for_session(pid_t pid, std::string_view title_id,
                           const ez::target::SessionCancelToken &token);
void on_big_app_exited(pid_t pid, uint32_t app_id,
                       std::string_view title_id);
void stop();

} // namespace ez::daemon::sprx_plugins
