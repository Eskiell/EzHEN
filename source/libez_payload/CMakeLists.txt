# EzHEN user Payload helpers (strict private :9020 + exact PID files)

add_library(ez_payload STATIC
  source/payload.c
  source/payload_config.c
)
ez_configure_library(ez_payload C_STANDARD 11)
target_include_directories(ez_payload PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(ez_payload PUBLIC ez_proc ez_platform PRIVATE ez_cjson)
