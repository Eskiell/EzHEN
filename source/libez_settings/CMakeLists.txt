# EzHEN shared settings (single INI schema for daemon / util / shellui)

add_library(ez_settings STATIC source/settings.cpp)
ez_configure_library(ez_settings C_STANDARD 11 CXX_STANDARD 20 NO_EXCEPTIONS C_G0)
target_include_directories(ez_settings PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
