add_executable(ez_elfldr_server source/main.c)
ez_configure_executable(ez_elfldr_server
  C_STANDARD 17
  OUTPUT_NAME "ez_elfldr.elf"
  NO_GC_SECTIONS
  NO_CXX_PEDANTIC
  RELEASE_O3
)
target_compile_definitions(ez_elfldr_server PRIVATE
  _POSIX_SOURCE
  _POSIX_C_SOURCE=200112
  __BSD_VISIBLE=1
  __XSI_VISIBLE=500
)
target_compile_options(ez_elfldr_server PRIVATE
  $<$<NOT:$<CONFIG:Release>>:-O2>
)
target_link_libraries(ez_elfldr_server PRIVATE ez_platform ez_elfldr)
