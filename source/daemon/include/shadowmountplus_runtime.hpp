#pragma once

#include <string>

namespace ez::daemon::shadowmountplus {

// All operations are asynchronous except the cached status query.
std::string status();
bool start();
bool scan();
bool stop();
void stop_for_stack_shutdown();

} // namespace ez::daemon::shadowmountplus
