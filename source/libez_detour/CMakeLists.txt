# EzHEN shared Detour + hde64 (shellui injectees)

add_library(ez_detour STATIC
  source/detour.cpp
  source/hotpatch.cpp
  source/trampoline_arena.cpp
)
ez_configure_library(ez_detour C_STANDARD 11 CXX_STANDARD 20 NO_EXCEPTIONS C_G0)
target_include_directories(ez_detour PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
# Logging symbols (shellui_log) come from ez_ipc at final link.
target_link_libraries(ez_detour PUBLIC ez_platform ez_x64_reloc PRIVATE ez_ipc)
