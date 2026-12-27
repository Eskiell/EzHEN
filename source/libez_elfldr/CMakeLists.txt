# EzHEN shared ptrace + ELF inject primitives (single authid policy).

add_library(ez_elfldr STATIC
  source/pt.c
  source/elfldr.c
)
ez_configure_library(ez_elfldr C_STANDARD 17 PROFILE nostdlib_c)
# Authid policy: no per-syscall flip in pt.c; injectors elevate once at entry.
target_compile_definitions(ez_elfldr PRIVATE EZ_ELFLDR_NO_PER_CALL_AUTHID=1)
target_include_directories(ez_elfldr
  PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  PRIVATE "${EZHEN_SOURCE_DIR}/libez_platform/include"
)
