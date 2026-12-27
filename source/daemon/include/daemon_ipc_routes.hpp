/* Copyright (C) 2026 EzHEN
 *
 * Domain route-table registration entrypoints for the crit daemon RPC server.
 */
#pragma once

#include <ez/ipc_router.hpp>

namespace ez::daemon::ipc_routes {

void register_system_routes(ez::ipc::CommandRouter &router);
void register_fs_routes(ez::ipc::CommandRouter &router);
void register_sprx_routes(ez::ipc::CommandRouter &router);
void register_target_routes(ez::ipc::CommandRouter &router);

} // namespace ez::daemon::ipc_routes
