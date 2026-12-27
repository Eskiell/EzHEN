# EzHEN platform leaves: fs / log / net / notify

add_library(ez_platform STATIC
  source/base64.c
  source/fs.c
  source/tree.c
  source/log.c
  source/net.c
  source/notify.c
  source/notify_i18n.c
  source/sha1.c
  source/runtime_bins.c
)
ez_configure_library(ez_platform C_STANDARD 11)
ez_add_i18n_catalog(
  TARGET ez_platform
  CATALOG notifications
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/notify_i18n_catalog.inc"
)
target_include_directories(ez_platform
  PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated"
)
target_link_libraries(ez_platform PUBLIC ez_cjson)
