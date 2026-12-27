file(GLOB _daemon_sources CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/source/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/source/*.s"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
)

add_executable(daemon ${_daemon_sources})
ez_configure_executable(daemon C_STANDARD 11 CXX_STANDARD 20)
target_include_directories(daemon PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
add_dependencies(daemon ez_version)
# Supervises private :9020 via external :9021 (raw ELF bytes), then restarts
# staged /data/EzHEN/bin/util.elf via private :9020 file: URI.
target_link_libraries(daemon PRIVATE
  ez_ipc
  ez_settings
  ez_proc
  ez_rtld
  ez_fps
  ez_x64_reloc
  ez_platform
  ez_ready
  ez_lifecycle
  ez_patch
  ez_elfldr
  ez_sprx
  ez_elfldr_remote
  NineS
  SceSystemService
  SceNotification
  SceUserService
  SceNetCtl
  SceSysCore
  kernel_sys
)
