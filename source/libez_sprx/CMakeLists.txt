add_library(ez_sprx STATIC
  source/sprx_loader.cpp
  source/sprx_catalog.cpp
  source/sprx_plugin_manager.cpp
  source/ptrace_sprx_runtime.cpp
)
ez_configure_library(ez_sprx CXX_STANDARD 20 PROFILE sprx)
target_include_directories(ez_sprx
  PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  PRIVATE "${EZHEN_SOURCE_DIR}/libez_platform/include"
)
target_link_libraries(ez_sprx PUBLIC ez_elfldr ez_proc)
