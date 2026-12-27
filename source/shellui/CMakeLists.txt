file(GLOB _shellui_sources CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.s"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
)

add_executable(shellui ${_shellui_sources})
ez_configure_executable(shellui C_STANDARD 11 CXX_STANDARD 20)
ez_add_i18n_catalog(
  TARGET shellui
  CATALOG toolbox
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/toolbox_i18n_catalog.inc"
)

# A/B: disable HomeUI top-nav Hermes patch without editing sources.
#   cmake -DEZHEN_SHELLUI_HOMEUI_TOP_NAV_PATCH=OFF ...
option(EZHEN_SHELLUI_HOMEUI_TOP_NAV_PATCH
  "Patch HomeUI top-nav Fps slot into EzHEN entry" ON)
if(NOT EZHEN_SHELLUI_HOMEUI_TOP_NAV_PATCH)
  target_compile_definitions(shellui PRIVATE SHELLUI_HOMEUI_TOP_NAV_PATCH=0)
  message(STATUS "shellui: HomeUI top-nav patch DISABLED")
endif()

target_compile_options(shellui PRIVATE
  -Wno-nested-anon-types
  -Wno-gnu-anonymous-struct
  -Wno-zero-length-array
)
target_include_directories(shellui PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_BINARY_DIR}/generated"
  "${EZHEN_SOURCE_DIR}/libez_fps/include"
  "${EZHEN_THIRD_PARTY_DIR}/sha1"
)
add_dependencies(shellui ez_version)
target_link_libraries(shellui PRIVATE
  ez_payload
  ez_detour
  ez_proc
  ez_platform
  ez_ipc
  ez_settings
  ez_ready
  SceRegMgr
  SceSystemService
  SceUserService
  SceNetCtl
)
