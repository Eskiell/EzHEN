/* Copyright (C) 2026 LightningMods
 *
 * Daemon-hosted target process runtime: owns TargetCredManager, TargetPatchEngine,
 * module discovery, and launch-patch coordination.
 */
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <sys/types.h>

#include <ez/target_coordinator.hpp>

struct cJSON;

namespace ez::daemon::target_runtime {

ez::target::TargetCredManager &cred_manager();

bool is_module_mapped(pid_t pid, int32_t app_id, const char *module_name);

std::string handle_patch_sync_rpc(const cJSON *req_json, bool &error_out);
std::string handle_patch_toggle_rpc(const cJSON *req_json, bool &error_out);
void handle_patch_clear(pid_t pid, std::string_view title_id);

void prepare_launch_patches(const ez::target::TargetIdentity &identity);
ez::target::LaunchPatchProgress
step_launch_patches(const ez::target::TargetIdentity &identity,
                    const ez::target::SessionCancelToken &token);
void finalize_launch_patches(
    const ez::target::TargetIdentity &identity,
    const ez::target::LaunchPatchProgress &progress);

} // namespace ez::daemon::target_runtime
