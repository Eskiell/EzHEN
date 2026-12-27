# EzHEN shared IPC client (injectee-side: shellui)

add_library(ez_ipc STATIC
  source/ipc_client.cpp
  source/ipc_router.cpp
  source/ipc_server.cpp
)
ez_configure_library(ez_ipc C_STANDARD 11 CXX_STANDARD 20 NO_EXCEPTIONS C_G0)
target_include_directories(ez_ipc PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(ez_ipc PUBLIC ez_platform PRIVATE ez_cjson)
